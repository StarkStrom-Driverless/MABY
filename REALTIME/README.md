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

The TI tool paths are set when configuring; see `cmake --build _BUILD/am263p4/lp --target maby-help`.

---

## Quick start

```shell
# 1. MATLAB
cd COMMON/simulink
build_libs('am263p4/lp') % generate the Simulink block libraries of the board (once / after a JSON change)
cd ../../CORE/model
init_model('model')     % apply the global model config (once)
model_build('model', 'am263p4/lp') % generate the model C code into _BUILD/gen/am263p4/lp

# 2. Shell
cmake -S . -B _BUILD/linux/lp -DTGTSYS=linux
cmake --build _BUILD/linux/lp
```

---

## Simulink workflow

The model lives in `CORE/model/model.slx`.

| Script | Where | What it does |
|--------|-------|--------------|
| `build_libs.m`  | `COMMON/simulink/` | Runs `gen.py`, builds the block libraries (input, output, adc, pwm, can, eth) of one board into `_BUILD/gen/<board>/simulink/<lib>/` and puts them on the MATLAB path. Run once per board and whenever a board JSON or a generator changes. Then refresh the Library Browser. |
| `maby_board.m`  | `COMMON/simulink/` | Puts the libraries of a board that are already built on the path of this MATLAB session, or shows whose are on it. |
| `init_model.m`  | `CORE/model/`      | Sets and saves the global model config (fixed step 2 ms, ERT, portable word sizes, …). |
| `model_build.m` | `CORE/model/`      | Generates the C code and the A2L file for a board into `_BUILD/gen/<board>/model_ert_rtw/` and the pins used by the MABY blocks into `_BUILD/gen/<board>/pins/model.json`. Parameters are built tunable and block outputs measurable for XCP; the `.slx` stays unchanged. |

The blocks are generated from `COMMON/simulink/<lib>/gen_<lib>.py` using the pin lists of the board,
e.g. `BSP/am263p4/lp/simulink/pwm.json`. `<board>` is the board folder below `BSP/`:

```matlab
build_libs('am263p4/lp')              % build the libraries of a board
model_build('model', 'am263p4/lp')    % generate the model code for a board
maby_board('am263p4/lp')              % only put the libraries on the path, to view or edit the model
maby_board                            % show whose libraries are on the path
```

The board always has to be given, no active board is stored. Everything generated for a board is kept in
`_BUILD/gen/<board>/`, so the boards do not overwrite each other. The libraries have the same names for all boards, so
only those of one board are on the path. After a MATLAB restart none are: run `maby_board` or `model_build` with the
board before opening the model, otherwise its MABY blocks are not linked and a warning is shown. The Simulink build and
flash buttons offer every board as `linux/<board>` and `am263p4/<board>`.

If the model uses a pin or message the board does not have, `model_build` stops and lists the blocks. A block keeps
its pin when the board is switched.

A new board only needs its folder `BSP/<platform>/<board>/` with `simulink/*.json`.

---

## Building

### Configure (once per target)

```shell
cmake -S . -B _BUILD/linux/lp -DTGTSYS=linux
cmake -S . -B _BUILD/linux/maby_lp -DTGTSYS=linux
cmake -S . -B _BUILD/am263p4/lp -DTGTSYS=am263p4
cmake -S . -B _BUILD/am263p4/maby_lp -DTGTSYS=am263p4
```

Every board has its own build folder, `_BUILD/am263p4/<board>` for the target and `_BUILD/linux/<board>` for Linux. The
folder name selects the board, so the programs of all boards exist side by side. Both use the code generated in
`_BUILD/gen/am263p4/<board>/`; on Linux the pins are emulated. In a folder outside `_BUILD` the board is set with
`-DMABY_BSP_BOARD=<board>`.
Configuring stops if the model was not generated for the board.

### Compile

```shell
cmake --build _BUILD/linux/lp
cmake --build _BUILD/linux/maby_lp
cmake --build _BUILD/am263p4/lp
cmake --build _BUILD/am263p4/maby_lp
```

The `model` program is only built when generated model code exists (`model_build` was run).

### AM263P4 targets

| Target | Description |
|--------|-------------|
| `all`                | Build all programs (default). |
| `sysconfig`          | Force a SysConfig run for all cores. Not needed after a change, a normal build runs SysConfig when a `.syscfg`, a board JSON or the model pins changed. |
| `sysconfig_<core>`   | Same as `sysconfig` (`r5fss0_0`, `r5fss1_0`, `r5fss1_1`), the cores are always solved together. |
| `am263p4-jtag`       | Build and load via JTAG (XDS110) into the cores and run (DEVBOOT mode). |
| `am263p4-image`      | Build and pack everything into `maby.mcelf`. |
| `am263p4-flash`      | Flash bootloader + image via UART (UART boot mode). |
| `am263p4-load`       | Load the image via UART into RAM and run it (UART boot mode). |
| `am263p4-jtag-flash-init` | Flash bootloader + bootinfo (region A) + image A via JTAG (DEVBOOT mode). |
| `am263p4-jtag-update` | Flash the image to the inactive region, select it and reset (OSPI mode, image running). |
| `maby-help`          | Show all targets and the current options. |

