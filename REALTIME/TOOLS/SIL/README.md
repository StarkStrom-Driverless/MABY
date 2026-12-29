# SIL – XCP-Slave in der Linux-Emulation (Docker)

Baut die Echtzeit-Software aus `REALTIME/` (Linux-Emulation) mit dem Modellcode, den
MATLAB/Simulink erzeugt hat, und startet sie als XCP-Slave (XCPlite, **CAN FD** auf `can6`,
IDs 0x7F0/0x7F1). Damit lassen sich Modell und XCP ohne Hardware testen. Der Quellcode in
`REALTIME/` wird dabei **nicht verändert**; Anpassungen passieren nur in der Build-Kopie.

## Vorbereitung (einmal bzw. nach Modelländerungen)
1. **MATLAB** (siehe `REALTIME/README.md`): `build_libs` in `COMMON/simulink`, dann
   `init_model('model')` und `model_build` in `CORE/model`.
   Ergebnis: `REALTIME/_BUILD/gen/linux/` (C-Code + `model.a2l`).
2. **MATLAB-Header** für den Linux-Build kopieren (nach MATLAB-Updates wiederholen):
   `./copy_matlab_headers.sh` → `matlab_include/` (nicht im Git, Lizenz MathWorks).

## Start (Mac mit OrbStack oder Docker Desktop)
```sh
cd REALTIME/TOOLS/SIL
docker compose up --build                      # Modelländerung = neu bauen
docker compose exec slave candump can6         # mitlesen
docker compose exec slave tail -f /var/log/maby.log
docker compose cp slave:/shared/maby.a2l .     # A2L mit Adressen
```
Mit der Weboberfläche als Master (im Container oder auf dem Pi): `WEBAPP/dev/`.

## Was beim Bauen passiert
1. XCPlite-Korrektur für die 64-Bit-Emulation (`patches/fix_axsdd_daq_base.py`, siehe unten).
2. CMake-Build von `maby` (Modell, CAN und Ethernet in einem Programm) mit `-DMATLAB_ROOT` auf die kopierten Header.
3. **A2L-Adressen:** `model_build` läuft auf dem Mac ohne Linux-ELF, die A2L enthält deshalb nur
   Platzhalter (`0x0000 /* @ECU_Address@model_B.Gain@ */`). `fill_a2l.py` fragt gdb nach der
   Adresse jedes Ausdrucks in der gebauten ELF und ergänzt EPK und CAN-IDs (`IF_DATA XCP`).
4. Start von `maby` (Kanäle und XCP-Kanal 6 stehen in `APP/linux/maby/main.c`).

## Inhalt
| Datei | Zweck |
|---|---|
| `Dockerfile`, `Dockerfile.dockerignore`, `start.sh`, `docker-compose.yml` | Slave-Container (Build-Kontext `REALTIME`) |
| `fill_a2l.py` | Adressen aus der ELF in die Simulink-A2L eintragen |
| `copy_matlab_headers.sh` | benötigte MATLAB-Header nach `matlab_include/` |
| `patches/fix_axsdd_daq_base.py` | Korrektur eines XCPlite-Fehlers (nur Build-Kopie) |
| `test_udp/`, `build_udp.sh` | Variante ohne `vcan` (UDP statt SocketCAN), z. B. für CI |

## Gefunden (offen)
1. **XCPlite, Adressmodus AXSDD:** `XcpEvent()` setzt die Basisadresse für Adresserweiterung 0 auf
   `NULL` (nur im Modus ACSDD richtig). AM263P4: ohne Folgen (Basis 0); Linux-Emulation (64 Bit):
   **Absturz beim ersten Event nach Messstart.** Korrektur: Bedingung um
   `|| defined(XCP_ADDRESS_MODE_XCPLITE__AXSDD)` ergänzen (4 Stellen).
2. COPY_CAL_PAGE → `ERR_CMD_UNKNOWN` (Speichern im Flash fehlt).
3. `model_build` auf dem Mac erzeugt eine A2L ohne Adressen – für den Container ergänzt
   `fill_a2l.py` sie; für das AM263P4-Image müsste `model_build` die TI-ELF bekommen.
