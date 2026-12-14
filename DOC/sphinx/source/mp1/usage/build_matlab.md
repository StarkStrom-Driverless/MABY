# Buildsystem: MATLAB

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

```{todo}
Codegenerator PY_SFUNC, Ablauf build_libs → gen.py → Bibliotheken, model_build → C-Code + A2L.
```