Core assignment: `model` → `r5fss0_0`, `can` → `r5fss1_0`.

### Pins from the Simulink model (AM263P4)

A pin selected in an input, output, ADC or PWM block does not have to be entered in SysConfig by hand:

1. `model_build` writes the pins of all active MABY blocks (subsystems and referenced models included, commented
   blocks excluded) to `_BUILD/gen/<board>/pins/<model>.json`.
2. `cmake --build` runs `BSP/_build/gen_syscfg.py`. It copies `BSP/am263p4/<board>/<core>/<core>.syscfg` to
   `_BUILD/am263p4/<board>/syscfg/<core>/` and appends the model pins to the file of the core `model` runs on.
3. SysConfig runs on these copies, for all cores in one call, so a pin used by two cores is an error.
   It only runs when something changed.

The `.syscfg` files in `BSP/` stay hand-written: edit them in the SysConfig GUI, but do **not** add pins there that
the model uses, this is reported as `Resource conflict`. Never edit the copies in `_BUILD/`.

Pin settings are part of the board lists `BSP/am263p4/<board>/simulink/*.json`, in the optional field `sysconfig`:

```json
{ "name": "EPWM1_A", "bank": 0, "pin_num": 45, "sysconfig": { "pull": "up" } }
```

| Field  | Lists | Meaning |
|--------|-------|---------|
| `pull` | `inputs.json`, `outputs.json` | `none` (default), `up` or `down`. |
| `pin`  | `inputs.json`, `outputs.json`, `pwm.json` | SysConfig pin name (e.g. `EPWM1_A`), only needed if the signal exists on several pins. |

The pin itself comes from `pin_num` (or `base`/`channel`), so `name` is free, e.g. `DO1`. The same pin may be offered in
several lists, e.g. as output and as PWM; using it twice in the model is an error. An empty list (`[]`) is allowed, the
block library is then left out.

A board takes part once it has `simulink/sysconfig.json` with `{ "model_pins": true }`. Without this file nothing is
added: only the pins in its `.syscfg` count, and the build warns about model pins that are missing there. To convert a
board, remove the pins offered in the lists from the `.syscfg` of the model core, move pull-ups into the lists and add
the file. A pin the model does not use is then not configured. Pins that always need a defined state stay in the
`.syscfg` and must not be used by the model.

`bank` is the GPIO bank of the core `model` runs on (`r5fss0_0` = 0, `r5fss0_1` = 1, `r5fss1_0` = 2, `r5fss1_1` = 3).
`bank` and `pin_num` are compared with the SysConfig result. The complete SysConfig output is in
`_BUILD/am263p4/<board>/syscfg/sysconfig.log`.

---

## Running on Linux

Create the virtual CAN interfaces (as root):

```shell
sudo TOOLS/vcan.sh up
```

Then start both programs from `REALTIME/`, each in its own terminal
(`./tmux_realtime <board>`, e.g. `./tmux_realtime lp`, opens a ready-made tmux session for that board):

```shell
./_BUILD/linux/lp/can
```

```shell
./_BUILD/linux/lp/model
```

Digital and analog IO is emulated through files below `dev/` (e.g. `dev/pwm/`).

---

## Running on the AM263P4

1. Set the boot switches to **DEVBOOT** and connect the XDS110 USB port.
2. Build and load:

   ```shell
   cmake --build _BUILD/am263p4/lp --target am263p4-jtag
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

Both targets write via JTAG with the CCS flasher. The model prints `MABY image <tag>, boot region <A|B>` on the UART.

`am263p4-jtag-flash-init` sets up the flash once (boot switches on **DEVBOOT**): bootloader, bootinfo (region A)
and image A. Then set the boot switches to **OSPI** and power cycle.

```shell
cmake --build _BUILD/am263p4/lp --target am263p4-jtag-flash-init
```

`am263p4-jtag-update` does every further update in one step, with the boot switches on **OSPI** and the image
running: it detects the active region (FSS remap register, else the bootinfo sector), writes `maby.mcelf`
to the other region, selects it in the bootinfo sector and triggers a warm reset.

```shell
cmake --build _BUILD/am263p4/lp --target am263p4-jtag-update
```

---

## Configuration

| What | Where |
|------|-------|
| CAN channels (enable, baud rate, CAN/CAN FD, encode/decode/pass) | `APP/_build/include/tgtsys_<target>.h` |
| Logical CAN channel → MCAN instance | `BSP/am263p4/<board>/can_map/maby_can_map.c` |
| CAN database for the codec | `BSP/<target>/<board>/simulink/can.json` |
| Board pins for the Simulink blocks | `BSP/<target>/<board>/simulink/*.json` |
| Pin mux / peripherals (AM263P4), without the model pins | `BSP/am263p4/<board>/<core>/<core>.syscfg` |
| Model cycle time | `MABY_STEP_NS` in `CORE/model/_build/include/model.h` and `FixedStep` in `init_model.m` |
