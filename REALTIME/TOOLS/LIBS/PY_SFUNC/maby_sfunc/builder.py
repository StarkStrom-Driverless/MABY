import hashlib
import json
import os
from pathlib import Path

from ._common import MabySFuncError, check_matlab_ident, mcell, mstr
from .box import MabySFuncBoxBuilder

_SUB_W, _SUB_H, _SUB_STEP = 90, 40, 110
_MARGIN, _GAP = 30, 20


def _block_size(b):
    n = max(len(b.inputs), len(b.outputs), 1)
    lin = max((len(l) for l in b.inputs), default=0)
    lout = max((len(l) for l in b.outputs), default=0)
    w = max(120, 7 * (lin + lout + len(b.name)) + 40)
    h = max(40, 16 * n)
    return w, h


def _hash(data):
    return hashlib.sha256(json.dumps(data, default=str).encode()).hexdigest()


def _mlist(items, indent):
    if not items:
        return "{}"
    pad = " " * indent
    return "{" + (", ...\n" + pad).join(items) + "}"


class MabySFuncBuilder:
    DEFAULT_DEFINES = ("MABY_PLATFORM_LINUX", "TGTSYS_LINUX")

    def __init__(self, name):
        self.name = check_matlab_ident(name, "Library-Name")
        self._root = None
        self._include = []
        self._src_path = []
        self._sources = []
        self._defines = list(self.DEFAULT_DEFINES)
        self._boxes = []

    def root(self, path):
        self._root = Path(path)
        return self

    def include(self, *paths):
        self._include += paths
        return self

    def src_path(self, *paths):
        self._src_path += paths
        return self

    def sources(self, *files):
        self._sources += files
        return self

    def defines(self, *defines):
        for d in defines:
            if d not in self._defines:
                self._defines.append(d)
        return self

    def add(self, box):
        if not isinstance(box, MabySFuncBoxBuilder):
            raise MabySFuncError("add: erwartet MabySFuncBoxBuilder")
        self._boxes.append(box)
        return self

    def build(self, out_dir):
        root = (self._root or Path.cwd()).resolve()
        out = Path(out_dir)
        out = (out if out.is_absolute() else root / out).resolve()
        if not self._boxes:
            raise MabySFuncError(f"{self.name}: keine Boxen")

        boxes = [b._resolve(root, self._sources) for b in self._boxes]
        self._check_unique(boxes)
        headers, sources = self._collect_headers(boxes)
        subsystems = self._layout(boxes)

        out.mkdir(parents=True, exist_ok=True)
        written = []
        for h, protos in headers.items():
            written.append(self._write(out / h, self._render_header(h, protos)))
        for h, (includes, funcs) in sources.items():
            if funcs:
                written.append(self._write(out / (h[:-2] + ".c"), self._render_source(h, includes, funcs)))
        written.append(self._write(out / "slblocks.m", self._render_slblocks()))
        written.append(self._write(out / f"build_{self.name}_lib.m", self._render_m(root, out, boxes, subsystems)))
        sfuncs = {b.sfunc: self._fingerprint(root, b) for b in boxes}
        lib = _hash([p.read_text() for p in written] + sorted(sfuncs.items()))
        written.append(self._write(out / "manifest.json", json.dumps({"lib": lib, "sfuncs": sfuncs}, indent=4) + "\n"))
        return written

    def _fingerprint(self, root, b):
        src_path = [root / p for p in dict.fromkeys(b.src_path + self._src_path)]
        texts = []
        for name in b.sources:
            for path in src_path:
                if (path / name).is_file():
                    texts.append((path / name).read_text())
                    break
        funcs = [(f.prototype(), f.body, f.impl_prototype(), f.impl_call()) if f.body is not None else (f.prototype(),)
                 for f in b.funcs]
        return _hash([b.specs, funcs, b.header, b.c_include, b.sources, b.sample is not None,
                      b.include + self._include, b.src_path + self._src_path, self._defines, texts])

    @staticmethod
    def _write(path, text):
        if not path.is_file() or path.read_text() != text:
            path.write_text(text)
        return path

    def _check_unique(self, boxes):
        seen = {}
        for b in boxes:
            if b.sfunc in seen:
                raise MabySFuncError(f"S-Function '{b.sfunc}' doppelt ({seen[b.sfunc]}, {b.name})")
            seen[b.sfunc] = b.name
        paths = set()
        for b in boxes:
            p = b.location + (b.name,)
            if p in paths:
                raise MabySFuncError(f"Block '{'/'.join(p)}' doppelt")
            paths.add(p)
        for b in boxes:
            for i in range(1, len(b.location) + 1):
                if b.location[:i] in paths:
                    raise MabySFuncError(f"'{'/'.join(b.location[:i])}' ist Block und Ordner zugleich")

    @staticmethod
    def _collect_headers(boxes):
        headers, sources = {}, {}
        for b in boxes:
            protos = headers.setdefault(b.header, {})
            includes, funcs = sources.setdefault(b.header, ([], {}))
            includes += [i for i in b.c_include if i not in includes]
            for f in b.funcs:
                p = f.prototype()
                if f.name in protos and protos[f.name] != p:
                    raise MabySFuncError(f"{b.header}: {f.name} mit unterschiedlichen Signaturen")
                protos[f.name] = p
                if f.body is not None:
                    if f.name in funcs and funcs[f.name].body != f.body:
                        raise MabySFuncError(f"{b.header}: {f.name} mit unterschiedlichen Rümpfen")
                    funcs[f.name] = f
        return headers, sources

    @staticmethod
    def _render_source(header, includes, funcs):
        lines = [f'#include "{header}"', ""]
        if includes:
            lines += [f'#include "{i}"' for i in includes] + [""]
        for f in funcs.values():
            bools = f.bool_outputs()
            if not bools:
                lines += [f.prototype(), "{", f.body, "}", ""]
                continue
            lines += [f.impl_prototype(), "{", f.body, "}", ""]
            lines += [f.prototype(), "{"]
            lines += [f"    bool maby_{a.name} = false;" for a in bools]
            lines += ["", f"    {f.impl_call()}", ""]
            lines += [f"    *{a.name} = maby_{a.name} ? 1u : 0u;" for a in bools]
            lines += ["}", ""]
        return "\n".join(lines)

    @staticmethod
    def _layout(boxes):
        containers = {(): {"subs": [], "blocks": []}}
        for b in boxes:
            for i in range(len(b.location)):
                parent, child = b.location[:i], b.location[:i + 1]
                containers.setdefault(child, {"subs": [], "blocks": []})
                if child not in containers[parent]["subs"]:
                    containers[parent]["subs"].append(child)
            containers[b.location]["blocks"].append(b)

        subsystems = []
        for path, c in containers.items():
            for i, sub in enumerate(c["subs"]):
                x = _MARGIN + _SUB_STEP * i
                subsystems.append((sub, [x, _MARGIN, x + _SUB_W, _MARGIN + _SUB_H]))
            y = _MARGIN + _SUB_H + 2 * _GAP if c["subs"] else _MARGIN
            for b in c["blocks"]:
                w, h = _block_size(b)
                b.position = [_MARGIN, y, _MARGIN + w, y + h]
                y += h + _GAP
        subsystems.sort(key=lambda s: len(s[0]))
        return subsystems

    @staticmethod
    def _render_header(name, protos):
        guard = "".join(c if c.isalnum() else "_" for c in name).upper()
        lines = [f"#ifndef {guard}", f"#define {guard}", "", "#include <stdint.h>", "#include <stdbool.h>", ""]
        lines += [f"{p};" for p in protos.values()]
        lines += ["", "#endif", ""]
        return "\n".join(lines)

    def _render_slblocks(self):
        return ("function blkStruct = slblocks\n\n"
                f"    Browser.Library = {mstr(self.name)};\n"
                f"    Browser.Name    = {mstr(self.name)};\n"
                "    Browser.IsFlat  = 0;\n\n"
                "    blkStruct.Browser = Browser;\n"
                "end\n")

    @staticmethod
    def _mpath(root, p):
        p = Path(p)
        p = (p if p.is_absolute() else root / p).resolve()
        try:
            rel = p.relative_to(root)
        except ValueError:
            return mstr(str(p))
        return "root" if str(rel) == "." else f"fullfile(root, {mstr(rel.as_posix())})"

    def _render_m(self, root, out, boxes, subsystems):
        rel = Path(os.path.relpath(root, out)).as_posix()
        mp = lambda p: self._mpath(root, p)
        L = []
        a = L.append
        a(f"function build_{self.name}_lib(update)")
        a("")
        a("    if nargin < 1")
        a("        update = false;")
        a("    end")
        a("")
        a("    here = fileparts(mfilename('fullpath'));")
        a(f"    root = fullfile(here, {mstr(rel)});")
        a("")
        a("    old   = pwd;")
        a("    guard = onCleanup(@() cd(old));")
        a("    cd(here);")
        a("")
        a(f"    lib = {mstr(self.name)};")
        a(f"    names = {_mlist([mstr(b.sfunc) for b in boxes], 13)};")
        a("    [todo, same] = maby_lib_state(lib, names, update);")
        a("    if same")
        a("        addpath(here);")
        a("        fprintf('%s unveraendert.\\n', lib);")
        a("        return;")
        a("    end")
        a("    if isfile('built.json')")
        a("        delete('built.json');")
        a("    end")
        a("    maby_lib_clean(names(~todo));")
        a("")
        a("    p = strsplit(getenv('PATH'), ':');")
        a("    p(contains(p, 'ccache')) = [];")
        a("    setenv('PATH', strjoin(p, ':'));")
        a("")
        a("    defs = [];")
        for b in boxes:
            inc = ["here"] + [mp(x) for x in list(dict.fromkeys(b.include + self._include))]
            src = ["here"] + [mp(x) for x in list(dict.fromkeys(b.src_path + self._src_path))]
            a("")
            a("    d = legacy_code('initialize');")
            a(f"    d.SFunctionName    = {mstr(b.sfunc)};")
            for kind, field in (("start", "StartFcnSpec"), ("output", "OutputFcnSpec"), ("terminate", "TerminateFcnSpec")):
                if kind in b.specs:
                    a(f"    d.{field:<16} = {mstr(b.specs[kind])};")
            a(f"    d.HeaderFiles      = {mcell([b.header])};")
            a(f"    d.SourceFiles      = {mcell(b.sources)};")
            a(f"    d.IncPaths         = {_mlist(inc, 26)};")
            a(f"    d.SrcPaths         = {_mlist(src, 26)};")
            a(f"    d.SampleTime       = {mstr('parameterized' if b.sample is not None else 'inherited')};")
            a("    d.Options.language = 'C';")
            a("    defs = [defs, d];")
        a("")
        a("    if any(todo)")
        a("        legacy_code('sfcn_cmex_generate', defs(todo));")
        a(f"        legacy_code('compile',            defs(todo), {mcell('-D' + d for d in self._defines)});")
        a("        legacy_code('sfcn_tlc_generate',  defs(todo));")
        a("    end")
        a("    legacy_code('rtwmakecfg_generate', defs);")
        a("")
        a("    if bdIsLoaded(lib)")
        a("        close_system(lib, 0);")
        a("    end")
        a("    new_system(lib, 'Library');")
        if subsystems:
            a("")
            for path, pos in subsystems:
                a(f"    maby_subsystem([lib '/' {mstr('/'.join(path))}], [{' '.join(map(str, pos))}]);")
        for i, b in enumerate(boxes):
            a("")
            a(f"    legacy_code('slblock_generate', defs({i + 1}), lib);")
            a(f"    blk = [lib '/' {mstr(b.sfunc)}];")
            a(f"    m = maby_mask(blk, strjoin({_mlist([mstr(x) for x in b.display], 32)}, newline));")
            for add in b.adds:
                a(f"    {add}")
            if b.init:
                a(f"    m.Initialization = strjoin({_mlist([mstr(x) for x in b.init], 32)}, newline);")
            if b.sfparams:
                a(f"    set_param(blk, 'Parameters', {mstr(', '.join(b.sfparams))});")
            a("    set_param(blk, 'ShowName', 'off');")
            if b.color:
                a(f"    set_param(blk, 'BackgroundColor', {mstr(b.color)});")
            dst = "/".join(b.location + (b.name,))
            a(f"    maby_place(blk, [lib '/' {mstr(dst)}], [{' '.join(map(str, b.position))}]);")
        a("")
        a("    set_param(lib, 'EnableLBRepository', 'on');")
        a("    save_system(lib, fullfile(here, [lib '.slx']));")
        a("    close_system(lib, 0);")
        a("    copyfile('manifest.json', 'built.json');")
        a("")
        a("    addpath(here);")
        a("    fprintf('%s build (%s): %d Bloecke, %d kompiliert.\\n', lib, here, numel(defs), nnz(todo));")
        a("")
        a("end")
        L += _HELPERS
        return "\n".join(L) + "\n"


