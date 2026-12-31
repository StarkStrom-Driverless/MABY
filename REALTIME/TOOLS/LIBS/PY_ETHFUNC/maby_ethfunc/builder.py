import json
import shutil
from pathlib import Path

from . import codegen
from .model import MabyEthFuncError, MabyEthInterface, check_ident, describe_messages, load_proto


class MabyEthInterfaceBuilder:
    def __init__(self, name):
        self.name = check_ident(name, "Interfacename")
        if self.name != self.name.lower():
            raise MabyEthFuncError(f"Interfacename '{name}' muss klein geschrieben sein (z.B. udp0)")
        self._rx = None
        self._tx = None

    def rx(self, path):
        self._rx = Path(path)
        return self

    def tx(self, path):
        self._tx = Path(path)
        return self


class MabyEthFuncBuilder:
    def __init__(self, name="eth_codec"):
        self.name = check_ident(name, "Name")
        self._root = None
        self._json = None
        self._ifaces = []

    def root(self, path):
        self._root = Path(path)
        return self

    def json(self, path):
        if not isinstance(path, (str, Path)):
            raise MabyEthFuncError("json: erwartet einen Pfad")
        self._json = Path(path)
        return self

    def _apply_json(self):
        if self._json is None:
            return
        path = self._json if self._json.is_absolute() else self._base() / self._json
        try:
            cfg = json.loads(path.read_text())
        except FileNotFoundError:
            raise MabyEthFuncError(f"{path} nicht gefunden") from None
        except json.JSONDecodeError as e:
            raise MabyEthFuncError(f"{path}: kein gültiges JSON ({e})") from None
        cfg = cfg.get("eth") if isinstance(cfg, dict) else None
        if not isinstance(cfg, dict) or not isinstance(cfg.get("interfaces"), dict):
            raise MabyEthFuncError(f"{path}: erwartet {{\"eth\": {{\"interfaces\": {{\"udp0\": {{\"rx\": \"x.proto\", \"tx\": \"y.proto\"}}}}}}}}")
        for name, ifc in cfg["interfaces"].items():
            if not isinstance(ifc, dict) or not set(ifc) <= {"rx", "tx"} or not ifc:
                raise MabyEthFuncError(f"{path}: {name} braucht \"rx\" und/oder \"tx\"")
            b = MabyEthInterfaceBuilder(name)
            for key in ("rx", "tx"):
                if key not in ifc:
                    continue
                if not isinstance(ifc[key], str) or not ifc[key]:
                    raise MabyEthFuncError(f"{path}: {name}.{key} braucht einen Proto-Pfad")
                p = Path(ifc[key])
                getattr(b, key)(p if p.is_absolute() else path.parent / p)
            self.add(b)
        self._json = None

    def add(self, iface):
        if not isinstance(iface, MabyEthInterfaceBuilder):
            raise MabyEthFuncError("add: erwartet MabyEthInterfaceBuilder")
        if any(i.name == iface.name for i in self._ifaces):
            raise MabyEthFuncError(f"Interface '{iface.name}' doppelt")
        self._ifaces.append(iface)
        return self

    def _base(self):
        return (self._root or Path.cwd()).resolve()

    def _abs(self, p):
        return (p if p.is_absolute() else self._base() / p).resolve()

    def _load(self):
        self._apply_json()
        if not self._ifaces:
            raise MabyEthFuncError("keine Interfaces")
        out = []
        for i in self._ifaces:
            if i._rx is None and i._tx is None:
                raise MabyEthFuncError(f"{i.name}: rx(...) oder tx(...) fehlt")
            d = {}
            for key, p in (("rx", i._rx), ("tx", i._tx)):
                if p is None:
                    d[key] = (None, None, ())
                    continue
                path, main, files = load_proto(self._abs(p))
                d[key] = (path, main, describe_messages(path, main, files))
            out.append((i.name, d))
        return out

    def resolve(self):
        return [MabyEthInterface(name, d["rx"][0], d["tx"][0], d["rx"][2], d["tx"][2]) for name, d in self._load()]

    def build(self, out_dir):
        out = self._abs(Path(out_dir))
        proto_dir = out / "proto"

        loaded = self._load()

        if out.is_dir():
            shutil.rmtree(out)
        proto_dir.mkdir(parents=True)

        protos = {}
        wrappers = []
        for name, d in loaded:
            for key in ("rx", "tx"):
                path, main, msgs = d[key]
                if path is None:
                    continue
                if not msgs:
                    raise MabyEthFuncError(f"{name}.{key}: {path.name} enthält keine Message")
                other = protos.get(path.name)
                if other is not None and other != path:
                    raise MabyEthFuncError(f"{path} und {other}: gleicher Dateiname")
                protos[path.name] = path
                w = proto_dir / codegen.frame_proto(name, key)
                w.write_text(codegen.wrapper_proto(name, key, path, main.package, msgs))
                wrappers.append(w)

        for p in protos.values():
            shutil.copyfile(p, proto_dir / p.name)

        codegen.run_nanopb(out, [proto_dir], [proto_dir / n for n in protos] + wrappers)

        defs, decls, includes, sources = [], [], [], []
        for name, d in loaded:
            rx, tx = d["rx"][2], d["tx"][2]
            defs.append(codegen.iface_defs(self.name, name, rx, tx))
            decls.append(codegen.iface_decls(name, rx, tx))
            includes += codegen.iface_includes(name, rx, tx)
            sources.append(codegen.iface_source(name, rx, tx))
        decls.append(codegen.common_decls([name for name, _ in loaded]))

        n = self.name
        N = n.upper()

        defs_h = [
            f"#ifndef {N}_DEFS_H", f"#define {N}_DEFS_H", "",
            "\n\n".join(defs), "",
            "#endif", ""]

        codec_h = [
            f"#ifndef {N}_H", f"#define {N}_H", "",
            "#include <stdbool.h>", "#include <stddef.h>", "#include <stdint.h>", "",
            f'#include "{n}_defs.h"', "",
            "#ifdef __cplusplus", 'extern "C" {', "#endif", "",
            "\n\n".join(decls), "",
            "#ifdef __cplusplus", "}", "#endif", "",
            "#endif", ""]

        codec_c = [
            "#include <string.h>", "",
            f'#include "{n}.h"', '#include "maby_udp.h"', '#include "pb_encode.h"', '#include "pb_decode.h"',
            *includes, "",
            "\n\n".join(sources), ""]

        files = {f"{n}_defs.h": defs_h, f"{n}.h": codec_h, f"{n}.c": codec_c}
        written = []
        for fname, lines in files.items():
            p = out / fname
            p.write_text("\n".join(lines))
            written.append(p)
        written += sorted(out.glob("*.pb.[ch]")) + sorted(proto_dir.glob("*.proto"))
        return written
