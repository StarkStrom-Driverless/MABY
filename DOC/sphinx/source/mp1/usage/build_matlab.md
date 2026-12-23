# Buildsystem: MATLAB

The model lives in `CORE/model/model.slx`.

| Script | Where | What it does |
|--------|-------|--------------|
| `build_libs.m`  | `COMMON/simulink/` | Runs `gen.py`, builds the block libraries (input, output, adc, pwm, can, eth) of one board into `_BUILD/gen/<board>/simulink/<lib>/` and puts them on the MATLAB path. Run once per board and whenever a board JSON or a generator changes. Then refresh the Library Browser. |
| `maby_board.m`  | `COMMON/simulink/` | Puts the libraries of a board that are already built on the path of this MATLAB session, or shows whose are on it. |
| `init_model.m`  | `CORE/model/`      | Sets and saves the global model config (fixed step 2 ms, ERT, portable word sizes, …). |
| `model_build.m` | `CORE/model/`      | Generates the C code and the A2L file for a board into `_BUILD/gen/<board>/model_ert_rtw/`. Parameters are built tunable and block outputs measurable for XCP; the `.slx` stays unchanged. |

```{figure} /DOC/sphinx/img/Build-Boards.drawio.svg
:width: 100%

Every board has its own generated code and build folders
```

The blocks are generated from `COMMON/simulink/<lib>/gen_<lib>.py` using the pin lists of the board,
e.g. `BSP/am263p4/lp/simulink/pwm.json`. `<board>` is the board folder below `BSP/`:

```matlab
build_libs('BSP/am263p4/lp/simulink')              % build the libraries of a board
model_build('model', 'BSP/am263p4/lp/simulink')    % generate the model code for a board
maby_board('BSP/am263p4/lp/simulink')              % only put the libraries on the path, to view or edit the model
maby_board                                          % show whose libraries are on the path
```

For the LaunchPad on the MABY_LP_Adapter use `build_libs('BSP/am263p4/maby_lp/simulink')`.

`BSP/linux/simulink` is the board `linux`, for Linux without a real board: `build_libs('BSP/linux/simulink')`,
`model_build('model', 'BSP/linux/simulink')`, build folder `_BUILD/linux/linux`.

The board always has to be given as its simulink folder, no active board is stored. Everything generated for a board is kept in
`_BUILD/gen/<board>/`, so the boards do not overwrite each other. The libraries have the same names for all boards, so
only those of one board are on the path. After a MATLAB restart none are: run `maby_board` or `model_build` with the
board before opening the model, otherwise its MABY blocks are not linked and a warning is shown. The Simulink build and
flash buttons offer every board as `linux/<board>` and `am263p4/<board>`.

If the model uses a pin or message the board does not have, `model_build` stops and lists the blocks. A block keeps
its pin when the board is switched.

A new board only needs its folder `BSP/<platform>/<board>/` with `simulink/*.json`.

```{todo}
Code generator PY_SFUNC, sequence build_libs → gen.py → libraries, model_build → C code + A2L.
```
