from dataclasses import dataclass, field

from ._common import MabySFuncError, check_matlab_ident, mnum, mstr, mcell, snake
from .cfunc import INPUT, OUTPUT, PARAM, MabySFuncCFuncBuilder
from .pinmap import MabySFuncPinMap

COLORS = ("black", "white", "red", "green", "blue", "cyan", "magenta", "yellow",
          "gray", "lightBlue", "orange", "darkGreen")

MAX_SFCN_NAME = 63


def _p(name):
    return f"maby_p_{name}"


def _check_values(box, prompt, param, t, values):
    for v in values:
        if not t.contains(v):
            raise MabySFuncError(f"{box}: '{prompt}' Wert {v} passt nicht in {t.c} ({param})")


class _PinDropdown:
    strict = False

    def __init__(self, prompt, options, default):
        if not isinstance(options, MabySFuncPinMap):
            raise MabySFuncError("pin_dropdown: options muss eine MabySFuncPinMap sein")
        self.prompt = prompt
        self.var = check_matlab_ident(snake(prompt), "Maskenvariable")
        self.options = options
        self.default = default

    def provides(self, root):
        return list(self.options.resolve(root).fields)

    def add_code(self, box):
        names = self.options.names
        default = self.default if self.default is not None else names[0]
        if default not in names:
            raise MabySFuncError(f"{box}: Default '{default}' nicht in '{self.prompt}'")
        return (f"m.addParameter('Type', 'combobox', 'Name', {mstr(self.var)}, 'Prompt', {mstr(self.prompt)}, "
                f"'TypeOptions', {mcell(names)}, 'Value', {mstr(default)}, 'Evaluate', 'off', 'Tunable', 'off');")

    def init_code(self, box, params):
        idx = f"maby_i_{self.var}"
        lines = [f"{idx} = find(strcmp({self.var}, {mcell(self.options.names)}), 1);",
                 f"if isempty({idx})",
                 f"    error('{self.prompt} %s gibt es auf diesem Board nicht', {self.var});",
                 "end"]
        for f in self.options.fields:
            if f not in params:
                continue
            t = params[f]
            _check_values(box, self.prompt, f, t, self.options.values[f])
            vals = " ".join(mnum(v) for v in self.options.values[f])
            lines += [f"{_p(f)} = {t.cast}([{vals}]);", f"{_p(f)} = {_p(f)}({idx});"]
        return lines


class _Dropdown:
    strict = True

    def __init__(self, name, options, prompt, default):
        self.name = name
        self.var = check_matlab_ident(name, "Dropdown-Name")
        self.prompt = prompt or name
        if isinstance(options, dict):
            self.labels = [str(k) for k in options]
            self.values = list(options.values())
        else:
            self.labels = [str(k) for k in options]
            self.values = list(range(len(self.labels)))
        if not self.labels:
            raise MabySFuncError(f"dropdown '{name}': keine Optionen")
        if len(set(self.labels)) != len(self.labels):
            raise MabySFuncError(f"dropdown '{name}': doppelte Optionen")
        self.default = str(default) if default is not None else self.labels[0]
        if self.default not in self.labels:
            raise MabySFuncError(f"dropdown '{name}': Default '{default}' nicht in den Optionen")

    def provides(self, root):
        return [self.name]

    def add_code(self, box):
        return (f"m.addParameter('Type', 'popup', 'Name', {mstr(self.var)}, 'Prompt', {mstr(self.prompt)}, "
                f"'TypeOptions', {mcell(self.labels)}, 'Value', {mstr(self.default)}, 'Evaluate', 'on', 'Tunable', 'off');")

    def init_code(self, box, params):
        t = params[self.name]
        _check_values(box, self.prompt, self.name, t, self.values)
        vals = " ".join(mnum(v) for v in self.values)
        return [f"{_p(self.name)} = {t.cast}([{vals}]);", f"{_p(self.name)} = {_p(self.name)}({self.var});"]


