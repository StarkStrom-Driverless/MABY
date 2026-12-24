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

## Files

```
kas/base.yml            machine, layers (pinned to fixed commits), settings of all images
kas/dev.yml, cm.yml     board: static IPs, config.txt, overlays
kas/linux.yml, preempt_rt.yml, xenomai.yml
                        operating system: kernel, bootloader, image recipe
meta-maby/              image recipes, kernel config fragments, network config
meta-maby-bench/        benchmark tools
meta-xenomai/           Dovetail kernel, Xenomai userspace, U-Boot fixes, Xenomai image
build.sh                runs kas in the build folder: build.sh <work dir> <board> <os> [kas command]
flash.sh                writes an image to an SD card
```

An image is always `base` + board + operating system. Everything kas fetches or builds is in
`_BUILD/yocto` and not in git: the layers, `downloads/` and `sstate-cache/` are shared by all
images, the build folder of an image is `<board>_<os>/`.

## Building from a fresh clone

### 1. Host packages (once)

Ubuntu/Debian package list from the
[Yocto reference manual](https://docs.yoctoproject.org/ref-manual/system-requirements.html):

```bash
sudo apt-get update
sudo apt-get install -y gawk wget git diffstat unzip texinfo build-essential chrpath socat \
    cpio python3 python3-pip python3-venv python3-pexpect xz-utils debianutils iputils-ping \
    python3-git python3-jinja2 python3-subunit zstd liblz4-tool file locales libacl1-dev
sudo locale-gen en_US.UTF-8
```

On Ubuntu 24.04 and newer, bitbake additionally needs unprivileged user
namespaces, which AppArmor blocks by default:

```bash
echo "kernel.apparmor_restrict_unprivileged_userns=0" | sudo tee /etc/sysctl.d/60-bitbake-userns.conf
sudo sysctl --system
```

### 2. Build

See [Quick start](#quick-start). The first image downloads the layers and all sources and
compiles everything, which takes several hours and roughly 50 GB of disk. The other images
reuse the downloads and the build cache. Only one image is built at a time, a second build
waits for the first one.

`rpi4_linux` is the non-real-time reference: same kernel version, timer
settings, core isolation and tools as the PREEMPT_RT image, but with the
Raspberry Pi default preemption model (`CONFIG_PREEMPT`).

Other kas and bitbake commands go through `build.sh`:

```bash
BSP/rpi4/yocto/build.sh _BUILD/yocto dev preempt_rt shell -c "bitbake -e maby-image-rt"
```

### 3. Flash

`SD` is the name of the card from `lsblk`. Without `SD` the target lists the possible cards.
Internal disks and disks with system partitions are refused, and the target asks before it
overwrites the card. Writing needs `sudo`.

### 4. SDK (cross toolchain)

`build_<name>_sdk` writes an installer script to `_BUILD/yocto/<board>_<os>/tmp/deploy/sdk/`.
Run it and source the installed `environment-setup-*` file to get the `aarch64-poky-linux`
compiler and sysroot.

## Serial console

115200 8N1 on the 40-pin header: pin 8 (TX), pin 10 (RX), pin 6 (GND), 3.3 V
levels. The Xenomai image prints the U-Boot and kernel log there as well.

## Core isolation

`MABY_RT_ISOLCPUS` (default `2,3`, set in `kas/base.yml`) is added to the
kernel command line as `isolcpus=`, `nohz_full=` and `rcu_nocbs=`. Cores 0-1
run Linux, interrupts and SSH; cores 2-3 are kept free for the real-time
application:

```bash
chrt -f 80 taskset -c 2 ./my_rt_app
```

`taskset` only restricts where the program may run. Give it a real-time
priority as well (`chrt`, or `sched_setscheduler()` in code), and set the
affinity per thread with `pthread_setaffinity_np()` if threads must sit on
specific cores.

## Measuring latency

All images contain `stress-ng`, `taskset` and `chrt`. Generate load in one
terminal and measure in another:

```bash
stress-ng --cpu 4 --io 2 --vm 2 --vm-bytes 128M --timeout 120s

# PREEMPT_RT and standard images
taskset -c 2 cyclictest -m -p 90 -i 1000 -D 120

# Xenomai image
latency -t0 -T 120 -c 2
```

`latency` subtracts a calibrated offset, `cyclictest` does not, so the two
numbers are not directly comparable.

## Notes on the Xenomai project

The Xenomai image deviates from a stock meta-raspberrypi build in ways that
are easy to break:

- **Kernel**: `meta-xenomai/recipes-kernel/linux` builds the Dovetail kernel
  from the Xenomai project and injects the Cobalt core with Xenomai's
  `prepare-kernel.sh`. Kernel and userspace must come from the same Xenomai
  release (`XENO_V` in the kernel recipe, `PV` of the `xenomai` recipe).
- **Kernel config**: `KCONFIG_MODE = "--alldefconfig"` is required. Without
  it kernel-yocto starts from an empty config and silently drops every
  default-on option (ELF support, the SoC clock driver, the SD block layer).
  `rpi4-board.cfg` builds the Pi 4 SD, ethernet and clock drivers into the
  kernel.
- **Devicetree**: the kernel uses the mainline `bcm2711-rpi-4-b.dtb`, not the
  Raspberry Pi downstream one. The serial console is therefore `ttyS1`, and
  the root partition is selected by `PARTUUID` instead of `/dev/mmcblk0p2`.
- **U-Boot**: this image boots through U-Boot. On the Pi 4 the SD card slot
  is MMC device 1, while meta-raspberrypi's boot script and U-Boot's
  environment default to device 0. `meta-xenomai/recipes-bsp/` corrects both.
  U-Boot still prints "Card did not respond to voltage select" while it
  probes the empty device 0, and its attempt to save the environment fails;
  neither stops the boot.
- **HDMI** shows no kernel console (the graphics driver is built as a module
  and no simple framebuffer is configured). Use the serial console or SSH.

The Raspberry Pi 5 is not covered: the Xenomai project has no Dovetail
kernel for its SoC (BCM2712).
