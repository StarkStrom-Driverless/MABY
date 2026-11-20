import math
import re
from dataclasses import dataclass


class MabySFuncError(Exception):
    pass


_IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
_MATLAB_IDENT = re.compile(r"^[A-Za-z][A-Za-z0-9_]{0,62}$")


def check_ident(name, what):
    if not isinstance(name, str) or not _IDENT.match(name):
        raise MabySFuncError(f"{what} '{name}' ist kein gültiger C-Bezeichner")
    return name


def check_matlab_ident(name, what):
    if not isinstance(name, str) or not _MATLAB_IDENT.match(name):
        raise MabySFuncError(f"{what} '{name}' ist kein gültiger MATLAB-Bezeichner (max. 63 Zeichen)")
    return name


def snake(name):
    s = re.sub(r"[^0-9A-Za-z]+", "_", name).strip("_").lower()
    if not s:
        raise MabySFuncError(f"Aus '{name}' lässt sich kein Bezeichner bilden")
    if not s[0].isalpha():
        s = "x_" + s
    return s


def mstr(s):
    return "'" + str(s).replace("'", "''") + "'"


def mcell(items):
    return "{" + ", ".join(mstr(i) for i in items) + "}"


def mnum(v):
    if isinstance(v, bool):
        return "1" if v else "0"
    if isinstance(v, float):
        if math.isinf(v):
            return "Inf" if v > 0 else "-Inf"
        return repr(v)
    return str(v)


@dataclass(frozen=True)
class CType:
    c: str
    sl: str
    cast: str
    lo: float
    hi: float
    integer: bool

    def contains(self, v):
        if isinstance(v, bool):
            v = int(v)
        if not isinstance(v, (int, float)):
            return False
        if self.integer and v != int(v):
            return False
        return self.lo <= v <= self.hi


_TYPES = {
    "bool": CType("bool", "boolean", "logical", 0, 1, True),
    "int8_t": CType("int8_t", "int8", "int8", -2**7, 2**7 - 1, True),
    "uint8_t": CType("uint8_t", "uint8", "uint8", 0, 2**8 - 1, True),
    "int16_t": CType("int16_t", "int16", "int16", -2**15, 2**15 - 1, True),
    "uint16_t": CType("uint16_t", "uint16", "uint16", 0, 2**16 - 1, True),
    "int32_t": CType("int32_t", "int32", "int32", -2**31, 2**31 - 1, True),
    "uint32_t": CType("uint32_t", "uint32", "uint32", 0, 2**32 - 1, True),
    "float": CType("float", "single", "single", -3.4028234663852886e38, 3.4028234663852886e38, False),
    "double": CType("double", "double", "double", -math.inf, math.inf, False),
}

_ALIASES = {
    "boolean": "bool",
    "int8": "int8_t",
    "uint8": "uint8_t",
    "int16": "int16_t",
    "uint16": "uint16_t",
    "int32": "int32_t",
    "uint32": "uint32_t",
    "single": "float",
}


def ctype(name):
    key = _ALIASES.get(name, name)
    if key not in _TYPES:
        raise MabySFuncError(f"Unbekannter Typ '{name}' (erlaubt: {', '.join(_TYPES)})")
    return _TYPES[key]
