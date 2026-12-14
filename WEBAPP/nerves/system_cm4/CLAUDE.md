# maby_system_cm4

Eigenes Nerves-System für den CM4 der MABY-VCU, abgeleitet von `nerves_system_rpi4` **v2.2.2** (Linux 6.18, Buildroot 2026.08.1, OTP 29).
Einziger Zweck bisher: **CAN-Unterstützung** (Spike S1 in `Notizen/ADR-001-Tech-Stack.md` (außerhalb des Repos)).

## Änderungen gegenüber dem Original
- `linux-6.18.defconfig`: CAN-Kern, CAN_RAW, CAN_BCM, CAN-Netlink, `vcan`, `mcp251xfd` (alles fest eingebaut, keine Module nötig). Geprüft am 16.11.2026 mit `make maby_defconfig` gegen den RPi-Kernel 6.18.50: alle Optionen werden übernommen.
- `nerves_defconfig`: `iproute2` (Bitrate setzen, `vcan` anlegen) und `can-utils` (`candump`, `cansend`). Beide Pakete gibt es in Buildroot 2026.08.1.
- `mix.exs`: App-Name `:maby_system_cm4`, keine vorgebauten Artefakte (`artifact_sites: []`).
- `nerves_defconfig`: `socketcand` (CAN über TCP freigeben, Entwicklungsaufbau mit Slave auf dem Mac)
- `VERSION`: `2.2.2-maby.2`
- `post-createfs.sh` + vorab erzeugte `fwup.conf`: Im Docker-Build auf macOS gibt es kein `mix`; das Original-Skript bricht dort ab. **Nach Änderungen an `fwup.conf.eex` im Systemordner `mix generate_fwup_conf` ausführen.**
- Achtung beim Kopieren: `post-build.sh` und `post-createfs.sh` müssen ausführbar sein (`chmod +x`).

## Regeln
- **System-Build nicht abbrechen.** Ein Abbruch während `configure` kann einen kaputten Stand im Docker-Build-Cache hinterlassen (z. B. `host-bison`: `#define pid_t int` → "two or more data types"). Dann das Docker-Volume direkt löschen: `docker volume rm $(docker volume ls -q | grep maby_system_cm4)` und neu bauen (ca. 25 min). `mix nerves.clean` und `mix nerves.system.shell` helfen in dem Fall nicht, weil beide vorher selbst bauen und am selben Fehler abbrechen.
- Änderungen hier lösen einen kompletten System-Neubau aus (30–60 min). Deshalb sammeln und gezielt ändern.
- Upstream-Updates: Diff zu `nerves_system_rpi4` übernehmen, die MABY-Blöcke (markiert mit `# --- MABY`) erhalten.
- Firmware-Overlays (z. B. `mcp251xfd.dtbo`) werden in der App über `config/yellow/fwup.conf` ausgeliefert, nicht hier.
