import argparse
import re
import struct
import sys

SECTOR_SIZE = 0x1000
VECTOR_SIZE = 128
REGIONS = {"A": 0, "B": 1}


def attack_vector(sdk):
    src = f"{sdk}/source/drivers/ospi/v0/lld/ospi_phy_am26x_lld.c"
    with open(src) as f:
        text = f.read()
    m = re.search(r"gOspiFlashAttackVector\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
    if m is None:
        sys.exit(f"attack vector not found in {src}")
    body = re.sub(r"//[^\n]*", "", m.group(1))
    vec = bytes(int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]+)", body))
    if len(vec) != VECTOR_SIZE:
        sys.exit(f"attack vector in {src} has {len(vec)} bytes, expected {VECTOR_SIZE}")
    return vec


def main():
    p = argparse.ArgumentParser(description="Generate the sbl_ospi_swap bootinfo sector")
    p.add_argument("--sdk", required=True)
    p.add_argument("--region", required=True, choices=REGIONS)
    p.add_argument("--output", required=True)
    a = p.parse_args()

    data = attack_vector(a.sdk) + struct.pack("<I", REGIONS[a.region])
    data += b"\xff" * (SECTOR_SIZE - len(data))
    with open(a.output, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    main()
