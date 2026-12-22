# MABY Architecture

## Hardware Concept

```{todo}
- Hardware concept
```

## Software Concept

```{todo}
- Separate processes for model, CAN and Ethernet, data exchange via shared memory
```

```{figure} /DOC/sphinx/img/Embedded-Software-Overview.drawio.svg
:width: 100%

Overview of the MABY software architecture
```

### Cyclic Execution

```{todo}
- Timer starts the cyclic task, IPC notify starts sending after the outputs are written
- Received data is written to shared memory and read by the model in the next cycle
```

```{figure} /DOC/sphinx/img/Embedded-Realtime-Flow-Model-CAN.drawio.svg
:width: 100%

Timing of the cyclic task and the CAN communication
```

```{figure} /DOC/sphinx/img/Embedded-Realtime-Flow-Model-ETH.drawio.svg
:width: 100%

Timing of the cyclic task and the Ethernet communication
```
