# Fundamentals for Real-Time Systems

```{todo}
- What real-time means: correctness depends on result and time, predictable instead of fast
- Hard / firm / soft real-time
```

## Timing of Cyclic Real-Time Systems

```{todo}
- Cyclic execution: timer → task start → execution → outputs
- Timer-to-task latency and jitter
- Condition: maximum latency + worst-case execution time ≤ cycle period
- Effect of jitter on control: discrete controllers assume a constant sampling period
```

```{figure} /DOC/sphinx/img/RT-Cyclic-Execution.drawio.svg
:width: 100%

Latency, execution time and margin within one cycle
```

```{figure} /DOC/sphinx/img/RT-Jitter.drawio.svg
:width: 100%

Effect of jitter on the sampling period
```

## RTOS

```{todo}
- What an RTOS is and how it differs from a general purpose OS
- Bounded and predictable latencies instead of maximum throughput
- Typical use on microcontrollers, FreeRTOS as example
```

```{figure} /DOC/sphinx/img/RTOS-vs-Linux.drawio.svg
:width: 100%

Structure of an RTOS and an embedded Linux system
```

## Embedded Linux

```{todo}
- Linux as general purpose OS and why it is not real-time capable by default
- PREEMPT_RT: what it changes, mainline since 6.12
- Core isolation: one CPU core exclusively for the real-time task
- Limit: L2 cache and memory bus stay shared
```

```{figure} /DOC/sphinx/img/Linux-PREEMPT-RT.drawio.svg
:width: 100%

Latency with and without a preemptible kernel
```

```{figure} /DOC/sphinx/img/Linux-Core-Isolation.drawio.svg
:width: 100%

Core isolation on the Raspberry Pi 4 with shared L2 cache
```

## Cache and Tightly Coupled Memory

```{todo}
- Memory hierarchy: L1, shared L2, DRAM
- Cache misses make the execution time variable → jitter
- TCM: fixed access time, no misses
```

```{figure} /DOC/sphinx/img/Memory-Hierarchy.drawio.svg
:width: 100%

Memory hierarchy of the Cortex-A72 and the Cortex-R5F
```

## Safety

```{todo}
- Freedom from interference
- Watchdog and safe state (e.g. torque off)
- Complexity of Linux vs. RTOS
```

```{figure} /DOC/sphinx/img/Safety-Watchdog.drawio.svg
:width: 100%

Fault detection and transition to the safe state
```
