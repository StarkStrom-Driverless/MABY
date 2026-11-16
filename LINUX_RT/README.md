# LINUX_RT

Yocto projects that build real-time Linux images for the Raspberry Pi 4. Each
subfolder is a self-contained [kas](https://kas.readthedocs.io) project with
its own layers and build directory.

| Folder | Real-time approach | Image | Static IP |
|---|---|---|---|
| `LINUX_RT_PI4` | PREEMPT_RT (kernel 6.12) | `maby-image-rt` | `192.168.10.68` |
| `LINUX_XENO_PI4` | Xenomai 3.3.3 (Dovetail/Cobalt, kernel 6.12) | `maby-image-xeno` | `192.168.10.69` |
| `LINUX_STD_PI4` | none (standard kernel 6.12, reference) | `maby-image-std` | `192.168.10.71` |

All images: netmask `255.255.255.0`, gateway `192.168.10.1`, login `root` /
`maby2026` on the serial console and over SSH. This is a development login;
change it in `meta-maby/recipes-core/images/` before an image leaves an
isolated network.

## What is in git

Only the project files are tracked:

```
LINUX_RT_PI4/
  build.sh               wrapper: creates a venv with kas, keeps everything in this folder
  kas/maby-rpi4-rt.yml   machine, layers (pinned to fixed commits) and local.conf settings
  meta-maby/             our layer: kernel config fragment, image recipe, network config
```

`LINUX_STD_PI4` has the same layout.
`LINUX_XENO_PI4` additionally has
`meta-xenomai/` (Dovetail kernel recipe and Xenomai userspace) and two
U-Boot fixes under `meta-maby/recipes-bsp/`.

Everything else in these folders (`poky/`, `meta-openembedded/`,
`meta-raspberrypi/`, `build/`, `.venv/`, `build*.log`) is fetched or generated
by the build and ignored by git.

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

Run from the repository root:

```bash
LINUX_RT/LINUX_RT_PI4/build.sh build LINUX_RT/LINUX_RT_PI4/kas/maby-rpi4-rt.yml
LINUX_RT/LINUX_XENO_PI4/build.sh build LINUX_RT/LINUX_XENO_PI4/kas/maby-xeno-pi4.yml
LINUX_RT/LINUX_STD_PI4/build.sh build LINUX_RT/LINUX_STD_PI4/kas/maby-rpi4-std.yml
```

The first run of each project downloads the layers and all sources and
compiles everything, which takes several hours and roughly 50 GB of disk per
project. Later runs only rebuild what changed.

`LINUX_STD_PI4` is the non-real-time reference: same kernel version, timer
settings, core isolation and tools as the PREEMPT_RT image, but with the
Raspberry Pi default preemption model (`CONFIG_PREEMPT`). It reuses the
downloads and build cache of `LINUX_RT_PI4` if that one was built first,
which cuts the build to about half an hour and 8 GB; otherwise it builds
from scratch like the others.

### 3. Flash

The image is `build/tmp/deploy/images/<machine>/<image>-<machine>.rootfs.wic.bz2`
inside the project folder, where `<machine>` is `raspberrypi4-64`. Find the
SD card with `lsblk`, then:

```bash
bzcat LINUX_RT/LINUX_RT_PI4/build/tmp/deploy/images/raspberrypi4-64/maby-image-rt-raspberrypi4-64.rootfs.wic.bz2 \
    | sudo dd of=/dev/sdX bs=4M status=progress conv=fsync
```

`dd` overwrites the target without asking; make sure `/dev/sdX` is the card.

### 4. SDK (cross toolchain)

```bash
LINUX_RT/LINUX_RT_PI4/build.sh shell LINUX_RT/LINUX_RT_PI4/kas/maby-rpi4-rt.yml \
    -c "bitbake maby-image-rt -c populate_sdk"
```

This writes an installer script to `build/tmp/deploy/sdk/`. Run it and source
the installed `environment-setup-*` file to get the `aarch64-poky-linux`
compiler and sysroot. The same command works for the other two projects with
their kas file and image name.

## Serial console

115200 8N1 on the 40-pin header: pin 8 (TX), pin 10 (RX), pin 6 (GND), 3.3 V
levels. The Xenomai image prints the U-Boot and kernel log there as well.

## Core isolation

`MABY_RT_ISOLCPUS` (default `2,3`, set in each kas file) is added to the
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

`LINUX_XENO_PI4` deviates from a stock meta-raspberrypi build in ways that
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
  environment default to device 0. `meta-maby/recipes-bsp/` corrects both.
  U-Boot still prints "Card did not respond to voltage select" while it
  probes the empty device 0, and its attempt to save the environment fails;
  neither stops the boot.
- **HDMI** shows no kernel console (the graphics driver is built as a module
  and no simple framebuffer is configured). Use the serial console or SSH.

The Raspberry Pi 5 is not covered: the Xenomai project has no Dovetail
kernel for its SoC (BCM2712).
