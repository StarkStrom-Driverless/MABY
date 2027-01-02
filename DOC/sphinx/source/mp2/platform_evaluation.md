# Platform Evaluation

The evaluation answers which platform runs the MABY stack with a constant cycle. All values were measured with the MABY stack itself in endurance runs, not with a synthetic benchmark.

## Setup

### Measured Systems

Three systems run the same MABY stack with the same cycle time of 2 ms. The two Linux images are built with Yocto from `REALTIME/BSP/rpi4/yocto`. They use the same kernel version, timer settings and isolation options and differ in the preemption model.

```{table} Measured systems
| | Linux | PREEMPT_RT | AM263P4 |
|---|---|---|---|
| Hardware | Raspberry Pi 4 | Raspberry Pi 4 | TI AM263P4 |
| CPU | 4x Cortex-A72 | 4x Cortex-A72 | 4x Cortex-R5F |
| Clock | 1.8 GHz | 1.8 GHz | 400 MHz |
| L1 cache per core (code / data) | 48 KB / 32 KB | 48 KB / 32 KB | 16 KB / 16 KB |
| L2 cache | 1 MB, shared | 1 MB, shared | None |
| TCM | None | None | 256 KB per cluster of two cores |
| Main memory | 2 GB DRAM | 2 GB DRAM | 3 MB on-chip RAM |
| OS | Linux 6.12 | Linux 6.12 | FreeRTOS |
| Preemption | `PREEMPT` | `PREEMPT_RT` | RTOS kernel |
```

The CPUs are different. Absolute execution times are therefore only comparable between the two Linux systems, while jitter and the margin to the deadline can be compared across all three.

```{figure} /img/Eval-Systems.drawio.svg
:width: 100%

Measured systems with the same MABY stack
```

### Core Isolation

Both Linux systems use the same core isolation. Cores 2 and 3 are isolated with the following kernel options:

- `isolcpus`: Linux does not schedule other programs on the isolated cores.
- `irqaffinity`: Interrupts are handled by cores 0 and 1.
- `nohz_full` and `rcu_nocbs`: The timer tick and deferred work of the kernel are reduced on the isolated cores.

On both Linux systems, every load is measured in two variants to show the effect of the isolation:

- **With taskset**: The MABY stack is started on the isolated core 3 with `taskset -c 3`.
- **Without taskset**: The MABY stack is started normally. Linux then schedules it on cores 0 and 1, together with the load, the interrupts and all other programs.

On the AM263P4, the model runs alone on its own core.

### Load Scenarios

