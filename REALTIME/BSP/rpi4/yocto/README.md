# Raspberry Pi 4 images

Yocto images for the Raspberry Pi 4 and the CM4 on the MABY controller board, built with
[kas](https://kas.readthedocs.io) and started from CMake.

| Target name | Board | Real-time approach | Image | Static IP |
|---|---|---|---|---|
| `rpi4_linux` | Pi 4 | none (standard kernel 6.12, reference) | `maby-image-std` | `192.168.10.71` |
| `rpi4_preempt_rt` | Pi 4 | PREEMPT_RT (kernel 6.12) | `maby-image-rt` | `192.168.10.68` |
| `rpi4_xenomai` | Pi 4 | Xenomai 3.3.3 (Dovetail/Cobalt, kernel 6.12) | `maby-image-xeno` | `192.168.10.69` |
| `rpi4_cm_linux` | CM4 | none | `maby-image-std` | `192.168.10.72` |
| `rpi4_cm_preempt_rt` | CM4 | PREEMPT_RT | `maby-image-rt` | `192.168.10.73` |

All images: netmask `255.255.255.0`, gateway `192.168.10.1`, login `root` /
`maby2026` on the serial console and over SSH. This is a development login;
change it in `meta-maby/recipes-core/images/maby-image.inc` before an image leaves an
isolated network.

The CM4 images have not been tested on the board yet.

## Quick start

Run from `REALTIME/`:

```bash
cmake -S BSP/rpi4/yocto -B _BUILD/yocto
cmake --build _BUILD/yocto --target build_rpi4_preempt_rt_image
SD=sdd cmake --build _BUILD/yocto --target flash_rpi4_preempt_rt_image
```

| Target | Function |
|---|---|
| `build_<name>_image` | build the image |
| `flash_<name>_image` | write the image to the SD card given in `SD` |
| `build_<name>_sdk` | build the SDK (cross toolchain and sysroot) |

Structure, host packages, core isolation, latency measurement and notes on Xenomai:
[rpi4.md](/DOC/sphinx/source/maby/software/bsp/rpi4.md)
