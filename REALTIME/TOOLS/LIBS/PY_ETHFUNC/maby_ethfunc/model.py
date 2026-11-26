import re
import shutil
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path

from google.protobuf import descriptor_pb2


class MabyEthFuncError(Exception):
    pass


RESERVED = {"auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum",
            "extern", "float", "for", "goto", "if", "inline", "int", "long", "register", "restrict", "return",
            "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void",
            "volatile", "while", "bool", "true", "false", "NULL",
            "timestamp", "seq", "ack", "overrun"}

_IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

F = descriptor_pb2.FieldDescriptorProto

C_TYPES = {
    F.TYPE_DOUBLE: "double",
    F.TYPE_FLOAT: "float",
    F.TYPE_INT32: "int32_t",
    F.TYPE_SINT32: "int32_t",
    F.TYPE_SFIXED32: "int32_t",
    F.TYPE_INT64: "int64_t",
    F.TYPE_SINT64: "int64_t",
    F.TYPE_SFIXED64: "int64_t",
    F.TYPE_UINT32: "uint32_t",
    F.TYPE_FIXED32: "uint32_t",
    F.TYPE_UINT64: "uint64_t",
    F.TYPE_FIXED64: "uint64_t",
    F.TYPE_BOOL: "bool",
    F.TYPE_ENUM: "int32_t",
}


def check_ident(name, what):
    if not isinstance(name, str) or not _IDENT.match(name):
        raise MabyEthFuncError(f"{what} '{name}' ist kein gültiger C-Bezeichner")
    return name


def snake(name):
    s = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1_\2", name)
    s = re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", s)
    return s.lower()


def camel(name):
    return "".join(p[:1].upper() + p[1:] for p in re.split(r"[_\W]+", name) if p)


@dataclass(frozen=True)
class MabyEthField:
    name: str
    c_name: str
    c_type: str
    path: str
    has: tuple
    phys: bool = False


@dataclass(frozen=True)
class MabyEthMessage:
    name: str
    c_name: str
    pb_type: str
    tag: int
    fields: tuple


@dataclass(frozen=True)
class MabyEthInterface:
    name: str
    rx_proto: Path
    tx_proto: Path
    rx: tuple
    tx: tuple


def protoc():
    exe = shutil.which("protoc")
    if exe is None:
        raise MabyEthFuncError("protoc nicht gefunden")
    return exe


def load_proto(path):
    path = Path(path).resolve()
    if not path.is_file():
        raise MabyEthFuncError(f"Proto {path} nicht gefunden")
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "set.pb"
        res = subprocess.run(
            [protoc(), f"-I{path.parent}", "--include_imports", f"--descriptor_set_out={out}", path.name],
            capture_output=True, text=True)
        if res.returncode != 0:
            raise MabyEthFuncError(f"Proto {path} nicht lesbar:\n{res.stderr.strip()}")
        fds = descriptor_pb2.FileDescriptorSet.FromString(out.read_bytes())
    files = {f.name: f for f in fds.file}
    main = files.get(path.name)
    if main is None:
        raise MabyEthFuncError(f"Proto {path}: Datei nicht im Descriptor-Set")
    if main.syntax not in ("", "proto2", "proto3"):
        raise MabyEthFuncError(f"Proto {path}: Syntax '{main.syntax}' nicht unterstützt")
    return path, main, files


def _types(files):
    out = {}

    def walk(f, prefix, msgs):
        for m in msgs:
            full = f"{prefix}.{m.name}"
            out[full] = (f, m)
            walk(f, full, m.nested_type)

    for f in files.values():
        walk(f, f".{f.package}" if f.package else "", f.message_type)
    return out


def pb_c_name(full):
    return full.lstrip(".").replace(".", "_")


def _has(f, fd):
    if fd.label == F.LABEL_REQUIRED or fd.label == F.LABEL_REPEATED:
        return False
    if fd.type == F.TYPE_MESSAGE:
        return True
    if f.syntax == "proto3":
        return fd.proto3_optional
    return True


def _flatten(where, types, file, msg, prefix, path, has, stack):
    out = []
    for fd in msg.field:
        what = f"{where}.{fd.name}"
        if fd.label == F.LABEL_REPEATED:
            raise MabyEthFuncError(f"{what}: repeated wird nicht unterstützt")
        if fd.HasField("oneof_index") and not fd.proto3_optional:
            raise MabyEthFuncError(f"{what}: oneof wird nicht unterstützt")
        name = f"{prefix}{fd.name}"
        fpath = f"{path}{fd.name}"
        fhas = has + ((f"{path}has_{fd.name}",) if _has(file, fd) else ())
        if fd.type == F.TYPE_MESSAGE:
            if fd.type_name in stack:
                raise MabyEthFuncError(f"{what}: rekursive Message")
            sub_file, sub = types[fd.type_name]
            out += _flatten(what, types, sub_file, sub, f"{name}_", f"{fpath}.", fhas, stack + (fd.type_name,))
            continue
        c_type = C_TYPES.get(fd.type)
        if c_type is None:
            raise MabyEthFuncError(f"{what}: Typ {F.Type.Name(fd.type)} wird nicht unterstützt")
        c_name = snake(name)
        check_ident(c_name, f"{where}: Feld")
        if c_name in RESERVED:
            c_name += "_"
        out.append(MabyEthField(name, c_name, c_type, fpath, fhas))
    return out


def describe_messages(path, main, files):
    types = _types(files)
    prefix = f".{main.package}" if main.package else ""
    out = []
    for tag, m in enumerate(main.message_type, start=1):
        full = f"{prefix}.{m.name}"
        fields = _flatten(f"{path.name}:{m.name}", types, main, m, "", "", (), (full,))
        names = [f.c_name for f in fields]
        dup = {n for n in names if names.count(n) > 1}
        if dup:
            raise MabyEthFuncError(f"{path.name}:{m.name}: Feldnamen nach dem Ausrollen doppelt: {sorted(dup)}")
        out.append(MabyEthMessage(m.name, snake(m.name), pb_c_name(full), tag, tuple(fields)))
    names = [m.c_name for m in out]
    dup = {n for n in names if names.count(n) > 1}
    if dup:
        raise MabyEthFuncError(f"{path.name}: Messagenamen doppelt: {sorted(dup)}")
    return tuple(out)
