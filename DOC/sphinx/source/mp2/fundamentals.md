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

Linux is a general-purpose operating system. It is designed for high throughput and a fair distribution of the CPU time, so that the system as a whole feels fast for the user.

The problem for real-time applications is the kernel itself. While it is working, it cannot be interrupted in many places:

- **Spinlocks:** As long as the kernel holds a spinlock, no other task can be scheduled on this CPU core.
- **Interrupt handlers:** They always run before the real-time task, regardless of its priority.
- **Softirqs:** Deferred work of interrupts, for example of the network stack. It often runs directly after the interrupt handler and also delays the real-time task.

The latency therefore depends on what the kernel is doing at the moment of the trigger. Even a program with low priority can delay the most important task if the kernel is currently working for this program. There is no fixed upper bound for the latency, so standard Linux is not real-time capable.

### PREEMPT_RT

PREEMPT_RT makes the kernel preemptible except for a few short sections, for example in the scheduler and at the entry of an interrupt. It has been part of the official Linux kernel since version 6.12. The main changes are:

- Most spinlocks become mutexes with priority inheritance.
- Most interrupt handlers and softirqs run in threads with a priority. The real-time task can therefore have a higher priority than, for example, the network.

```{figure} /img/Linux-PREEMPT-RT.drawio.svg
:width: 100%

Latency with and without a preemptible kernel
```

The latency then hardly depends on what was running before the trigger. The throughput is usually slightly lower, but the worst-case latency is much shorter and can be estimated. This upper bound is determined by measurements and is not formally proven.

### Optimization

**Core isolation:** One CPU core is reserved for the real-time program, and Linux does not schedule other programs on it. Interrupts have to be moved to the other cores as well. If the program is small enough, it stays in the L1 cache of this core. The L2 cache and the memory bus are still shared with the other cores.

```{figure} /img/Linux-Core-Isolation.drawio.svg
:width: 100%

Core isolation on the Raspberry Pi 4 with shared L2 cache
```

**Cache partitioning:** If the hardware supports it, a part of the L2 cache can be assigned to one core. The L2 cache is much larger than the L1 cache, so the complete application often fits into it. Other cores can then no longer evict its data, which makes the execution time more constant. The Raspberry Pi 4 does not support this in hardware.

**Dual kernel:** A small real-time kernel is placed in front of the Linux kernel and receives the interrupts first. It starts the real-time task without waiting for the Linux kernel, and Linux only continues when the real-time part is idle. This shortens the latency, but not the execution time of the task. An example is Xenomai.

```{figure} /img/Linux-Dual-Kernel.drawio.svg
:width: 100%

Dual-kernel approach with a real-time kernel in front of Linux
```

## Cache and Tightly Coupled Memory

### Cache

A cache is a small and fast memory between the CPU core and the main memory. Every access of the program goes through the cache first. If the data is already there, this is a hit and the access is fast. If not, this is a miss, and the data has to be loaded from the slower main memory. Data is always loaded as a complete cache line.

The number of cache lines results from the cache size and the line size. A cache with 64 KB and 32 bytes per line has 2048 lines. A main memory with 32 MB is 512 times larger than this cache, so in the simplest case 512 memory blocks share the same cache line and evict each other.

```{figure} /img/Cache-Mapping.drawio.svg
:width: 100%

Several blocks of the main memory share the same cache line
```

Most caches therefore provide several places for each block, for example two or four (set-associative cache). This reduces the evictions, but does not prevent them.

For a real-time system, this means that the execution time depends on what is currently in the cache. The same model can take different amounts of time in two cycles.

### Normal Cache Layout

A processor usually has several memory levels. The larger a level is, the slower it is:

- **L1 cache:** Very fast and small. Every core has its own L1 cache.
- **L2 cache:** Larger and slower. It is usually shared by several cores, so that they can evict each other's data. With cache partitioning, a part of it can be assigned to one core.
- **DRAM:** The main memory, which is large and the slowest level.

```{figure} /img/Memory-Hierarchy.drawio.svg
:width: 100%

Memory hierarchy of the Cortex-A72 and the Cortex-R5F
```

### Tightly Coupled Memory

Some ARM cores, for example the Cortex-R5F, also have a tightly coupled memory (TCM). It is a fast memory directly at the core with its own fixed address range. It is not cached, so there are no misses and no evictions, and the access time is always the same.

The TCM is often larger than the L1 cache, but much smaller than a DRAM. The developer defines which code and data are placed in it, usually the time-critical parts. On the MABY, the code of the model is located in the TCM.

### Cache Measurement

The influence of the cache can be examined by putting a load on the memory system while the real-time task is running. A common tool for this on Linux is `stress-ng`. It contains many load generators, each of which puts a load on a certain part of the system, for example the CPU or the memory.

The load generator `memrate` is used for the memory. `stress-ng --memrate N` starts `N` workers. Every worker continuously reads and writes its own buffer as fast as possible, by default with a size of 256 MB. This has two effects:

- The buffer is much larger than the L2 cache, for example 1 MB on the Raspberry Pi 4. The workers therefore continuously evict the content of the shared L2 cache, including the data of the real-time task.
- The workers read from and write to the DRAM all the time and thereby occupy the memory bus.

A miss in the L1 cache of the real-time task then takes longer, because the data has to be loaded from the DRAM more often and the memory bus is busy. Core isolation does not prevent this, since the L2 cache and the memory bus are shared by all cores.
