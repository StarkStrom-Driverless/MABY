# REALTIME

The realtime part of MABY: a Simulink model plus a CAN process, built from one code base for
several targets (currently **Linux** for simulation and the **TI AM263P4** LaunchPad).

| Folder     | Content |
|------------|---------|
| `APP/`     | Start-up per target (`APP/<target>/{model,can}/main.c`) and the target system config `APP/_build/include/tgtsys_<target>.h`. |
| `CORE/`    | The main applications: `model` (Simulink model), `can` (CAN gateway / codec), `eth`. Free of platform dependencies. |
| `COMMON/`  | Platform-independent functionality used by `CORE`, including the Simulink block generators in `COMMON/simulink/`. |
| `PLAT/`    | OS abstraction (threads, semaphores, memory). Lets e.g. an STM32 and a TI chip share FreeRTOS while using different BSPs. |
| `BSP/`     | Hardware abstraction per target: low-level CAN, IO, ADC, PWM, IPC, shared memory. The board's IO is described in `BSP/<target>/<board>/simulink/*.json`, which drives the Simulink blocks. |
| `TOOLS/`   | Helper scripts and the Python libraries `PY_SFUNC` (S-function generator) and `PY_CANFUNC` (CAN codec generator). |
| `_BUILD/`  | All generated and compiled output. Never edit by hand. |

## Quick start

```shell
# 1. MATLAB
cd COMMON/simulink
build_libs('BSP/am263p4/lp/simulink') % generate the Simulink block libraries of the board (once / after a JSON change)
cd ../../CORE/model
init_model('model')     % apply the global model config (once)
model_build('model', 'BSP/am263p4/lp/simulink') % generate the model C code into _BUILD/gen/am263p4/lp

# 2. Shell
cmake -S . -B _BUILD/linux/lp -DTGTSYS=linux
cmake --build _BUILD/linux/lp
```

## Documentation

| Topic | Page |
|-------|------|
| Prerequisites | [installation.md](../DOC/sphinx/source/maby/usage/installation.md) |
| Running, configuration | [usage.md](../DOC/sphinx/source/maby/usage/usage.md) |
| Simulink workflow, boards | [build_matlab.md](../DOC/sphinx/source/maby/usage/build_matlab.md) |
| CMake targets, pins | [build_cmake.md](../DOC/sphinx/source/maby/usage/build_cmake.md) |
| AM263P4, A/B boot | [am263p4.md](../DOC/sphinx/source/maby/software/bsp/am263p4.md) |
| Raspberry Pi 4 images | [rpi4.md](../DOC/sphinx/source/maby/software/bsp/rpi4.md) |
| Modules | [software/](../DOC/sphinx/source/maby/software/) |

How to build the documentation as HTML and PDF is described in the [README](../README.md#documentation) of the repository.