_HELPERS = """
function [todo, same] = maby_lib_state(lib, names, update)
    todo = true(1, numel(names));
    same = false;
    if ~update || ~isfile('built.json')
        return;
    end
    new = jsondecode(fileread('manifest.json'));
    old = jsondecode(fileread('built.json'));
    for k = 1:numel(names)
        n = names{k};
        todo(k) = ~isfield(old.sfuncs, n) || ~strcmp(old.sfuncs.(n), new.sfuncs.(n)) || ...
            ~isfile([n '.' mexext]) || ~isfile([n '.c']) || ~isfile([n '.tlc']);
    end
    same = ~any(todo) && strcmp(old.lib, new.lib) && isfile([lib '.slx']);
end

function maby_lib_clean(keep)
    files = dir('*_sfcn.*');
    for k = 1:numel(files)
        [~, name] = fileparts(files(k).name);
        if ~any(strcmp(name, keep))
            clear(name);
            delete(files(k).name);
        end
    end
end

function maby_subsystem(path, pos)
    add_block('built-in/Subsystem', path, 'Position', pos);
    Simulink.SubSystem.deleteContents(path);
end

function m = maby_mask(blk, display)
    names = strtrim(strsplit(get_param(blk, 'Parameters'), ','));
    names = names(~cellfun(@isempty, names));
    m = Simulink.Mask.get(blk);
    if isempty(m)
        m = Simulink.Mask.create(blk);
    end
    for k = numel(m.Parameters):-1:1
        if any(strcmp(m.Parameters(k).Name, names))
            m.removeParameter(m.Parameters(k).Name);
        end
    end
    for k = 1:numel(m.Parameters)
        if strcmp(m.Parameters(k).Name, 'ShowSpec')
            m.Parameters(k).Visible  = 'off';
            m.Parameters(k).Value    = 'off';
            m.Parameters(k).Callback = '';
        end
    end
    m.Display = display;
end

function maby_place(src, dst, pos)
    if strcmp(src, dst)
        set_param(src, 'Position', pos);
    else
        add_block(src, dst, 'CopyOption', 'nolink', 'Position', pos);
        delete_block(src);
    end
end""".split("\n")
