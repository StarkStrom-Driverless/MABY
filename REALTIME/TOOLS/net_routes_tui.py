#!/usr/bin/env python3
import argparse
import curses
import ipaddress
import json
import os
import subprocess
import sys

DEFAULT_CONFIG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "net_routes_tui.json")


def run(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode, (p.stdout + p.stderr).strip()


def interfaces():
    rc, out = run(["ip", "-j", "addr", "show"])
    if rc != 0:
        return []
    result = []
    for link in json.loads(out):
        name = link.get("ifname", "")
        if name == "lo" or link.get("link_type") not in ("ether", None):
            continue
        addrs = [f"{a['local']}/{a['prefixlen']}" for a in link.get("addr_info", []) if a.get("family") == "inet"]
        result.append((name, link.get("operstate", "?"), addrs))
    return result


def host_routes():
    rc, out = run(["ip", "-j", "route", "show"])
    if rc != 0:
        return {}
    result = {}
    for r in json.loads(out):
        dst = r.get("dst", "")
        if dst == "default" or "/" in dst or "dev" not in r:
            continue
        result[dst] = r["dev"]
    return result


def route_of(ip):
    rc, out = run(["ip", "-j", "route", "get", ip])
    if rc != 0 or not out:
        return "-"
    r = json.loads(out)
    return r[0].get("dev", "-") if r else "-"


def ping(ip, dev):
    cmd = ["ping", "-c", "1", "-W", "1", ip]
    if dev:
        cmd[1:1] = ["-I", dev]
    return run(cmd)[0] == 0


def load_config(path):
    with open(path) as f:
        data = json.load(f)
    cfg = {}
    for entry in data.get("routes", []):
        ip = str(ipaddress.IPv4Address(entry["ip"]))
        dev = entry.get("dev") or None
        cfg[ip] = dev
    return cfg


def apply_config(cfg):
    errors = []
    for ip, dev in cfg.items():
        if not dev:
            continue
        rc, out = run(["ip", "route", "replace", f"{ip}/32", "dev", dev])
        if rc != 0:
            errors.append(f"{ip} -> {dev}: {out}")
    return errors


def save_config(path, ips, routes):
    data = {"routes": [{"ip": ip, "dev": routes.get(ip)} for ip in sorted(ips, key=ipaddress.IPv4Address)]}
    with open(path, "w") as f:
        json.dump(data, f, indent=2)
        f.write("\n")
    uid, gid = os.environ.get("SUDO_UID"), os.environ.get("SUDO_GID")
    if uid and gid:
        os.chown(path, int(uid), int(gid))


def prompt(win, text):
    h, w = win.getmaxyx()
    curses.echo()
    curses.curs_set(1)
    win.move(h - 1, 0)
    win.clrtoeol()
    win.addstr(h - 1, 0, text[: w - 1])
    win.refresh()
    value = win.getstr(h - 1, min(len(text), w - 1), max(w - len(text) - 1, 1)).decode(errors="ignore").strip()
    curses.noecho()
    curses.curs_set(0)
    return value


def pick_interface(win, ip, current):
    ifs = interfaces()
    if not ifs:
        return None
    sel = next((i for i, f in enumerate(ifs) if f[0] == current), 0)

    while True:
        win.erase()
        h, w = win.getmaxyx()
        win.addstr(0, 0, f"Interface fuer {ip}".ljust(w - 1), curses.A_REVERSE)
        for i, (name, state, addrs) in enumerate(ifs):
            attr = curses.A_REVERSE if i == sel else 0
            mark = "*" if name == current else " "
            win.addstr(2 + i, 0, f" {mark} {name:<16} {state:<8} {', '.join(addrs) or '-'}"[: w - 1], attr)
        win.addstr(h - 1, 0, "Enter: zuordnen  Esc/q: abbrechen"[: w - 1], curses.A_DIM)
        win.refresh()

        key = win.getch()
        if key in (27, ord("q")):
            return None
        if key == curses.KEY_UP:
            sel = max(sel - 1, 0)
        elif key == curses.KEY_DOWN:
            sel = min(sel + 1, len(ifs) - 1)
        elif key in (10, 13, curses.KEY_ENTER):
            return ifs[sel][0]


def draw(win, ips, routes, pings, sel, status, cfg_path):
    win.erase()
    h, w = win.getmaxyx()
    win.addstr(0, 0, f"MABY Host-Routen  [{cfg_path}]"[: w - 1].ljust(w - 1), curses.A_REVERSE)
    win.addstr(2, 0, f"  {'IP':<16} {'Interface':<16} {'geht ueber':<16} Ping", curses.A_BOLD)

    if not ips:
        win.addstr(3, 0, "  keine IPs, mit a anlegen")
    for i, ip in enumerate(ips):
        attr = curses.A_REVERSE if i == sel else 0
        dev = routes.get(ip, "-")
        line = f"  {ip:<16} {dev:<16} {route_of(ip):<16} {pings.get(ip, '')}"
        win.addstr(3 + i, 0, line[: w - 1], attr)

    win.addstr(h - 2, 0,
               "a: IP anlegen  Enter: Interface waehlen  d: loeschen  p: ping  s: speichern  r: neu laden  q: Ende"[: w - 1],
               curses.A_DIM)
    win.addstr(h - 1, 0, status[: w - 1])
    win.refresh()


def main(win, cfg_path, cfg):
    curses.curs_set(0)
    errors = apply_config(cfg)
    ips = sorted(set(cfg) | set(host_routes()), key=ipaddress.IPv4Address)
    pings = {}
    sel = 0
    status = f"Fehler: {errors[0]}" if errors else f"Config geladen: {len(cfg)} Eintraege"

    while True:
        routes = host_routes()
        for ip in routes:
            if ip not in ips:
                ips.append(ip)
        sel = min(sel, max(len(ips) - 1, 0))
        draw(win, ips, routes, pings, sel, status, cfg_path)

        key = win.getch()
        ip = ips[sel] if ips else None

        if key in (ord("q"), 27):
            return
        if key == curses.KEY_UP:
            sel = max(sel - 1, 0)
        elif key == curses.KEY_DOWN:
            sel = min(sel + 1, max(len(ips) - 1, 0))
        elif key == ord("r"):
            status = "neu geladen"
        elif key == ord("s"):
            name = prompt(win, f"speichern unter [{cfg_path}]: ")
            path = os.path.abspath(name) if name else cfg_path
            try:
                save_config(path, ips, routes)
            except OSError as e:
                status = f"Fehler beim Speichern: {e}"
                continue
            cfg_path = path
            status = f"gespeichert: {path}"
        elif key == ord("a"):
            text = prompt(win, "neue IP: ")
            try:
                new = str(ipaddress.IPv4Address(text))
            except ValueError:
                status = f"ungueltige IP: {text}"
                continue
            if new not in ips:
                ips.append(new)
            sel = ips.index(new)
            status = f"{new} angelegt, mit Enter Interface waehlen"
        elif key in (10, 13, curses.KEY_ENTER) and ip:
            dev = pick_interface(win, ip, routes.get(ip))
            if dev is None:
                status = "abgebrochen"
                continue
            rc, out = run(["ip", "route", "replace", f"{ip}/32", "dev", dev])
            pings.pop(ip, None)
            status = f"{ip} -> {dev}: ok" if rc == 0 else f"Fehler: {out}"
        elif key == ord("d") and ip:
            if ip in routes:
                rc, out = run(["ip", "route", "del", f"{ip}/32", "dev", routes[ip]])
                if rc != 0:
                    status = f"Fehler: {out}"
                    continue
            ips.remove(ip)
            pings.pop(ip, None)
            status = f"{ip} geloescht"
        elif key == ord("p") and ip:
            dev = routes.get(ip)
            ok = ping(ip, dev)
            pings[ip] = "ok" if ok else "keine Antwort"
            status = f"ping {ip} ueber {dev or route_of(ip)}: {pings[ip]}"


def parse_args():
    parser = argparse.ArgumentParser(description="MABY Host-Routen TUI")
    parser.add_argument("-c", "--config", default=DEFAULT_CONFIG,
                        help=f"JSON-Config mit IP -> Interface Zuordnung (default: {DEFAULT_CONFIG})")
    return parser.parse_args()


if __name__ == "__main__":
    args = parse_args()
    cfg_path = os.path.abspath(args.config)
    if not os.path.isfile(cfg_path):
        sys.exit(f"Config nicht gefunden: {cfg_path}")
    try:
        cfg = load_config(cfg_path)
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as e:
        sys.exit(f"Config ungueltig ({cfg_path}): {e}")
    if os.geteuid() != 0:
        os.execvp("sudo", ["sudo", sys.executable, os.path.abspath(__file__), "-c", cfg_path])
    curses.wrapper(main, cfg_path, cfg)
