import json
from pathlib import Path

from . import codegen
from .model import MabyCanFuncError, check_ident, describe, filter_db, load_dbc


class MabyCanChannelBuilder:
    def __init__(self, name):
        self.name = check_ident(name, "Kanalname")
        if self.name != self.name.lower():
            raise MabyCanFuncError(f"Kanalname '{name}' muss klein geschrieben sein (z.B. can0)")
        self._dbc = None

    def dbc(self, path):
        self._dbc = Path(path)
        return self


class MabyCanFuncBuilder:
    def __init__(self, name="can_codec"):
        self.name = check_ident(name, "Name")
        self._root = None
        self._node = None
        self._json = None
        self._available = None
        self.skipped = []
        self._channels = []

    def root(self, path):
        self._root = Path(path)
        return self

    def node(self, name):
        if not isinstance(name, str) or not name:
            raise MabyCanFuncError("node muss ein nicht-leerer String sein")
        self._node = name
        return self

    def json(self, path):
        if not isinstance(path, (str, Path)):
            raise MabyCanFuncError("json: erwartet einen Pfad")
        self._json = Path(path)
        return self

    def available(self, channels):
        self._available = set(channels)
        return self

    def _apply_json(self):
        if self._json is None:
            return
        path = self._json if self._json.is_absolute() else self._base() / self._json
        try:
            cfg = json.loads(path.read_text())
        except FileNotFoundError:
            raise MabyCanFuncError(f"{path} nicht gefunden") from None
        except json.JSONDecodeError as e:
            raise MabyCanFuncError(f"{path}: kein gültiges JSON ({e})") from None
        cfg = cfg.get("can") if isinstance(cfg, dict) else None
        if not isinstance(cfg, dict) or not isinstance(cfg.get("node"), str) or not isinstance(cfg.get("channels"), dict):
            raise MabyCanFuncError(f"{path}: erwartet {{\"can\": {{\"node\": \"...\", \"channels\": {{\"can0\": {{\"dbc\": \"x.dbc\"}}, ...}}}}}}")
        if self._node is not None and self._node != cfg["node"]:
            raise MabyCanFuncError(f"{path}: node '{cfg['node']}' widerspricht node('{self._node}')")
        self._node = cfg["node"]
        for name, channel in cfg["channels"].items():
            dbc = channel.get("dbc") if isinstance(channel, dict) and set(channel) == {"dbc"} else None
            if not isinstance(dbc, str) or not dbc:
                raise MabyCanFuncError(f"{path}: {name} muss {{\"dbc\": \"x.dbc\"}} sein")
            if self._available is not None and name not in self._available:
                self.skipped.append(name)
                continue
            p = Path(dbc)
            self.add(MabyCanChannelBuilder(name).dbc(p if p.is_absolute() else path.parent / p))
        self._json = None

    def add(self, channel):
        if not isinstance(channel, MabyCanChannelBuilder):
            raise MabyCanFuncError("add: erwartet MabyCanChannelBuilder")
        if any(c.name == channel.name for c in self._channels):
            raise MabyCanFuncError(f"Kanal '{channel.name}' doppelt")
        self._channels.append(channel)
        return self

    def _base(self):
        return (self._root or Path.cwd()).resolve()

    def _load(self):
        self._apply_json()
        if self._node is None:
            raise MabyCanFuncError("node(...) fehlt")
        if not self._channels:
            raise MabyCanFuncError("keine Kanäle")
        base = self._base()
        out = []
        for c in self._channels:
            if c._dbc is None:
                raise MabyCanFuncError(f"{c.name}: dbc(...) fehlt")
            path = c._dbc if c._dbc.is_absolute() else base / c._dbc
            db, tx, rx = filter_db(load_dbc(path), self._node)
            out.append((c.name, path.resolve(), db, tx, rx))
        return out

    def resolve(self):
        return [describe(ch, path, tx, rx) for ch, path, _, tx, rx in self._load()]

    def build(self, out_dir):
        out = Path(out_dir)
        out = (out if out.is_absolute() else self._base() / out).resolve()

        license_text = ""
        defs, types, decls, sources = [codegen.common_defs_block()], [codegen.common_types()], [], []
        names = []
        for ch, path, db, tx, rx in sorted(self._load(), key=lambda c: codegen.channel_index(c[0])):
            names.append(ch)
            info = describe(ch, path, tx, rx)
            header, source = codegen.run_cantools(ch, db)
            license_text = license_text or codegen.cantools_license(header)
            cdefs, cdecls = codegen.split_header(ch, header)
            defs.append("\n".join(codegen.channel_defs(self.name, ch, info.rx, info.tx)))
            defs += cdefs
            types.append(codegen.channel_types(ch))
            decls += cdecls
            decls.append(codegen.channel_decls(ch, info.rx, info.tx))
            sources.append(codegen.strip_source(ch, source))
            sources.append(codegen.channel_source(ch, info.rx, info.tx))
        decls.append(codegen.common_decls(names))
        sources.append(codegen.common_source(names))

        n = self.name
        N = n.upper()
        head = [license_text, ""] if license_text else []

        defs_h = head + [
            f"#ifndef {N}_DEFS_H", f"#define {N}_DEFS_H", "",
            "#ifndef EINVAL", "#define EINVAL 22", "#endif", "",
            f'#define {N}_NODE "{self._node}"', "",
            "\n\n".join(defs), "",
            "#endif", ""]

        codec_h = head + [
            f"#ifndef {N}_H", f"#define {N}_H", "",
            "#include <stdbool.h>", "#include <stddef.h>", "#include <stdint.h>", "",
            f'#include "{n}_defs.h"', "",
            "#ifdef __cplusplus", 'extern "C" {', "#endif", "",
            "\n\n".join(types), "",
            "\n\n".join(decls), "",
            "#ifdef __cplusplus", "}", "#endif", "",
            "#endif", ""]

        codec_c = head + [
            "#include <string.h>", "",
            f'#include "{n}.h"', "",
            "\n\n".join(sources), ""]

        out.mkdir(parents=True, exist_ok=True)
        files = {f"{n}_defs.h": defs_h, f"{n}.h": codec_h, f"{n}.c": codec_c}
        written = []
        for fname, lines in files.items():
            p = out / fname
            p.write_text("\n".join(lines))
            written.append(p)
        return written