class _Edit:
    strict = True

    def __init__(self, name, default, prompt, lo, hi):
        self.name = name
        self.var = check_matlab_ident(name, "Edit-Name")
        self.prompt = prompt or name
        self.default = default
        self.lo = lo
        self.hi = hi

    def provides(self, root):
        return [self.name]

    def add_code(self, box):
        return (f"m.addParameter('Type', 'edit', 'Name', {mstr(self.var)}, 'Prompt', {mstr(self.prompt)}, "
                f"'Value', {mstr(mnum(self.default))}, 'Evaluate', 'on', 'Tunable', 'off');")

    def init_code(self, box, params):
        t = params[self.name]
        lo = t.lo if self.lo is None else max(self.lo, t.lo)
        hi = t.hi if self.hi is None else min(self.hi, t.hi)
        if not (t.contains(self.default) and lo <= self.default <= hi):
            raise MabySFuncError(f"{box}: Default {self.default} von '{self.prompt}' liegt nicht in [{lo}, {hi}] ({t.c})")
        v = self.var
        cond = f"(~isnumeric({v}) && ~islogical({v})) || ~isscalar({v}) || ~isreal({v}) || {v} < {mnum(lo)} || {v} > {mnum(hi)}"
        what = "eine Zahl"
        if t.integer:
            cond += f" || {v} ~= fix({v})"
            what = "eine ganze Zahl"
        return [f"if {cond}",
                f"    error('{self.prompt} muss {what} zwischen {mnum(lo)} und {mnum(hi)} sein');",
                "end",
                f"{_p(self.name)} = {t.cast}({v});"]


@dataclass
class ResolvedBox:
    name: str
    sfunc: str
    header: str
    c_include: list
    sources: list
    include: list
    src_path: list
    location: tuple
    color: str
    specs: dict
    funcs: list
    sample: object
    display: list
    adds: list
    init: list
    sfparams: list
    inputs: list
    outputs: list
    position: list = field(default=None)


