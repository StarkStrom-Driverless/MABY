# Usage

## Quick start

```{figure} /img/Build-Flow.drawio.svg
:width: 100%

From the board configuration to the program
```

MATLAB generates the C code for one board, CMake builds it together with the C sources. SysConfig only runs for the
AM263P4 and does not depend on the model.

Copy `fse_maby_template`, set the stack path in `maby.m` and the boards and databases in `maby.json`. Then, in the project
folder, first in MATLAB and then in the shell:

```matlab
maby --create am263p4/lp
```

```shell
cmake -S . -B _BUILD/linux/lp -DTGTSYS=linux
cmake --build _BUILD/linux/lp
```

## Running on Linux

Create the virtual CAN interfaces (as root):

```shell
sudo <MABY>/REALTIME/TOOLS/vcan.sh up
```

Then start the program from the project folder. On Linux, `maby` contains the model, CAN and Ethernet
applications (`REALTIME/tmux_realtime <board> <project>` opens a ready-made tmux session):

```shell
./_BUILD/linux/lp/maby
```

Digital and analog IO is emulated through files below `dev/` (e.g. `dev/pwm/`).

## Running on the AM263P4

1. Set the boot switches to **DEVBOOT** and connect the XDS110 USB port.
2. Build and load:

   ```shell
   cmake --build _BUILD/am263p4/lp --target am263p4-jtag
   ```

If the XDS110 does not connect (error `-260`), reconnect USB, close any open CCS debug session and try again.

## Configuration

| What | Where |
|------|-------|
| CAN channels (enable, baud rate, CAN/CAN FD, encode/decode/pass) | `APP/_build/include/tgtsys_<target>.h` |
| Logical CAN channel → MCAN instance | `BSP/am263p4/<board>/can_map/maby_can_map.c` |
| CAN databases and proto files | `maby.json` of the project |
| CAN channels the blocks may use | `BSP/<target>/<board>/simulink/can.json` |
| Board pins for the Simulink blocks | `BSP/<target>/<board>/simulink/*.json` |
| Pin mux / peripherals (AM263P4), without the model pins | `BSP/am263p4/<board>/<core>/<core>.syscfg` |
| Model cycle time | `MABY_STEP_NS` in `CORE/model/_build/include/model.h` and `FixedStep` in `init_model.m` |
