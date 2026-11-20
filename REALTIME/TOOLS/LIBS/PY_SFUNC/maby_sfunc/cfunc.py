import textwrap
from dataclasses import dataclass

from ._common import CType, MabySFuncError, check_ident, ctype

PARAM = "param"
INPUT = "input"
OUTPUT = "output"


@dataclass(frozen=True)
class MabySFuncArg:
    role: str
    name: str
    type: CType


@dataclass(frozen=True)
class MabySFuncCFunc:
    name: str
    args: tuple
    body: str = None

    def by_role(self, role):
        return [a for a in self.args if a.role == role]

    def bool_outputs(self):
        return [a for a in self.args if a.role == OUTPUT and a.type.c == "bool"]

    def _params(self, sl_bool):
        parts = []
        for a in self.args:
            if a.role != OUTPUT:
                parts.append(f"{a.type.c} {a.name}")
            elif sl_bool and a.type.c == "bool":
                parts.append(f"uint8_t* {a.name}")
            else:
                parts.append(f"{a.type.c}* {a.name}")
        return ", ".join(parts) or "void"

    def prototype(self):
        return f"void {self.name}({self._params(True)})"

    def impl_prototype(self):
        return f"static void {self.name}_impl({self._params(False)})"

    def impl_call(self):
        bools = {a.name for a in self.bool_outputs()}
        args = [f"&maby_{a.name}" if a.name in bools else a.name for a in self.args]
        return f"{self.name}_impl({', '.join(args)});"


class _Role:
    def __init__(self, builder, role):
        self._builder = builder
        self._role = role

    def __call__(self, name, type_):
        return self._builder._add(self._role, name, type_)

    def bool(self, name):
        return self(name, "bool")

    def int8(self, name):
        return self(name, "int8_t")

    def uint8(self, name):
        return self(name, "uint8_t")

    def int16(self, name):
        return self(name, "int16_t")

    def uint16(self, name):
        return self(name, "uint16_t")

    def int32(self, name):
        return self(name, "int32_t")

    def uint32(self, name):
        return self(name, "uint32_t")

    def float(self, name):
        return self(name, "float")

    def double(self, name):
        return self(name, "double")


class MabySFuncCFuncBuilder:
    def __init__(self, name):
        self._name = check_ident(name, "Funktionsname")
        self._args = []
        self._body = None

    def _add(self, role, name, type_):
        check_ident(name, f"Argument von {self._name}")
        if any(a.name == name for a in self._args):
            raise MabySFuncError(f"{self._name}: Argument '{name}' doppelt")
        self._args.append(MabySFuncArg(role, name, ctype(type_)))
        return self

    @property
    def param(self):
        return _Role(self, PARAM)

    @property
    def input(self):
        return _Role(self, INPUT)

    @property
    def output(self):
        return _Role(self, OUTPUT)

    def call(self, expr):
        return self.body(f"{expr.strip().rstrip(';')};")

    def body(self, code):
        if self._body is not None:
            raise MabySFuncError(f"{self._name}: Rumpf doppelt gesetzt")
        lines = [l.rstrip() for l in textwrap.dedent(code).strip("\n").split("\n")]
        self._body = "\n".join(("    " + l) if l else "" for l in lines)
        return self

    def _build(self):
        return MabySFuncCFunc(self._name, tuple(self._args), self._body)
