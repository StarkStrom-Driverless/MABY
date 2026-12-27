# Fundamentals for Real-Time Systems

Real-time capability means deterministic behavior. Deterministic means that there is a fixed upper bound for the response time, within which the result is guaranteed to be available. If no such bound can be given, real-time capability is not guaranteed.

The deadline is set by the application, the upper bound is a property of the system. A system is real-time capable for an application if its upper bound does not exceed the deadline.

Without real-time capability, the response is usually available very quickly, but the probability of a very late response never drops to zero. With real-time capability, the response time ends at the upper bound.

```{figure} /img/RT-Response-Time.svg
:width: 100%

Distribution of the response time with and without real-time capability (schematic)
```

Real-time requirements are divided into three classes:

- **Hard real-time:** Every deadline has to be met. A missed deadline can have severe consequences, such as damage or danger to people.
- **Firm real-time:** A result that arrives after the deadline can no longer be used and is discarded. A single miss causes no damage.
- **Soft real-time:** A late result can still be used, it is only less valuable. Missed deadlines are tolerated and only reduce the quality.

## Timing of Cyclic Real-Time Systems

In a real-time system, the execution of the model is always triggered by an event. The event can be periodic, for example the interrupt of a software or hardware timer, or it can come from outside, for example from an external input.

In both cases, some time passes between the trigger and the start of the model. This time is the latency. It is caused by internal processes of the system, which are described in the following sections, and is one of the factors that decide whether the system is real-time capable.

```{figure} /img/RT-Cyclic-Execution.drawio.svg
:width: 100%

Latency, execution time and margin within one cycle
```

After the latency, the model is executed, ideally without interruption. Since interruptions cannot always be avoided, they have to be included in the execution time. In the worst case, the latency and the execution time together must still fit into the cycle period:

$$
t_{\text{latency,max}} + t_{\text{execution,max}} \leq T_{\text{cycle}}
$$

The remaining time is the margin. The model has finished and the system waits for the next timer cycle. The margin is the buffer for longer latencies and execution times. If it is zero in the worst case, the shortest possible cycle period is reached.

In the ideal case, the task is started with a constant sampling period $T_s$. In a real system, the latency varies from cycle to cycle. The time between two starts of the task is therefore $T_s \pm \Delta$. This deviation $\Delta$ is the jitter. The task is still executed once per cycle, but its period is not constant and fluctuates around $T_s$. A constant latency only shifts the start of the task and does not cause jitter.

```{figure} /img/RT-Jitter.drawio.svg
:width: 100%

Effect of jitter on the sampling period
```

```{todo}
- Effect of jitter on control: discrete controllers assume a constant sampling period
```

## RTOS

A real-time operating system (RTOS) is an operating system with deterministic timing behavior. It manages several tasks on one CPU core and decides at any time which of them is executed. This decision is called scheduling.

**Cooperative or preemptive:** With cooperative scheduling, a task runs until it releases the CPU itself. A slow task therefore blocks all others. With preemptive scheduling, the RTOS can interrupt a running task and execute another one. The latency of an important task then does not depend on how long the other tasks run.

**Priority-based:** Every task has a priority, and the ready task with the highest priority is always executed. Tasks with the same priority usually take turns (round robin). The priorities are defined during design, for example with rate monotonic scheduling: the shorter the period of a task, the higher its priority.

```{figure} /img/RTOS-Scheduling.drawio.svg
:width: 100%

Cooperative scheduling compared to preemptive, priority-based scheduling
```

In the example, task A is triggered while task B is running. With cooperative scheduling, task A has to wait until task B has finished and misses its deadline. With preemptive, priority-based scheduling, task B is interrupted, task A meets its deadline, and task B continues afterwards.

Even a preemptive system cannot be interrupted at every moment, for example during a context switch or in a critical section. An RTOS keeps these sections very short and bounded. They are part of the latency.

An RTOS has a fixed time base, usually a periodic timer interrupt, the tick. On every tick, the RTOS checks whether a waiting task has become ready and whether another task has to be executed. Periodic tasks and timeouts are based on the tick, its period is therefore also their time resolution.

An RTOS also provides mechanisms for synchronization and communication between tasks:

- **Semaphore:** Signals an event, for example from an interrupt to a waiting task.
- **Mutex:** Protects a shared resource, so that only one task can access it at a time.
- **Queue:** Transfers data between tasks in a defined order.
- **Priority inversion:** A problem that can occur with a mutex. A high-priority task waits for a mutex that is held by a low-priority task. If a medium-priority task interrupts the low-priority task, the mutex is not released, and the high-priority task has to wait until the medium-priority task has finished.
- **Priority inheritance:** Covers this case. As soon as a high-priority task waits for the mutex, the task holding it inherits the higher priority until it releases the mutex. The medium-priority task can then no longer interrupt it.

Typical examples are:

- **FreeRTOS:** Small kernel for microcontrollers with scheduling, synchronization and communication between tasks.
- **Zephyr:** RTOS for microcontrollers that also includes drivers, a network stack and a hardware description with devicetree.
- **NuttX:** RTOS for microcontrollers with a POSIX interface, so that applications are programmed similarly to Linux.
- **Embedded Linux:** Not an RTOS by default, but can be extended for real-time applications, for example with PREEMPT_RT. This is described in the next section.

## Embedded Linux

```{todo}
- Linux as general purpose OS and why it is not real-time capable by default
- PREEMPT_RT: what it changes, mainline since 6.12
- Core isolation: one CPU core exclusively for the real-time task
- Limit: L2 cache and memory bus stay shared
```

```{figure} /img/Linux-PREEMPT-RT.drawio.svg
:width: 100%

Latency with and without a preemptible kernel
```

```{figure} /img/Linux-Core-Isolation.drawio.svg
:width: 100%

Core isolation on the Raspberry Pi 4 with shared L2 cache
```

## Cache and Tightly Coupled Memory

```{todo}
- Memory hierarchy: L1, shared L2, DRAM
- Cache misses make the execution time variable → jitter
- TCM: fixed access time, no misses
```

```{figure} /img/Memory-Hierarchy.drawio.svg
:width: 100%

Memory hierarchy of the Cortex-A72 and the Cortex-R5F
```

## Safety

```{todo}
- Freedom from interference
- Watchdog and safe state (e.g. torque off)
- Complexity of Linux vs. RTOS
```

```{figure} /img/Safety-Watchdog.drawio.svg
:width: 100%

Fault detection and transition to the safe state
```
