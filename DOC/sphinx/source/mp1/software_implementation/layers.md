# Layers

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

```{toctree}
:maxdepth: 1

/REALTIME/APP/_build/sphinx/doc
/REALTIME/CORE/model/_build/sphinx/doc
/REALTIME/CORE/can/_build/sphinx/doc
/REALTIME/CORE/eth/_build/sphinx/doc
/REALTIME/PLAT/_build/sphinx/doc
/REALTIME/BSP/_build/sphinx/doc
```
