# REALTIME

The realtime part of MABY: a Simulink model plus a CAN process, built from one code base for
several targets (currently **Linux** for simulation and the **TI AM263P4** LaunchPad).

---

## Table of contents

- [Architecture](#architecture)
- [Prerequisites](#prerequisites)
- [Quick start](#quick-start)
- [Simulink workflow](#simulink-workflow)
- [Building](#building)
- [Running on Linux](#running-on-linux)
- [Running on the AM263P4](#running-on-the-am263p4)
- [Configuration](#configuration)

---

## Architecture

```
            ┌──────────────────────────────────────────────┐
  APP       │  start-up code per target (main.c)           │
            ├──────────────────────────────────────────────┤
  CORE      │  model  ·  can  ·  eth                       │
            ├──────────────────────┬───────────────────────┤
  COMMON    │  platform-independent helpers (can, xcp,     │
            │  shm, ring, perf_mon, simulink generators)   │
            ├──────────────────────┼───────────────────────┤
  PLAT      │  OS layer            │  BSP  hardware layer  │
            │  threads, sems, mem  │  io, can, ipc, shm    │
            └──────────────────────┴───────────────────────┘
```

| Folder     | Content |
|------------|---------|
| `APP/`     | Start-up per target (`APP/<target>/{model,can}/main.c`) and the target system config `APP/_build/include/tgtsys_<target>.h`. |
| `CORE/`    | The main applications: `model` (Simulink model), `can` (CAN gateway / codec), `eth`. Free of platform dependencies. |
| `COMMON/`  | Platform-independent functionality used by `CORE`, including the Simulink block generators in `COMMON/simulink/`. |
| `PLAT/`    | OS abstraction (threads, semaphores, memory). Lets e.g. an STM32 and a TI chip share FreeRTOS while using different BSPs. |
| `BSP/`     | Hardware abstraction per target: low-level CAN, IO, ADC, PWM, IPC, shared memory. The board's IO is described in `BSP/<target>/<board>/simulink/*.json`, which drives the Simulink blocks. |
| `TOOLS/`   | Helper scripts and the Python libraries `PY_SFUNC` (S-function generator) and `PY_CANFUNC` (CAN codec generator). |
| `_BUILD/`  | All generated and compiled output. Never edit by hand. |

---

## Prerequisites

| For        | Needed |
|------------|--------|
| all        | CMake, Python 3, MATLAB/Simulink with Embedded Coder |
| Linux      | GCC, `vcan` kernel module |
| AM263P4    | TI MCU+ SDK `am263px`, TI ARM-CLANG (`ti-cgt-armllvm`), SysConfig, CCS (for JTAG) |

The TI tool paths are set when configuring; see `cmake --build _BUILD/am263p4 --target maby-help`.

---

## Quick start

```shell
# 1. MATLAB
cd COMMON/simulink
build_libs              % generate the Simulink block libraries (once / after a JSON change)
cd ../../CORE/model
init_model('model')     % apply the global model config (once)
model_build             % generate the model C code into _BUILD/model_ert_rtw

# 2. Shell
cmake -S . -B _BUILD/linux -DTGTSYS=linux
cmake --build _BUILD/linux
```

---

## Simulink workflow

The model lives in `CORE/model/model.slx`.

| Script | Where | What it does |
|--------|-------|--------------|
| `build_libs.m`  | `COMMON/simulink/` | Runs `gen.py` and builds the block libraries (input, output, adc, pwm, can) into `_BUILD/gen/simulink/<lib>/`. Run once and whenever a board JSON or a generator changes. Then refresh the Library Browser. |
| `init_model.m`  | `CORE/model/`      | Sets and saves the global model config (fixed step 2 ms, ERT, portable word sizes, …). |
| `model_build.m` | `CORE/model/`      | Generates the C code and the A2L file into `_BUILD/model_ert_rtw/`. Parameters are built tunable and block outputs measurable for XCP; the `.slx` stays unchanged. |

The blocks are generated from `COMMON/simulink/<lib>/gen_<lib>.py` using the pin lists of the board,
e.g. `BSP/am263p4/lp/simulink/pwm.json`. `build_libs` uses the target `am263p4/lp` by default:

```matlab
build_libs('am263p4/lp')
```

---

## Building

### Configure (once per target)

```shell
cmake -S . -B _BUILD/linux   -DTGTSYS=linux
cmake -S . -B _BUILD/am263p4 -DTGTSYS=am263p4
```

### Compile

```shell
cmake --build _BUILD/linux
cmake --build _BUILD/am263p4
```

The `model` program is only built when generated model code exists (`model_build` was run).

### AM263P4 targets

| Target | Description |
|--------|-------------|
| `all`                | Build all programs (default). |
| `sysconfig`          | Regenerate the SysConfig code of all cores. **Required after every `.syscfg` change** — a normal build does not do this. |
| `sysconfig_<core>`   | Regenerate one core (`r5fss0_0`, `r5fss1_0`). |
| `am263p4-jtag`       | Build and load via JTAG (XDS110) into the cores and run (DEVBOOT mode). |
| `am263p4-image`      | Build and pack everything into `maby.mcelf`. |
| `am263p4-flash`      | Flash bootloader + image via UART (UART boot mode). |
| `am263p4-load`       | Load the image via UART into RAM and run it (UART boot mode). |
| `am263p4-jtag-flash-init` | Flash bootloader + bootinfo (region A) + image A via JTAG (DEVBOOT mode). |
| `am263p4-jtag-flash-a` / `-b` | Flash the image to region A / B via JTAG (DEVBOOT mode). |
| `am263p4-jtag-region-a` / `-b` | Select the boot region for the next OSPI boot via JTAG (DEVBOOT mode). |
| `am263p4-jtag-update` | Flash the image to the inactive region, select it and reset (OSPI mode, image running). |
| `maby-help`          | Show all targets and the current options. |

Core assignment: `model` → `r5fss0_0`, `can` → `r5fss1_0`.

---

## Running on Linux

Create the virtual CAN interfaces (as root):

```shell
sudo TOOLS/vcan.sh up
```

Then start both programs from `REALTIME/`, each in its own terminal
(`./tmux_realtime` opens a ready-made tmux session):

```shell
./_BUILD/linux/can
```

```shell
./_BUILD/linux/model
```

Digital and analog IO is emulated through files below `dev/` (e.g. `dev/pwm/`).

---

## Running on the AM263P4

1. Set the boot switches to **DEVBOOT** and connect the XDS110 USB port.
2. Build and load:

   ```shell
   cmake --build _BUILD/am263p4 --target am263p4-jtag
   ```

If the XDS110 does not connect (error `-260`), reconnect USB, close any open CCS debug session and try again.

### A/B boot

The OSPI flash (32 MB on the LP) is split into two halves. The bootloader `sbl_ospi_swap` (prebuilt in the
SDK) reads `bootRegion` from the bootinfo sector and maps the chosen half to `0x60000000`, so both halves
hold the same `maby.mcelf`. If the chosen half holds no valid image, it boots the other one.

| Address      | Content |
|--------------|---------|
| `0x60000000` | `sbl_ospi_swap.release.tiimage` |
| `0x60080000` | bootinfo: 128 byte PHY tuning pattern, then `bootRegion` (uint32, `1` = B, else A) |
| `0x60081000` | `maby.mcelf`, region A |
| `0x61081000` | `maby.mcelf`, region B |

All targets write via JTAG with the CCS flasher (boot switches on **DEVBOOT**). To boot from flash, set
the boot switches to **OSPI** and power cycle. The model prints `MABY image <tag>, boot region <A|B>` on the UART.

```shell
cmake --build _BUILD/am263p4 --target am263p4-jtag-flash-init   # once: SBL + bootinfo (A) + image A

cmake -S . -B _BUILD/am263p4 -DTGTSYS=am263p4 -DMABY_IMAGE_TAG=B
cmake --build _BUILD/am263p4 --target am263p4-jtag-flash-b
cmake --build _BUILD/am263p4 --target am263p4-jtag-region-b     # next OSPI boot starts B
cmake --build _BUILD/am263p4 --target am263p4-jtag-region-a     # back to A
```

`am263p4-jtag-update` does the whole update in one step, with the boot switches on **OSPI** and the image
running: it detects the active region (FSS remap register, else the bootinfo sector), writes `maby.mcelf`
to the other region, selects it in the bootinfo sector and triggers a warm reset.

```shell
cmake --build _BUILD/am263p4 --target am263p4-jtag-update
```

---

## Configuration

| What | Where |
|------|-------|
| CAN channels (enable, baud rate, CAN/CAN FD, encode/decode/pass) | `APP/_build/include/tgtsys_<target>.h` |
| Logical CAN channel → MCAN instance | `BSP/am263p4/<board>/can_map/maby_can_map.c` |
| CAN database for the codec | `BSP/<target>/<board>/simulink/can.json` |
| Board pins for the Simulink blocks | `BSP/<target>/<board>/simulink/*.json` |
| Pin mux / peripherals (AM263P4) | `BSP/am263p4/<board>/<core>/<core>.syscfg` |
| Model cycle time | `MABY_STEP_NS` in `CORE/model/_build/include/model.h` and `FixedStep` in `init_model.m` |
