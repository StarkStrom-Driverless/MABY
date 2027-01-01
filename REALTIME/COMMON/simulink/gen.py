import argparse
import importlib.util
import json
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "TOOLS" / "LIBS" / "PY_SFUNC"))
sys.path.insert(0, str(ROOT / "TOOLS" / "LIBS" / "PY_CANFUNC"))
sys.path.insert(0, str(ROOT / "TOOLS" / "LIBS" / "PY_ETHFUNC"))

from maby_canfunc import MabyCanFuncError
from maby_ethfunc import MabyEthFuncError
from maby_sfunc import MabySFuncBuilder, MabySFuncError

GENERATORS = ("input", "output", "adc", "pwm", "tim", "eth", "can")

PIN_LISTS = {
    "input": "inputs.json",
    "output": "outputs.json",
    "adc": "adc.json",
    "pwm": "pwm.json",
}

COMMON_INCLUDE = (
    "BSP/_build/include",
    "PLAT/_build/include",
    "COMMON/maby_common/_build/include",
    "COMMON/maby_print/_build/include",
    "COMMON/maby_assert/_build/include",
)

BSP_SRC_PATH = (
    "PLAT/linux/mem",
    "BSP/linux/common",
    "COMMON/maby_print",
    "BSP/linux/uart",
)

BSP_SOURCES = (
    "maby_mem.c",
    "maby_common_io.c",
    "maby_print.c",
    "maby_uart.c",
)


def boards():
    return sorted(p.parent.relative_to(ROOT / "BSP").as_posix() for pattern in ("*/simulink", "*/*/simulink")
                  for p in (ROOT / "BSP").glob(pattern))


class Context:
    def __init__(self, target, project, build):
        self.root = ROOT
        self.project = project.resolve()
        gen = (build.resolve() / "gen" / target).as_posix()
        self.target = target
        self.bsp = ROOT / "BSP" / target / "simulink"
        self.simulink_dir = f"{gen}/simulink"
        self.can_dir = f"{gen}/can"
        self.eth_dir = f"{gen}/eth"
        if target not in boards():
            raise SystemExit(f"Board '{target}' unbekannt, vorhanden: {', '.join(boards())}")

    def json(self, name):
        return str(self.bsp / name)

    def can_channels(self):
        path = self.bsp / "can.json"
        try:
            channels = json.loads(path.read_text())["channels"]
        except (OSError, json.JSONDecodeError, KeyError, TypeError) as e:
            raise MabyCanFuncError(f"{path}: erwartet {{\"channels\": [\"can0\", ...]}} ({e})") from None
        return channels

    def empty(self, name):
        path = self.bsp / PIN_LISTS[name] if name in PIN_LISTS else None
        if path is None or not path.is_file():
            return False
        try:
            return json.loads(path.read_text()) == []
        except json.JSONDecodeError:
            return False

    def simulink_out(self, name):
        return f"{self.simulink_dir}/{name}"

    def builder(self, name, bsp=True):
        b = MabySFuncBuilder(name).root(self.root).include(*COMMON_INCLUDE)
        if bsp:
            b.src_path(*BSP_SRC_PATH).sources(*BSP_SOURCES)
        return b


def load(name):
    path = HERE / name / f"gen_{name}.py"
    spec = importlib.util.spec_from_file_location(f"gen_{name}", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    parser = argparse.ArgumentParser(description="Erzeugt die Simulink-Libraries und den CAN-/ETH-Code.")
    parser.add_argument("--project", required=True, type=Path, help="maby.json des Projekts")
    parser.add_argument("--build", type=Path, help="Ausgabeordner, Standard: _BUILD neben der maby.json")
    parser.add_argument("--target", required=True, help="Board-Ordner unter BSP, z.B. am263p4/lp oder linux")
    parser.add_argument("--only", nargs="+", choices=GENERATORS, help="nur diese Generatoren")
    args = parser.parse_args()

    ctx = Context(args.target, args.project, args.build or args.project.resolve().parent / "_BUILD")
    for name in args.only or GENERATORS:
        if ctx.empty(name):
            shutil.rmtree(ctx.simulink_out(name), ignore_errors=True)
            print(f"{name}: {PIN_LISTS[name]} ist leer, keine Library")
            continue
        try:
            written = load(name).generate(ctx)
        except (MabySFuncError, MabyCanFuncError, MabyEthFuncError) as e:
            print(f"{name}: FEHLER: {e}", file=sys.stderr)
            return 1
        print(f"{name}: {len(written)} Dateien")
        for p in written:
            print(f"    {p}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
