# MABY Architecture

The following evaluation compares standard Linux, Linux with PREEMPT_RT and a microcontroller. The software architecture of the MABY is used on all of these platforms. This chapter therefore presents the hardware and software concept of the MABY. It does not describe the implementation in detail, but explains the concept and the mechanisms behind it. The development of the MABY itself is part of [Master Project 1](/mp1/index.md).

## Hardware Concept

```{todo}
- Hardware concept
```

## Software Concept

The software is divided according to its main tasks. The execution of the model, the CAN communication and the Ethernet communication each run in a separate process or on a separate CPU, depending on the platform. The model is the Simulink model of the vehicle, or in general the application that is executed cyclically.

```{figure} /img/Embedded-Software-Overview.drawio.svg
:width: 100%

Overview of the MABY software architecture
```

The main process executes the model cyclically. Every cycle has the same sequence: the inputs are read, the Simulink model is executed and the outputs are written. After that, the processes or CPUs for CAN and Ethernet are woken up by inter-process communication (IPC).

CAN and Ethernet are connected to the model via a shared memory:

- **Receiving:** Incoming messages are decoded separately and stored in the shared memory. The model runs completely asynchronously to this.
- **Sending:** The model writes its outputs to the shared memory and only notifies CAN and Ethernet with an IPC call. They then encode and send the data.

This separation removes the decoding and encoding work from the model process. If CAN and Ethernet run on separate CPUs, they also have their own resources. For example, the complete network stack is then located on the Ethernet CPU, so that its non-preemptible sections hardly affect the model. The same applies to CAN.

This separation is also possible on Linux. With core isolation, one CPU is reserved for a process and the process is bound to it. In addition, interrupts, for example of the network, can be moved to other CPUs so that they do not disturb the model.

### Cyclic Execution

The two following figures show in more detail how the cyclic task interacts with the CAN and Ethernet communication:

- **Decoding is asynchronous:** Received CAN and Ethernet messages are decoded independently of the cyclic task. The model reads the data from the shared memory in the next cycle.
- **Sending is synchronous:** After the outputs are written, the IPC call starts the encoding and sending on the two other cores.

The decisive part is the red arrow from the reset of the HR timer to the start of "Fetch Inputs". This time is the timer-to-task latency, and its variation from cycle to cycle is the jitter. It is measured in every cycle and is part of the following evaluation.

```{figure} /img/Embedded-Realtime-Flow-Model-CAN.drawio.svg
:width: 100%

Timing of the cyclic task and the CAN communication
```

```{figure} /img/Embedded-Realtime-Flow-Model-ETH.drawio.svg
:width: 100%

Timing of the cyclic task and the Ethernet communication
```
