# REALTIME

Realtime software of the MABY: drivers (BSP), Simulink wrappers, engines and the programs that are built from them.

## Structure
```
REALTIME/
  CMakeLists.txt        global entry: selects the target (TGTSYS) and the model (MDL)
  BSP/                  hardware (can, adc, pwm, input, output, isr, ipc, shm, tim, uart, bsp)
    _build/include/     driver API headers (maby_*.h, maby_bsp.h)
    linux/ am263p4/     implementations per target (linux = emulation, am263p4 = real hardware)
    am263p4/common/     drivers shared by all cores
    am263p4/<core>/     per core (r5fss0_0 lockstep: model, r5fss1_0: can)
    _build/tgtsys/      tgtsys_<tgt>.cmake  compiler / toolchain / flags per target
    _build/bsp/         bsp_<tgt>.cmake     BSP sources per target and program
  PLAT/                 software / operating system (sem, mtx, thread, mem)
    _build/include/     API headers
    linux/              implementations (later: freertos/)
    _build/             plat_<plat>.cmake   PLAT sources per operating system
  COMMON/maby_common/   shared types, io, ipc, makros
  COMMON/maby_print/    MABY_PRINT (formats a line, writes it via maby_uart_write)
  COMMON/maby_assert/   MABY_ASSERT (prints, then maby_bsp_halt())
  COMMON/simulink/      S-function wrappers (+ build_libs.m, clean.m)
  CORE/                 engines: model/ can/ eth/ (platform independent), entry points main_<prog>_start() / main_<prog>_stop()
  APP/                  programs: <tgt>/model/main.c, <tgt>/can/main.c (target specific startup, calls main_<prog>_start(), linux: waits and calls main_<prog>_stop())
    _build/CMakeLists.txt   collects the sources of all layers, defines the programs
  tools/vcan.sh         virtual CAN interfaces (linux)
  _BUILD/               generated, not tracked (see below)
```
Every layer has a `_build/sources.cmake` that only lists its sources and include paths.
`APP/_build/CMakeLists.txt` includes them and compiles each program directly from source (no static libraries).

## Build

### 1. Simulink libraries and model code (MATLAB, once / after model changes)
```matlab
cd REALTIME/COMMON/simulink
build_libs                % S-function libraries, then refresh the Library Browser
cd REALTIME/CORE/model
model_build('model')      % generates the code into REALTIME/_BUILD/model_ert_rtw
```
`COMMON/simulink/clean.m` removes the generated files again.
Without generated model code only `can` is built, `model` is skipped with a warning.

### 1b. Generate CAN code and MATLAB blocks from the DBCs
```bash
pip install cantools
TOOLS/maby_convert.py                       # TUI, config: TOOLS/convert.toml (or --config <file>)
TOOLS/maby_convert.py --generate [--all]    # without TUI
```
`convert.toml` holds the own node (`node`, its messages are TX, all others RX), the output folder, the
`CANx -> DBC` assignment and the messages that get a Simulink block. In the TUI `Enter` opens a CAN, the left
column lists its messages, `Right` switches to the generated files of the selected message, `g` generates the
MATLAB block of one message, `a` all of the CAN, `?` shows all keys. Afterwards run `build_libs` in MATLAB.

### 2. Configure (once per target)
```bash
cd REALTIME
cmake -S . -B _BUILD/linux   -DTGTSYS=linux
cmake -S . -B _BUILD/am263p4 -DTGTSYS=am263p4     # needs tiarmclang, see BSP/_build/tgtsys/
```
Each target has its own build directory `_BUILD/<tgt>`. Optional: `-DMDL=<model name>` (default `model`).

### 3. Compile
```bash
cmake --build _BUILD/linux -j                      # all programs
cmake --build _BUILD/linux --target can            # a single program
cmake --build _BUILD/linux --clean-first -j        # rebuild
cmake --build _BUILD/linux --target clean          # remove objects / binaries
```
The binaries end up in `_BUILD/<tgt>/` (`model`, `can`; `.out` on am263p4).

### 4. Run (linux)
```bash
sudo tools/vcan.sh up                              # virtual CAN interfaces can0..can5
_BUILD/linux/model                                 # terminal 1
_BUILD/linux/can                                   # terminal 2
```
Stop with Ctrl+C (SIGINT/SIGTERM).

## Add a new target
1. `BSP/_build/tgtsys/tgtsys_<tgt>.cmake` – compiler, flags, `MABY_COMPILE_DEFINITIONS`, `MABY_LINK_LIBRARIES`
2. `BSP/_build/bsp/bsp_<tgt>.cmake` – `MABY_BSP_SOURCES_<prog>` per program (optional `MABY_BSP_INCLUDES_<prog>`)
3. `BSP/<tgt>/...` – driver implementations incl. `maby_bsp_init()` / `maby_bsp_wait_exit()` / `maby_bsp_halt()` / `maby_uart_write()`
4. `set(MABY_PLAT <plat>)` in the tgtsys file and `PLAT/_build/plat_<plat>.cmake` – `MABY_PLAT_SOURCES`
