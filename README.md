# MABY
## Description
The MABY (Micro Auto Boy) is a self developed "Vehicle Control Unit" (VCU) used in formula student.

## Overview
- [Software Overview](docu/Software-Overview.md)

## Structure
- `REALTIME/BSP/` – hardware/OS specific drivers: `include/` (API headers), `linux/`, `am263p4/` (implementations, `maby_bsp_init()`), `common/`
- `REALTIME/COMMON/` – platform independent modules (`simulink/` S-function wrappers, later codecs, servers)
- `REALTIME/CORE/` – functionality (engines `model`, `can`, `eth`)
- `REALTIME/APP/<app>/main.c` – one program per app (`model`, `can`), generic `main()`: `maby_bsp_init()` then the CORE engine
- Build: `cd REALTIME && make TGTSYS=linux|am263p4` -> `REALTIME/_BUILD/<tgt>/` (generated, not tracked)
