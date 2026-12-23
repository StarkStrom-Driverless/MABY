import argparse
import csv
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

LISTS = {
    "input": ("inputs.json", ("bank", "pin_num")),
    "output": ("outputs.json", ("bank", "pin_num")),
    "adc": ("adc.json", ("core", "channel")),
    "pwm": ("pwm.json", ("base", "channel")),
}

ADC_CORES = 5
ADC_CHANNELS = 6
PWM_CHANNELS = "AB"
PULLS = {"none": "nopull", "up": "pu", "down": "pd"}
SYSCONFIG_KEY = "sysconfig"
SYSCONFIG_FIELDS = {"input": {"pin", "pull"}, "output": {"pin", "pull"}, "pwm": {"pin"}, "adc": set()}
STATE = "sysconfig.state.json"
LOG = "sysconfig.log"
BOARD_FILE = "sysconfig.json"


class SysConfigError(Exception):
    pass


class Pin:
    def __init__(self, block, kind, name, entry, pads):
        self.block = block
        self.kind = kind
        self.name = name
        self.extra = entry.get(SYSCONFIG_KEY, {})
        self.values = tuple(entry[f] for f in LISTS[kind][1])
        self.pad = self.extra.get("pin") or pads.find(self)

    @property
    def signal(self):
        if self.kind == "adc":
            return "ADC{}_AIN{}".format(*self.values)
        if self.kind == "pwm":
            return f"EPWM{self.values[0]}_{PWM_CHANNELS[self.values[1]]}"
        return f"GPIO{self.values[1]}"

    @property
    def instance(self):
        if self.kind == "adc":
            return f"MABY_SL_ADC{self.values[0]}"
        if self.kind == "pwm":
            return f"MABY_SL_EPWM{self.values[0]}"
        return f"MABY_SL_{self.signal}_" + re.sub(r"\W", "_", self.name, flags=re.ASCII).upper()

    def __str__(self):
        return f"{self.block} ({self.kind} {self.name})"


class Pads:
    def __init__(self, path, package):
        data = read_json(path)
        try:
            packages = {p["name"]: p for p in data["packages"].values()}
            if package not in packages:
                raise SysConfigError(f"Package {package} unbekannt, {path} kennt: {', '.join(packages)}")
            ids = {p["devicePinID"] for p in packages[package]["packagePin"]}
            self.names = {data["devicePins"][i]["name"] for i in ids}
            self.signals = {}
            for mux in data["muxes"]:
                if mux["devicePinID"] in ids:
                    pad = data["devicePins"][mux["devicePinID"]]["name"]
                    for setting in mux["muxSetting"]:
                        self.signals.setdefault(data["peripheralPins"][setting["peripheralPinID"]]["name"], set()).add(pad)
        except (KeyError, TypeError) as e:
            raise SysConfigError(f"{path}: unerwarteter Aufbau ({e!r})") from None

    def find(self, pin):
        if pin.kind == "adc":
            return pin.signal
        found = sorted(self.signals.get(pin.signal, ()))
        if not found:
            raise SysConfigError(f"{pin}: {pin.signal} liegt bei diesem Package auf keinem Pin")
        if len(found) > 1 and pin.signal not in found and pin.name not in found:
            raise SysConfigError(f"{pin}: {pin.signal} liegt auf mehreren Pins ({', '.join(found)}) "
                                 f"-> in der Pin-Liste '{SYSCONFIG_KEY}': {{ \"pin\": ... }} angeben")
        pad = next((n for n in (pin.name, pin.signal) if n in found), found[0])
        if pin.name in self.names and pin.name != pad:
            raise SysConfigError(f"{pin}: {pin.signal} aus der Pin-Liste ist {pad}, nicht {pin.name}")
        return pad


