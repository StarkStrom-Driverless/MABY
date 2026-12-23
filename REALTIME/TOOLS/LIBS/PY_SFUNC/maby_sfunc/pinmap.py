import json
from pathlib import Path

from ._common import MabySFuncError, check_ident


SYSCONFIG_KEY = "sysconfig"


class MabySFuncPinMap:
    def __init__(self, entries=None, path=None):
        self._path = Path(path) if path is not None else None
        self._source = str(path) if path is not None else "<inline>"
        self.names = None
        self.fields = None
        self.values = None
        if entries is not None:
            self._load(entries)

    @classmethod
    def from_json(cls, path):
        return cls(path=path)

    def resolve(self, root):
        if self.names is None:
            path = self._path if self._path.is_absolute() else Path(root) / self._path
            self._source = str(path)
            try:
                entries = json.loads(path.read_text())
            except FileNotFoundError:
                raise MabySFuncError(f"Pin-Liste {path} nicht gefunden") from None
            except json.JSONDecodeError as e:
                raise MabySFuncError(f"{path}: kein gültiges JSON ({e})") from None
            self._load(entries)
        return self

    def _load(self, entries):
        src = self._source
        if not isinstance(entries, list) or not entries:
            raise MabySFuncError(f"{src}: muss eine nicht-leere Liste sein")
        names, fields = [], None
        for i, e in enumerate(entries):
            if not isinstance(e, dict) or not isinstance(e.get("name"), str) or not e["name"]:
                raise MabySFuncError(f"{src}: Eintrag {i} braucht ein Feld 'name'")
            keys = [k for k in e if k not in ("name", SYSCONFIG_KEY)]
            if fields is None:
                fields = keys
                for k in fields:
                    check_ident(k, f"{src}: Feld")
            elif set(keys) != set(fields):
                raise MabySFuncError(f"{src}: Eintrag '{e['name']}' hat andere Felder als der erste Eintrag")
            for k in keys:
                v = e[k]
                if isinstance(v, bool) or not isinstance(v, int):
                    raise MabySFuncError(f"{src}: '{e['name']}'.{k} muss eine ganze Zahl sein")
            names.append(e["name"])
        if len(set(names)) != len(names):
            raise MabySFuncError(f"{src}: doppelte Namen")
        if not fields:
            raise MabySFuncError(f"{src}: Einträge haben außer 'name' keine Felder")
        self.names = names
        self.fields = fields
        self.values = {f: [e[f] for e in entries] for f in fields}
        return self
