# maby_core

XCP-Master in Elixir (ohne Abhängigkeiten): CAN-Transporte, XCP-Protokoll, DAQ, A2L-Leser und `Maby.Device` als API für die Anwendung. Schnittstelle: `../../Notizen/Schnittstellen.md`.

## Aufbau
| Modul | Aufgabe |
|---|---|
| `Maby.Can.Frame` | `struct can_frame` / `canfd_frame` (CAN FD, Auffüllen auf gültige Länge) und native `sockaddr_can` (Familie NICHT in `addr`, siehe Spike S1) |
| `Maby.Xcp.Transport.SocketCan` | SocketCAN über `:socket` (Pi: `vcan0`/`can0`, `fd: true` für CAN FD), Kernel-Filter, select |
| `Maby.Xcp.Transport.Socketcand` | CAN über TCP zu socketcand (Mac-Entwicklung, Tests) |
| `Maby.Xcp.Protocol` | Befehle/Antworten als reine Funktionen; Byte-Reihenfolge des Slaves |
| `Maby.Xcp.Daq` | Signale auf ODTs verteilen (Reihenfolge bleibt!), DTOs zu Abtastungen zusammensetzen; DTO-Kopf 1–4 Byte (XCPlite: 4), Zeitstempel-Überlauf |
| `Maby.Xcp.Master` | ein Befehl zur Zeit, zusammengesetzte Abläufe (SET_MTA+DOWNLOAD, DAQ-Konfiguration) atomar |
| `Maby.A2L` | A2L-Teilmenge: MOD_PAR, MEASUREMENT, CHARACTERISTIC (VALUE), COMPU_METHOD, RECORD_LAYOUT |
| `Maby.Subscriptions` | mehrere Browser messen gleichzeitig: Vereinigung der abonnierten Signale im schnellsten passenden Raster (`Maby.Device.daq_fit/2`), Verteilung pro Abonnent als Pakete (50 ms), Verlauf (10 s), Ablehnung bei zu hoher Buslast |
| `Maby.Device` | Verbindung halten (Lebenszeichen, Wiederverbindung, Messung fortsetzen), EPK, Bereichs-/Schreibschutz, Rücklesen, Raster vom Slave (GET_DAQ_EVENT_INFO), Buslast (klassisch/FD); Ereignisse an Abonnenten |

## Befehle
```sh
mix test      # 37 Tests gegen den Python-Simulator aus ../../xcp-prototype (python-can nötig, z. B. dessen .venv)
              # + 3 Tests gegen Maximilians echten Slave, nur mit MABY_TI_SLAVE (Linux: ../dev/test_ti_slave.sh)
```

## Regeln
- Neue Funktion = Test gegen den Simulator (`test/device_sim_test.exs`), so wie im Python-Prototyp.
- Längen immer aus CONNECT (MAX_CTO/MAX_DTO) und GET_DAQ_PROCESSOR_INFO (DTO-Kopf) ableiten, nie fest 8 annehmen.
- CAN-IDs kommen aus der A2L (`XCP_ON_CAN`); Standard 0x7E0/0x7E1 (TI-Slave), Python-Simulator 0x7F0/0x7F1.
- Funktionen mit mehreren optionalen Argumenten vermeiden (Fehler bei `start_daq/2`, siehe Test „API ohne Gerätenamen“).
- `Maby.Xcp.Transport.SocketCan` läuft nur unter Linux mit CAN im Kernel (Pi); auf dem Mac `Socketcand` verwenden.