class MabySFuncBoxBuilder:
    def __init__(self, name):
        if not isinstance(name, str) or not name or "/" in name:
            raise MabySFuncError(f"Blockname '{name}' ungültig (leer oder enthält '/')")
        self.name = name
        self._header = None
        self._sources = []
        self._include = []
        self._c_include = []
        self._src_path = []
        self._location = ()
        self._color = None
        self._sample = None
        self._funcs = {"start": None, "output": None, "terminate": None}
        self._masks = []

    def header(self, name):
        if not name.endswith(".h"):
            raise MabySFuncError(f"{self.name}: Header '{name}' muss auf .h enden")
        self._header = name
        return self

    def sources(self, *files):
        self._sources += files
        return self

    def include(self, *paths):
        self._include += paths
        return self

    def src_path(self, *paths):
        self._src_path += paths
        return self

    def c_include(self, *headers):
        self._c_include += headers
        return self

    def location(self, path):
        self._location = tuple(s for s in str(path).split("/") if s)
        return self

    def color(self, color):
        if color not in COLORS:
            raise MabySFuncError(f"{self.name}: Farbe '{color}' unbekannt (erlaubt: {', '.join(COLORS)})")
        self._color = color
        return self

    def sample_time(self, default=-1):
        if isinstance(default, bool) or not isinstance(default, (int, float)) or (default != -1 and default <= 0):
            raise MabySFuncError(f"{self.name}: sample_time muss -1 oder > 0 sein")
        self._sample = default
        return self

    def pin_dropdown(self, name, json, default=None):
        if not isinstance(json, str):
            raise MabySFuncError(f"{self.name}: pin_dropdown json muss ein Pfad (String) sein")
        self._masks.append(_PinDropdown(name, MabySFuncPinMap.from_json(json), default))
        return self

    def dropdown(self, name, options, prompt=None, default=None):
        self._masks.append(_Dropdown(name, options, prompt, default))
        return self

    def edit(self, name, default, prompt=None, min=None, max=None):
        self._masks.append(_Edit(name, default, prompt, min, max))
        return self

    def _set_func(self, kind, func):
        if not isinstance(func, MabySFuncCFuncBuilder):
            raise MabySFuncError(f"{self.name}.{kind}: erwartet MabySFuncCFuncBuilder(...)")
        self._funcs[kind] = func._build()
        return self

    def start(self, func):
        return self._set_func("start", func)

    def output(self, func):
        return self._set_func("output", func)

    def terminate(self, func):
        return self._set_func("terminate", func)

    def _resolve(self, root, common_sources):
        n = self.name
        out = self._funcs["output"]
        if out is None:
            raise MabySFuncError(f"{n}: keine output-Funktion")
        for kind in ("start", "terminate"):
            f = self._funcs[kind]
            if f is not None and (f.by_role(INPUT) or f.by_role(OUTPUT)):
                raise MabySFuncError(f"{n}: {kind}-Funktion darf nur .param() haben, .input()/.output() nur in output")

        funcs = [(k, self._funcs[k]) for k in ("start", "output", "terminate") if self._funcs[k] is not None]
        names = [f.name for _, f in funcs]
        if len(set(names)) != len(names):
            raise MabySFuncError(f"{n}: start/output/terminate müssen verschiedene Funktionen sein")

        params = {}
        for _, f in funcs:
            for a in f.by_role(PARAM):
                if a.name in params and params[a.name] != a.type:
                    raise MabySFuncError(f"{n}: Parameter '{a.name}' hat unterschiedliche Typen")
                params.setdefault(a.name, a.type)

        providers, mvars = {}, set()
        for m in self._masks:
            if m.var in mvars or m.var == "sample_time":
                raise MabySFuncError(f"{n}: Maskenname '{m.var}' doppelt")
            mvars.add(m.var)
            for p in m.provides(root):
                if p in providers:
                    raise MabySFuncError(f"{n}: Parameter '{p}' wird von mehreren Masken geliefert")
                providers[p] = m
        for p in params:
            if p not in providers:
                raise MabySFuncError(f"{n}: Parameter '{p}' hat keine Maske (pin_dropdown/dropdown/edit)")
        for p, m in providers.items():
            if m.strict and p not in params:
                raise MabySFuncError(f"{n}: Maske '{p}' wird von keiner Funktion benutzt")

        pidx = {p: i + 1 for i, p in enumerate(params)}

        def spec(f):
            u = y = 0
            parts = []
            for a in f.args:
                if a.role == PARAM:
                    parts.append(f"{a.type.sl} p{pidx[a.name]}")
                elif a.role == INPUT:
                    u += 1
                    parts.append(f"{a.type.sl} u{u}")
                else:
                    y += 1
                    parts.append(f"{a.type.sl} y{y}[1]")
            return f"void {f.name}({', '.join(parts)})"

        sfunc = f"{snake(n)}_sfcn"
        check_matlab_ident(sfunc, f"{n}: S-Function-Name")
        if len(sfunc) > MAX_SFCN_NAME:
            raise MabySFuncError(f"{n}: S-Function-Name zu lang ({len(sfunc)} > {MAX_SFCN_NAME}): {sfunc}")

        header = self._header or f"sl_{snake(n)}.h"
        gen_source = header[:-2] + ".c" if any(f.body is not None for _, f in funcs) else None
        sources = list(dict.fromkeys(([gen_source] if gen_source else []) + list(self._sources) + list(common_sources)))
        if not sources:
            raise MabySFuncError(f"{n}: keine Quelldateien (sources)")

        inputs = [a.name for a in out.by_role(INPUT)]
        outputs = [a.name for a in out.by_role(OUTPUT)]
        display = [f"disp({mstr(n)});"]
        display += [f"port_label('input', {i + 1}, {mstr(l)});" for i, l in enumerate(inputs)]
        display += [f"port_label('output', {i + 1}, {mstr(l)});" for i, l in enumerate(outputs)]

        adds, init = [], []
        if self._sample is not None:
            adds.append("m.addParameter('Type', 'edit', 'Name', 'sample_time', "
                        "'Prompt', 'Sample time [s] (-1: every model step, 0.02: every 20 ms)', "
                        f"'Value', {mstr(mnum(self._sample))}, 'Evaluate', 'on', 'Tunable', 'off');")
            init += ["if ~isscalar(sample_time) || ~isnumeric(sample_time) || (sample_time ~= -1 && sample_time <= 0)",
                     "    error('sample_time must be -1 or a positive number (seconds)');",
                     "end"]
        for m in self._masks:
            adds.append(m.add_code(n))
            init += m.init_code(n, params)

        sfparams = [_p(p) for p in params]
        if self._sample is not None:
            sfparams.append("sample_time")

        return ResolvedBox(
            name=n, sfunc=sfunc, header=header, c_include=list(self._c_include),
            sources=sources, include=list(self._include), src_path=list(self._src_path),
            location=self._location, color=self._color,
            specs={k: spec(f) for k, f in funcs}, funcs=[f for _, f in funcs],
            sample=self._sample, display=display, adds=adds, init=init, sfparams=sfparams,
            inputs=inputs, outputs=outputs)