On the Raspberry Pi 4, three scenarios, each with and without `taskset`, show how load affects the real-time behavior: Idle without load, memrate 1 and memrate 2. The load is generated with `stress-ng --memrate N` and the default buffer size of 256 MB, where `N` is the number of workers. How this load works is described in [Cache Measurement](#cache-measurement). It simulates in a short time the unpredictable load that other processes can cause on a Linux system at any time.

Only the MABY software runs on the AM263P4, so no other programs can disturb the model. However, the cores share the on-chip RAM and can influence each other through it. Two scenarios are therefore measured: Idle without traffic, and CAN/ETH traffic. In the second scenario, lwIP has to process a lot of Ethernet traffic and about 320 CAN messages per second are received and decoded.

The load scenarios are not identical on all platforms. The CAN and Ethernet tasks were also running on the Raspberry Pi 4, but without traffic. In addition, `memrate` only simulates memory load and not every possible disturbance on Linux.

## Measurement Method

`maby_perf_mon` takes a time stamp when the timer has fired, when the model task starts, after the model step and after CAN and Ethernet have been notified. Four values are derived from them:

```{table} Derived values
| Value | Meaning |
|---|---|
| MCI | Cycle interval, time between two starts of the model task |
| MTJ | Timer-to-task latency, from the timer time stamp to the start of the model task |
| MET | Model execution time, from the start of the model task to the end of the model step |
| XET | Total execution time, from the start of the model task to the notification of CAN and Ethernet |
```

On Linux the timer time stamp is taken in the timer thread after it has woken up, on the AM263P4 in the timer interrupt. A late wake-up of the timer thread is therefore not part of MTJ on Linux and only visible in MCI. For this reason, MTJ is only shown for the AM263P4, and the platforms are compared by MCI.

`maby_pmu` counts the L1 and L2 cache misses, instructions and CPU cycles of every model cycle, with `perf_event_open` on Linux and with the PMU of the Cortex-R5F on the AM263P4. The AM263P4 has no L2 cache, so there are no L2 cache misses to count.

There is one run per configuration. Each run takes about 10 minutes, which is about 300,000 cycles. The first 100 cycles are not counted. Every value is stored as a histogram together with its exact minimum and maximum.

```{figure} /img/Eval-Timestamps.drawio.svg
:width: 100%

Time stamps and derived values
```

## Results

The results are first shown for every platform on its own and then compared. The y-axis of the figures shows the number of model cycles per histogram bin. The bins are 1 µs wide near the center and up to 100 µs wide further out. The x-axes are adapted to the measured range and differ between the platforms.

### Standard Linux

```{figure} /img/Eval-Linux-Time.svg
:width: 85%

Standard Linux with Idle, memrate 1 and memrate 2, with and without taskset: cycle interval and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### PREEMPT_RT

```{figure} /img/Eval-PREEMPT-RT-Time.svg
:width: 85%

PREEMPT_RT with Idle, memrate 1 and memrate 2, with and without taskset: cycle interval and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### AM263P4

Without traffic, all cycle intervals are between 1,996 µs and 2,005 µs. The timer-to-task latency is at most 10 µs and the total execution time at most 15 µs.

With CAN and Ethernet traffic, the medians do not change and only the maximum values increase slightly. All cycle intervals are between 1,993 µs and 2,008 µs, the timer-to-task latency is at most 13 µs and the total execution time at most 19 µs.

The program code of the model core is located in the TCM, so there are no L1 I-cache misses.

```{figure} /img/Eval-AM263P4-Time.svg
:width: 85%

AM263P4 with Idle and CAN/ETH traffic: cycle interval, latency and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### Cache Misses

```{figure} /img/Eval-All-Cache.svg
:width: 100%

L1 and L2 cache misses per model cycle, median and maximum for all platforms and loads
```

The absolute counts of the cache misses are not directly comparable between the two CPUs. For all platforms, the medians are the upper limits of the histogram bins.

## Conclusion

### Cyclic Performance

**Standard Linux** gets clearly worse with increasing memory load. This applies to the cycle interval as well as to the model execution time and the total execution time. In addition, one cycle interval was several milliseconds long in three of the six runs, both with and without `taskset`. Binding the program to one core brings no clear advantage. With memrate 2, even more cycles are within ±10 µs of the cycle time without `taskset` (75.5 %) than with it (45.6 %).

**PREEMPT_RT** also gets worse with increasing memory load. The outliers are the decisive point, and they stay limited: even under load, there is no outlier of several milliseconds. In all six runs, the cycle interval deviates by at most 252 µs from the cycle time. `taskset` brings no clear advantage here either.

**AM263P4** is the better choice if a very constant cycle is required and the higher computing power of the Raspberry Pi 4 is not needed. Its jitter is much smaller: even with a lot of CAN and Ethernet traffic, the cycle interval is between 1,993 µs and 2,008 µs. It deviates by at most 8 µs from the cycle time, compared to up to 252 µs on PREEMPT_RT.

### Cache Performance

Without `taskset`, the maximum number of L1 cache misses is clearly higher under memory load. On Standard Linux, it increases from at most 1,117 to 5,315 misses in the I-cache and from at most 357 to 1,166 misses in the D-cache. On PREEMPT_RT, the effect is also visible, but smaller: from at most 986 to 1,982 misses in the I-cache and from at most 360 to 853 misses in the D-cache. The maximum values of the L2 cache show no clear effect of `taskset`.
