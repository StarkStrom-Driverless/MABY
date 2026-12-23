# Buildsystem: CMake

## Configure (once per target)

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

## Compile

```shell
cmake --build _BUILD/linux/lp
cmake --build _BUILD/linux/maby_lp
cmake --build _BUILD/am263p4/lp
cmake --build _BUILD/am263p4/maby_lp
```

On Linux, everything is linked into one program, `maby`. On the AM263P4, `model`, `can` and `eth` are separate
programs, one per core. `maby` and `model` are only built when generated model code exists (`model_build` was run).

## AM263P4 targets

| Target | Description |
|--------|-------------|
| `all`                | Build all programs (default). |
| `sysconfig`          | Force a SysConfig run for all cores. Not needed after a change, a normal build runs SysConfig when a `.syscfg`, a board JSON or the model pins changed. |
| `sysconfig_<core>`   | Same as `sysconfig` (`r5fss0_0`, `r5fss1_0`, `r5fss1_1`), the cores are always solved together. |
| `am263p4-jtag`       | Build and load via JTAG (XDS110) into the cores and run (DEVBOOT mode). |
| `am263p4-image`      | Build and pack everything into `maby.mcelf`. |
| `am263p4-flash`      | Flash bootloader + image via UART (UART boot mode). |
| `am263p4-load`       | Load the image via UART into RAM and run it (UART boot mode). |
| `maby-help`          | Show all targets and the current options. |

Core assignment: `model` → `r5fss0_0`, `can` → `r5fss1_0`, `eth` → `r5fss1_1`.

## Pins from the Simulink model (AM263P4)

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

```{todo}
CMake structure (_build folder per module, sources.cmake), TGTSYS files, code generator PY_CANFUNC.
```
