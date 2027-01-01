# Buildsystem: CMake

Run in the project folder. Its `CMakeLists.txt` takes the stack path from `cfg.maby` in `maby.m`; another stack is
selected with `-DMABY_STACK=<MABY>/REALTIME`.

## Configure (once per target)

```shell
cmake -S . -B _BUILD/linux/lp -DTGTSYS=linux
cmake -S . -B _BUILD/linux/maby_lp -DTGTSYS=linux
cmake -S . -B _BUILD/linux/linux -DTGTSYS=linux
cmake -S . -B _BUILD/am263p4/lp -DTGTSYS=am263p4
cmake -S . -B _BUILD/am263p4/maby_lp -DTGTSYS=am263p4
```

Every board has its own build folder, `_BUILD/am263p4/<board>` for the target and `_BUILD/linux/<board>` for Linux. The
folder name selects the board, so the programs of all boards exist side by side (see the figure in
section "Buildsystem: MATLAB"). The target and the Linux build of a board use the same generated code; on Linux
the pins are emulated. The board `linux` only exists for Linux. For a build folder
outside `_BUILD` set `-DMABY_BSP_BOARD=<board>` and `-DMABY_PROJECT_BUILD=<project>/_BUILD`.
Configuring stops if the model was not generated for the board.

## Compile

```shell
cmake --build _BUILD/linux/lp
cmake --build _BUILD/linux/maby_lp
cmake --build _BUILD/linux/linux
cmake --build _BUILD/am263p4/lp
cmake --build _BUILD/am263p4/maby_lp
```

On Linux, everything is linked into one program, `maby`. On the AM263P4, `model`, `can` and `eth` are separate
programs, one per core. `maby` and `model` are only built when generated model code exists (`maby --build` was run).

## AM263P4 targets

| Target | Description |
|--------|-------------|
| `all`                | Build all programs (default). |
| `sysconfig`          | Force a SysConfig run for all cores. Not needed after a change, a normal build runs SysConfig when a `.syscfg` changed. |
| `sysconfig_<core>`   | Same as `sysconfig` (`r5fss0_0`, `r5fss1_0`, `r5fss1_1`), the cores are always solved together. |
| `am263p4-jtag`       | Build and load via JTAG (XDS110) into the cores and run (DEVBOOT mode). |
| `am263p4-image`      | Build and pack everything into `maby.mcelf`, plus `_BUILD/<board>.zip` with mcelf, out and A2L. |
| `am263p4-flash`      | Flash bootloader + image via UART (UART boot mode). |
| `am263p4-load`       | Load the image via UART into RAM and run it (UART boot mode). |
| `am263p4-jtag-flash-init` | Flash bootloader + bootinfo (region A) + image A via JTAG (DEVBOOT mode). |
| `am263p4-jtag-update` | Flash the image to the inactive region, select it and reset (OSPI mode, image running). |
| `maby-help`          | Show all targets and the current options. |

Core assignment: `model` → `r5fss0_0`, `can` → `r5fss1_0`, `eth` → `r5fss1_1`.

## Pins from the Simulink model (AM263P4)

A pin selected in an input, output, ADC or PWM block is set up at runtime by the BSP, SysConfig is not involved:

```{figure} /img/Build-Pins.drawio.svg
:width: 100%

SysConfig sets up the board, the BSP sets up the pins used by the model
```

| Function | Sets up |
|----------|---------|
| `maby_output_create` | level low, direction, pin mux |
| `maby_input_create`  | direction, pull, pin mux |
| `maby_pwm_create`    | time base clock, frequency, duty 0 %, pin mux |
| `maby_adc_create`    | internal reference, converter, trigger (EPWM15) |

The `.syscfg` files only depend on the board: clocks, MPU, flash, UART, timer, IPC, CAN, I2C, Ethernet and fixed board
pins. A normal build runs SysConfig when a `.syscfg` changed, for all cores in one call, so a pin used by two cores in
SysConfig is an error.

The pins come from the board lists `BSP/am263p4/<board>/simulink/*.json`:

```json
{ "name": "DO1_FAULT_N", "bank": 0, "pin_num": 45, "pull": 1 }
```

| Field | Lists | Meaning |
|-------|-------|---------|
| `bank`, `pin_num`  | `inputs.json`, `outputs.json` | GPIO number and GPIO bank of the core `model` runs on (`r5fss0_0` = 0, `r5fss0_1` = 1, `r5fss1_0` = 2, `r5fss1_1` = 3). |
| `pull`             | `inputs.json` | `0` none, `1` up, `2` down. |
| `base`, `channel`  | `pwm.json` | EPWM 0 to 14 on its own pins, channel 0 = A, 1 = B. EPWM15 triggers the ADC. |
| `core`, `channel`  | `adc.json` | ADC 0 to 4, input 0 to 5. |

The same pin may be offered in several lists, e.g. as output and as PWM; the model build stops if the model uses it twice.
Do not offer pins in the lists that a `.syscfg` uses, this is not checked.
After a change of a list run `maby --update`.

```{todo}
CMake structure (_build folder per module, sources.cmake), TGTSYS files, code generator PY_CANFUNC.
```
