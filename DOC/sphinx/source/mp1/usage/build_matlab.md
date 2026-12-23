# Buildsystem: MATLAB

The model lives in `CORE/model/model.slx`.

| Script | Where | What it does |
|--------|-------|--------------|
| `build_libs.m`  | `COMMON/simulink/` | Runs `gen.py`, builds the block libraries (input, output, adc, pwm, can, eth) of one board into `_BUILD/gen/<board>/simulink/<lib>/` and makes it the active board. Run once per board and whenever a board JSON or a generator changes. Then refresh the Library Browser. |
| `maby_board.m`  | `COMMON/simulink/` | Shows the active board, or switches to another one whose libraries are already built. |
| `init_model.m`  | `CORE/model/`      | Sets and saves the global model config (fixed step 2 ms, ERT, portable word sizes, …). |
| `model_build.m` | `CORE/model/`      | Generates the C code and the A2L file for the active board into `_BUILD/gen/<board>/model_ert_rtw/` and the pins used by the MABY blocks into `_BUILD/gen/<board>/pins/model.json`. Parameters are built tunable and block outputs measurable for XCP; the `.slx` stays unchanged. |

The blocks are generated from `COMMON/simulink/<lib>/gen_<lib>.py` using the pin lists of the board,
e.g. `BSP/am263p4/lp/simulink/pwm.json`. `<board>` is the board folder below `BSP/`:

```matlab
build_libs('am263p4/lp')    % build the libraries of a board and make it active
build_libs                  % same for the active board (without one: am263p4/lp)
maby_board('am263p4/lp')    % switch to a board that is already built
maby_board                  % show the active board

model_build('model', 'am263p4/lp')    % switch to a board and build the model for it
model_build                           % build it for the active board
```

For the LaunchPad on the MABY_LP_Adapter use `build_libs('am263p4/maby_lp')`.

Everything generated for a board is kept in `_BUILD/gen/<board>/`, so the boards do not overwrite each other. The
libraries have the same names for all boards, only those of the active board are on the MATLAB path. The active board is
stored in `_BUILD/board`, which `model_build`, the Simulink build buttons and the Linux build read as well. Opening
the model restores the path after a MATLAB restart. After a switch with `maby_board`, run `model_build` once for that board.

If the model uses a pin or message the active board does not have, `model_build` stops and lists the blocks. A block keeps
its pin when the board is switched.

A new board only needs its folder `BSP/<platform>/<board>/` with `simulink/*.json`.

```{todo}
Code generator PY_SFUNC, sequence build_libs → gen.py → libraries, model_build → C code + A2L.
```
