# Buildsystem: MATLAB

A project is a folder of its own outside of the MABY repository. The stack is not changed by a build.
Start with a copy of `fse_maby_template`:

| File | Content |
|------|---------|
| `maby.m`          | Paths to the stack (`cfg.maby`, the `REALTIME` folder), model, parameters and `_BUILD`; runs all commands |
| `maby.json`       | Boards, CAN databases and proto files of the project |
| `model.slx`       | Simulink model, the name is fixed |
| `model_params.m`  | Workspace parameters, loaded before every model build |
| `CMakeLists.txt`  | CMake entry, reads the stack path from `maby.m` |
| `_BUILD/`         | Everything generated for the project |

## Commands

Run in MATLAB in the project folder, without `.m`:

| Command | What it does |
|---------|--------------|
| `maby`                  | Dialog to select action and board |
| `maby --create <board>` | Creates missing files, builds all block libraries, applies the model settings (fixed step 2 ms, ERT, ...) and saves the model, then like `--init` |
| `maby --update <board>` | Builds only blocks that changed or are new, deletes those that are gone, then like `--init` |
| `maby --init <board>`   | Loads the existing libraries, opens the model with the MABY tab and builds the model code |
| `maby --build <board>`  | Loads the parameters, generates C code and A2L into `_BUILD/gen/<board>/model_ert_rtw/` |

`<board>` is the folder below `BSP/`, e.g. `am263p4/maby_lp`, `am263p4/lp` or `linux`. Without a board the loaded one is
used, otherwise the dialog asks. Without the MATLAB desktop, action and board have to be given:

```shell
matlab -batch "maby --build linux"
```

The program itself is built by the MABY tab or by CMake.

Existing files are never replaced by `--create`. If `maby.json` is missing, it is created and has to be filled in before
`--create` is run again. Values changed by hand in the workspace are overwritten by `model_params.m` with the next build.

## MABY tab

The tab is created from the boards in `maby.json` when the model is opened, in `_BUILD/toolstrip/` of the project.

| Button | What it does |
|--------|--------------|
| Platform list   | Selects the target for all buttons, `linux/<board>` or `am263p4/<board>`; the button shows the selected one |
| `Build`         | Generates the model code and builds the program, only changed files are compiled |
| `Full-Build`    | Deletes the build folder of the target and the model code of the board, then builds everything |
| `Build + Flash` | `Build`, then flashes the image over JTAG (`am263p4-jtag-update`, AM263P4 only) |
| `Flash`         | Flashes without generating new model code; changed C sources are still compiled |
| `Log-Fenster`   | Opens a window that shows the output as well |

The output appears in the MATLAB command window. While the log window is open, the output of the model build is only shown
once the model build has finished. `Full-Build` keeps the block libraries, use `maby --update` or `maby --create` for them.
Options set with `cmake -D...` are lost with the build folder.

For the AM263P4 every build also writes `_BUILD/<board>.zip` with `maby.mcelf`, `model.out` and `model.a2l` of the
same build. It belongs to the CMake target `am263p4-image` and is replaced each time.

## maby.json

```json
{
    "boards": ["am263p4/maby_lp", "linux"],
    "can": {
        "node": "MABY",
        "channels": {
            "can2": { "dbc": "../fse_datenbasen_2713/can3.dbc" }
        }
    },
    "eth": {
        "interfaces": {
            "udp0": { "rx": "../fse_datenbasen_2713/udp0_rx.proto", "tx": "../fse_datenbasen_2713/udp0_tx.proto" }
        }
    }
}
```

Paths are absolute or relative to `maby.json`. Channels a board does not have (`BSP/<board>/simulink/can.json`) are
skipped for that board.

## What `--update` builds

Every block has a fingerprint of its code in `manifest.json`; `built.json` holds the state of the last complete build.
Only blocks with a different fingerprint are compiled, so messages of an unchanged DBC stay untouched. If a library has
no change at all, it is not touched. Otherwise the library file (`.slx`) is put together again from old and new blocks.
Changes in headers of the stack are not detected, use `--create` after a stack update.

## Boards

```{figure} /img/Build-Boards.drawio.svg
:width: 100%

Every board has its own generated code and build folders
```

The pins come from the lists of the board, e.g. `BSP/am263p4/lp/simulink/pwm.json`, the blocks are generated from
`COMMON/simulink/<lib>/gen_<lib>.py`. Everything generated for a board is kept in `_BUILD/gen/<board>/` of the project,
so boards and projects do not overwrite each other. Only the libraries of one board are on the path.

After a MATLAB restart run `maby --init` before opening the model, otherwise its MABY blocks are not linked and a warning
is shown. If the model uses a pin or message the board does not have, the build stops and lists the blocks. A block
keeps its pin when the board is switched.

A new board needs its folder `BSP/<platform>/<board>/` with `simulink/*.json`.

```{todo}
Code generator PY_SFUNC, sequence build_libs → gen.py → libraries, model_build → C code + A2L.
```
