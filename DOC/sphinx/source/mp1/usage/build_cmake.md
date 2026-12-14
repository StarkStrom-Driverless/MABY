# Buildsystem: CMake

## Configure (once per target)

```shell
cmake -S . -B _BUILD/linux   -DTGTSYS=linux
cmake -S . -B _BUILD/am263p4 -DTGTSYS=am263p4
```

## Compile

```shell
cmake --build _BUILD/linux
cmake --build _BUILD/am263p4
```

The `model` program is only built when generated model code exists (`model_build` was run).

## AM263P4 targets

| Target | Description |
|--------|-------------|
| `all`                | Build all programs (default). |
| `sysconfig`          | Regenerate the SysConfig code of all cores. **Required after every `.syscfg` change** — a normal build does not do this. |
| `sysconfig_<core>`   | Regenerate one core (`r5fss0_0`, `r5fss1_0`). |
| `am263p4-jtag`       | Build and load via JTAG (XDS110) into the cores and run (DEVBOOT mode). |
| `am263p4-image`      | Build and pack everything into `maby.mcelf`. |
| `am263p4-flash`      | Flash bootloader + image via UART (UART boot mode). |
| `am263p4-load`       | Load the image via UART into RAM and run it (UART boot mode). |
| `maby-help`          | Show all targets and the current options. |

Core assignment: `model` → `r5fss0_0`, `can` → `r5fss1_0`.

```{todo}
CMake-Struktur (_build-Ordner je Modul, sources.cmake), TGTSYS-Dateien, Codegenerator PY_CANFUNC.
```
