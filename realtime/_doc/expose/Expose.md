# Allgemein
In diesem Teilbereich der Entwicklung einer Vehicle Control Unit "VCU" soll auf
die notwendigen Arbeitspackete für die Entwicklung der Embedded Software 
eingeangen werden.
Die dabei entwickelte Software soll dabei die Hardwareplatform TI AM263P4 
sowie linux unterstützen. 
Das Herz der embedded Software stellt dabei ein Matlab Simulink Model. 
Dieses wird über das Modul "Embedded Coder" zu einem Target-Unabhängigen 
code kompeliert.

# Arbeitspackete

## Funktionale Zusammenhänge erfassen

In diesem Schritt sollen alle Teilbereiche der Embedded Software 
Hardwareseitig sowie softwareseitig erfasst werden. 
Dies umfasst:
- Funktionalität für das lesen und schrieben von Modelvariablen 
- Targetplatform festlegen und mit den eigenheiten dieser Platform vertraut machen.
- Funktionalen überblick der einzelnen Module erstellen und wie diese über Hardware und software zusammen arbeiten

## Hardware Abstrahierung in Simulink

In diesem ersten Teilschritt soll in Matlab Simulink die Funktionalität 
integriert werden Hardware wie CAN, IO, ADC usw. als Funktionalen Block 
darzustellen. Dafür müssen entsprechende wrapper Funktionen erstellt werden
die von Simulink in eine Library überführt werden, welche dann im
Simulink-Model verwendet werden können und den zugriff auf Hardware im 
reelen Target-System ermöglicht.

## Linux Target System Wrapper

In diesem Arbeitspacket sollen für Linux enstrechende Wrapper funktionen 
geschrieben werden mit denen das Simulink-Model zyklisch unter Linux 
laufend in der lage ist zu interagieren.
Dies umfasst für IO wie: 
- Input
- Output
- ADC
- PWM
device-files ähnliche datein mit denne z.B. über
`echo 1 > dev/input/A1` eine Eingabe simuliert werden kann oder über
`cat dev/output/A2` das Verhalten des Models nach außen eingesehen werden kann.
Für CAN soll dabei ein wrapper System entwickelt werden, welches SocketCAN 
verwendet.

## XCP auf unter Linux testen

In diesem Abschnitt soll XCP über SocketCAN auf dem Targetsystem getetstet werden.
Später soll dies auf dem AM263P4 ebenfalls unter der selben API implementiert werden.

## LP-AM263P4 Board in betrieb nehmen

In deisem Schritt sollen das LP-AM263P4 Baord in betrieb genommen werden.
Hierführ sollen folgende Aspeckte beleuchtet werden.
- Wie starten alle 4 Cores aus dem Flash herraus
- Wie können Core0 und Core1 im lockstep laufen
- Alle Cores laufen mit einem FreeRTOS
- Erste Examples zu CAN TX und RX auf Core2 aus dem SDK sollen ausprobiert werden
- Erstes Beispiel für LWIP auf Core3 soll getestet werden

## Inter Process Communication für CAN implementieren

Implementieren der Trennung fon CAN-Nachriten Decodierung und Encodierung vom
Simulink-Model soll über ein Shared-Memory mit IPC laufen.

## Simulink auf TGTSYS AM263P4 erstmals testen

In diesem Teil teil soll erstmals das Simulink-Model unter der realen Target Platform
mit einem Demo-Model auf funktionalität getestet werden.

## Inter Process Communication für Ethernet implementieren

In diesem Teil der Flow von LWIP -> UDP -> Protobuf -> Simulink implementiert werden

## XCP auf TGTSYS AM263P4

in diesem Teil soll XCP auf dem TGTSYStem implemenitert werden. Hierführ soll
in core0 und core1 (lockstep) neben dem Model mit niedriger prio der xcp client 
laufen und zyklisch auf modelvariablen zugreifen.

## Performance Monitoring

Unter linux (linuxtimestamp) sowie AM263 (High Pressicion Timer) soll ein Performance
monitoring implementiert werden. 
- Task Jitter soll angeschaut werden
- Task Execution time soll angeschaut werden

## Hardware Inbetriebnahme

Das ganze soll hier auf der reellen Hardwaer implementiert werden. Dafor wurde alles auf dem LP-AM263P4
board getestet.

## Bootloader

Auf dem AM263P4 soll ein Bootloader implementiert werden. Das includiert
- AB Bootloader aus dem Falsh (als sekundary bootloader)
- XCP Update möglich

## Automation Tools

Der Build und das Deployment soll so gut wie möglich üper tools automatisiert werden.

# Gant Chart
- Targetsystem Auswahl Evalurieren
    - AM68
    - IMX95
    - STM32H7
    - TI AM263P4

- Funktionale Zusammenhänge erfassen auf AM263P4
    - Wo läuft das Model
    - Wie kann man Variablen anpassen
    - Wie kommen CAN-Nachrichten in das Model
    - Wie kommen Ethernet Nachrichten in das Model

- Simulink Blöcke erstellen
    - Linux
        - maby_input
        - maby_output
        - maby_pwm
        - maby_adc
        - CAN
            - CAN in simulink
            - CAN decodierung
            - CAN shared Memroy 
    - AM263P4
        - maby_input
        - maby_output
        - maby_pwm
        - maby_adc
        - CAN
            - CAN in simulink
            - CAN decodierung
            - CAN shared Memroy 

- Platform abstrahierung
    - linux
        - maby_mem (malloc, free, usw.)
        - maby_thread (threads)
        - maby_ipc (ipc über semaphoren)
        - maby_sem (semaphoren)
        - maby_shared_mem (shared_memory)

    - AM263P4
        - maby_mem (malloc, free, usw.)
        - maby_thread (threads)
        - maby_ipc (ipc über semaphoren)
        - maby_sem (semaphoren)
        - maby_shared_mem (shared_memory)

- XCP
    - linux
        - xcp unter linux testen mit socketCAN
    - AM263P4
        - xcp unter am263p4 testen mit echtem CANFD
    
- LP-AM263P4 Board in betrieb nehmen
    - 4 Cores handling
    - Lockstep Core0 + Core1
    - FreeRTOS auf allen Cores
    - CAN-Bus
    - LWIP