def read_json(path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        raise SysConfigError(f"{path} nicht gefunden") from None
    except json.JSONDecodeError as e:
        raise SysConfigError(f"{path}: kein gültiges JSON ({e})") from None


def write_if_changed(path, text):
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")


def check_entry(path, kind, entry):
    name = entry["name"]
    for f in LISTS[kind][1]:
        if isinstance(entry.get(f), bool) or not isinstance(entry.get(f), int):
            raise SysConfigError(f"{path}: '{name}'.{f} muss eine ganze Zahl sein")
    extra = entry.get(SYSCONFIG_KEY, {})
    if not isinstance(extra, dict):
        raise SysConfigError(f"{path}: '{name}'.{SYSCONFIG_KEY} muss ein Objekt sein")
    unknown = set(extra) - SYSCONFIG_FIELDS[kind]
    if unknown:
        allowed = ", ".join(sorted(SYSCONFIG_FIELDS[kind])) or "keine"
        raise SysConfigError(f"{path}: '{name}'.{SYSCONFIG_KEY}: unbekannt: {', '.join(sorted(unknown))} (erlaubt: {allowed})")
    if "pin" in extra and (not isinstance(extra["pin"], str) or not extra["pin"]):
        raise SysConfigError(f"{path}: '{name}'.{SYSCONFIG_KEY}.pin muss ein Pin-Name sein")
    if extra.get("pull", "none") not in PULLS:
        raise SysConfigError(f"{path}: '{name}'.{SYSCONFIG_KEY}.pull muss {', '.join(PULLS)} sein")
    if kind == "adc" and not (0 <= entry["core"] < ADC_CORES and 0 <= entry["channel"] < ADC_CHANNELS):
        raise SysConfigError(f"{path}: '{name}': core 0..{ADC_CORES - 1}, channel 0..{ADC_CHANNELS - 1} erlaubt")
    if kind == "pwm" and not (entry["base"] >= 0 and 0 <= entry["channel"] < len(PWM_CHANNELS)):
        raise SysConfigError(f"{path}: '{name}': base >= 0, channel 0..{len(PWM_CHANNELS) - 1} erlaubt")


def load_pins(pins_file, board, model_code, device_data, package):
    if not pins_file.is_file():
        if any(model_code.glob("*.c")):
            raise SysConfigError(f"{pins_file} fehlt, der Modellcode in {model_code} ist aber da "
                                 "-> model_build in MATLAB erneut ausführen")
        return []

    data = read_json(pins_file)
    name = f"{board.parent.name}/{board.name}"
    if data.get("board") != name:
        raise SysConfigError(f"{pins_file} gehört zum Board {data.get('board')}, gebaut wird {name} "
                             "-> model_build in MATLAB erneut ausführen")
    blocks = data["blocks"]
    if not blocks:
        return []

    pads = Pads(device_data, package)
    lists, errors, pins = {}, [], []
    for b in blocks:
        kind, name = b["type"], b["pin"]
        file, fields = LISTS[kind]
        path = board / "simulink" / file
        if kind not in lists:
            lists[kind] = {e["name"]: e for e in read_json(path)}
        where = f"{b['block']} ({kind} {name})"
        entry = lists[kind].get(name)
        if entry is None:
            errors.append(f"{where}: Pin unbekannt, {path} kennt: {', '.join(lists[kind])}")
            continue
        check_entry(path, kind, entry)
        stale = [f"{f} = {b['values'][f]} statt {entry[f]}" for f in fields if b.get("values", {}).get(f, entry[f]) != entry[f]]
        if stale:
            errors.append(f"{where}: im Modellcode steht {', '.join(stale)} ({path}) "
                          f"-> build_libs('am263p4/{board.name}') und model_build erneut ausführen")
            continue
        try:
            pins.append(Pin(b["block"], kind, name, entry, pads))
        except SysConfigError as e:
            errors.append(str(e))

    used = {}
    for p in pins:
        other = used.setdefault(p.pad, p)
        if other is not p:
            errors.append(f"Pin {p.pad} ist doppelt belegt: {other} und {p}")
    if errors:
        raise SysConfigError("\n".join(errors))
    return pins


def model_pins_enabled(board):
    path = board / "simulink" / BOARD_FILE
    if not path.is_file():
        return False
    data = read_json(path)
    if not isinstance(data, dict) or set(data) != {"model_pins"} or not isinstance(data["model_pins"], bool):
        raise SysConfigError(f'{path}: erwartet {{ "model_pins": true }} oder {{ "model_pins": false }}')
    return data["model_pins"]


def js(value):
    return json.dumps(value, ensure_ascii=False)


def groups(pins, kind):
    result = {}
    for p in pins:
        if p.kind == kind:
            result.setdefault(p.values[0], {})[p.values[1]] = p
    return sorted(result.items())


def render_adc(pins):
    lines = []
    for core, channels in groups(pins, "adc"):
        name = next(iter(channels.values())).instance
        lines += ["pin = adc.addInstance();", f"pin.$name = {js(name)};", f"pin.ADC.$assign = {js(f'ADC{core}')};"]
        lines += [f"pin.ADC.AIN{c}.$used = false;" for c in range(ADC_CHANNELS) if c not in channels]
    return lines


def render_epwm(pins):
    lines = []
    for base, channels in groups(pins, "pwm"):
        name = next(iter(channels.values())).instance
        lines += ["pin = epwm.addInstance();", f"pin.$name = {js(name)};",
                  'pin.epwmTimebase_emulationMode = "EPWM_EMULATION_FREE_RUN";',
                  f"pin.EPWM.$assign = {js(f'EPWM{base}')};"]
        for i, c in enumerate(PWM_CHANNELS):
            if i in channels:
                lines.append(f"pin.EPWM.{c}.$assign = {js(channels[i].pad)};")
            else:
                lines.append(f"pin.EPWM.{c}.$used = false;")
    return lines


def render_gpio(pins):
    lines = []
    for p in sorted((p for p in pins if p.kind in ("input", "output")), key=lambda p: (p.kind, p.values)):
        lines += ["pin = gpio.addInstance();", f"pin.$name = {js(p.instance)};",
                  f"pin.pinDir = {js(p.kind.upper())};",
                  f"pin.pu_pd = {js(PULLS[p.extra.get('pull', 'none')])};",
                  f"pin.GPIO_n.$assign = {js(p.pad)};"]
    return lines


def render(pins):
    parts = (("adc", render_adc(pins)), ("epwm", render_epwm(pins)), ("gpio", render_gpio(pins)))
    parts = [(module, lines) for module, lines in parts if lines]
    if not parts:
        return ""
    out = ["", "/**", " * Pins aus dem Simulink-Modell, erzeugt von BSP/_build/gen_syscfg.py.", " */", "{"]
    out += [f'const {m} = scripting.addModule("/drivers/{m}/{m}", {{}}, false);' for m, _ in parts]
    out += ["let pin;"]
    for _, lines in parts:
        out += [""] + lines
    return "\n".join(out + ["}", ""])


def explain(output, pins):
    lines = output.splitlines()
    found = []
    for i, line in enumerate(lines):
        if not re.match(r"\s*error\b", line, re.IGNORECASE) or re.match(r"\d+ error", line):
            continue
        text = re.sub(r"\s*valid options are\s*$", "", line.strip())
        for more in lines[i + 1:]:
            if not more.startswith("\t"):
                break
            text += "\n    " + more.strip()
        for p in pins:
            if re.search(rf"(?<!\w)({re.escape(p.instance)}|{re.escape(p.pad)})(?!\w)", text):
                text += f"\n    Block: {p}"
        found.append(text)
    return "\n".join(found) or "\n".join(lines[-40:])


def check_gpio(header, pins):
    defines = dict(re.findall(r"#define\s+(\w+)\s+\((\w+)\)", header.read_text(encoding="utf-8")))
    errors = []
    for p in pins:
        if p.kind not in ("input", "output"):
            continue
        bank, num = p.values
        got_num = defines.get(f"{p.instance}_PIN")
        got_bank = defines.get(f"{p.instance}_BASE_ADDR", "")
        if got_num != str(num):
            errors.append(f"{p}: {p.pad} ist GPIO{got_num}, in der Pin-Liste steht pin_num {num}")
        if got_bank != f"CSL_GPIO{bank}_U_BASE":
            m = re.search(r"GPIO(\d+)", got_bank)
            errors.append(f"{p}: der Modell-Kern benutzt GPIO-bank {m.group(1) if m else '?'}, in der Pin-Liste steht bank {bank}")
    if errors:
        raise SysConfigError("\n".join(errors))


def check_manual(out, pins):
    with open(out / "pinmux.csv", encoding="utf-8", newline="") as f:
        selected = {row[1]: row[2] for row in csv.reader(f) if len(row) > 2}
    header = (out / "ti_drivers_config.h").read_text(encoding="utf-8")
    dirs = {}
    for name, num in re.findall(r"#define\s+(\w+)_PIN\s+\((\d+)\)", header):
        m = re.search(rf"#define\s+{name}_DIR\s+\(GPIO_DIRECTION_(\w+)\)", header)
        if m:
            dirs[int(num)] = m.group(1)
    found = []
    for p in pins:
        if selected.get(p.pad) != p.signal:
            found.append(f"{p}: {p.pad} ist in der .syscfg nicht als {p.signal} eingetragen")
        elif p.kind in ("input", "output") and dirs.get(p.values[1]) != p.kind.upper():
            found.append(f"{p}: {p.pad} ist in der .syscfg als {dirs.get(p.values[1])} eingetragen")
    return found


def warn(text):
    print("SysConfig: WARNUNG:\n  " + text.replace("\n", "\n  "), file=sys.stderr, flush=True)


def run(args):
    model_pins = model_pins_enabled(args.board)
    warning = None
    try:
        pins = load_pins(args.pins, args.board, args.model_code, args.device_data, args.package)
    except SysConfigError as e:
        if model_pins:
            raise
        pins, warning = [], str(e)

    cmd = [str(args.cli), "--product", str(args.product), "--part", args.part, "--package", args.package]
    digest = hashlib.sha256(Path(__file__).read_bytes())
    for core in args.cores:
        base = args.board / core / f"{core}.syscfg"
        if not base.is_file():
            raise SysConfigError(f"{base} nicht gefunden")
        text = base.read_text(encoding="utf-8")
        if core == args.model_core and model_pins:
            text += render(pins)
        merged = args.output / core / f"{core}.syscfg"
        write_if_changed(merged, text)
        digest.update(text.encode("utf-8"))
        cmd += ["--script", str(merged), "--context", core.replace("_", "-"), "--output", str(merged.parent)]
    digest.update("\0".join(cmd).encode("utf-8"))
    digest.update(json.dumps([model_pins, warning, [(str(p), p.values, p.pad) for p in pins]]).encode("utf-8"))

    state_file = args.output / STATE
    state = json.loads(state_file.read_text(encoding="utf-8")) if state_file.is_file() else {}
    if not args.force and state.get("hash") == digest.hexdigest() and all(Path(f).is_file() for f in state["files"]):
        return
    state_file.unlink(missing_ok=True)

    print(f"SysConfig {' '.join(args.cores)} ({len(pins) if model_pins else 'keine'} Simulink-Pins)", flush=True)
    if not model_pins:
        print(f"SysConfig: {args.board.name} ist nicht auf Pins aus dem Modell umgestellt "
              f"(simulink/{BOARD_FILE}), es gelten nur die Pins der .syscfg", flush=True)
    result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace")
    log = args.output / LOG
    log.write_text(result.stdout, encoding="utf-8")
    if result.returncode != 0:
        raise SysConfigError(f"{explain(result.stdout, pins)}\nVollständige Ausgabe: {log}")

    if model_pins:
        check_gpio(args.output / args.model_core / "ti_drivers_config.h", pins)
    else:
        found = ([warning] if warning else []) + check_manual(args.output / args.model_core, pins)
        if found:
            warn("\n".join(found))

    files = sorted(str(f) for core in args.cores for f in (args.output / core).glob("*.[ch]"))
    state_file.write_text(json.dumps({"hash": digest.hexdigest(), "files": files}, indent=1), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Baut die .syscfg je Kern aus Basisdatei und Simulink-Pins und ruft SysConfig auf.")
    parser.add_argument("--cli", type=Path, required=True)
    parser.add_argument("--product", type=Path, required=True)
    parser.add_argument("--device-data", type=Path, required=True, help="Pin-Daten des Bausteins aus der SysConfig-Installation")
    parser.add_argument("--part", required=True)
    parser.add_argument("--package", required=True)
    parser.add_argument("--board", type=Path, required=True, help="BSP-Ordner des Boards")
    parser.add_argument("--cores", nargs="+", required=True)
    parser.add_argument("--model-core", required=True, help="Kern, auf dem das Modell läuft")
    parser.add_argument("--model-code", type=Path, required=True, help="Ordner mit dem erzeugten Modellcode")
    parser.add_argument("--pins", type=Path, required=True, help="Pin-Datei von model_build")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--force", action="store_true", help="auch ohne Änderung ausführen")
    args = parser.parse_args()

    try:
        run(args)
    except SysConfigError as e:
        print("SysConfig: FEHLER:\n  " + str(e).replace("\n", "\n  "), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
