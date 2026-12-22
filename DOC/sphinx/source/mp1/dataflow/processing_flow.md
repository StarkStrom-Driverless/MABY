# Processing Flow

```{todo}
Sequence of one cycle: HW timer → model task (fetch inputs, Simulink model, update outputs, XCP event) → XCP task / ACYC task; data flow CAN RX → model → CAN TX.
```

```{figure} /DOC/sphinx/img/Embedded-Realtime-Flow-Model-CAN.drawio.svg
:width: 100%

Timing of the cyclic task and the CAN communication
```

```{figure} /DOC/sphinx/img/Embedded-Realtime-Flow-Model-ETH.drawio.svg
:width: 100%

Timing of the cyclic task and the Ethernet communication
```
