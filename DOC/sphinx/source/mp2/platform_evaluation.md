# Platform Evaluation

The evaluation answers which platform runs the MABY stack with a constant cycle and a small timer-to-task jitter. All values were measured with the MABY stack itself in endurance runs, not with a synthetic benchmark.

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

The MABY stack is started on an isolated core with `taskset`. On the AM263P4, the model runs alone on its own core.

### Load Scenarios

On the Raspberry Pi 4, three scenarios show how load affects the real-time behavior: Idle without load, memrate 1 and memrate 2. The load is generated with `stress-ng --memrate N` and the default buffer size of 256 MB, where `N` is the number of workers. How this load works is described in [Cache Measurement](#cache-measurement). It simulates in a short time the unpredictable load that other processes can cause on a Linux system at any time.

No additional load is generated on the AM263P4. Only the MABY software runs there, so no other programs can disturb the model.

The CAN and Ethernet tasks were running in all measurements, but there was no traffic, because a comparable load is difficult to generate on all platforms.

This has two limits: `memrate` only simulates memory load and not every possible disturbance on Linux. On the AM263P4, the cores also share the on-chip RAM, so that they can influence each other, for example with a lot of CAN or Ethernet traffic. This was not measured.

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

On Linux the timer time stamp is taken in the timer thread after it has woken up, on the AM263P4 in the timer interrupt. A late wake-up of the timer thread is therefore not part of MTJ and only visible in MCI.

`maby_pmu` counts the L1 cache misses, instructions and CPU cycles of every model cycle, with `perf_event_open` on Linux and with the PMU of the Cortex-R5F on the AM263P4.

There is one run per configuration. Each run takes about 10 minutes, which is about 300,000 cycles on Linux and 308,774 cycles on the AM263P4. The first 100 cycles are not counted. Every value is stored as a histogram together with its exact minimum and maximum.

```{figure} /img/Eval-Timestamps.drawio.svg
:width: 100%

Time stamps and derived values
```

## Results

The results are first shown for every platform on its own and then compared. The y-axis of the figures shows the number of model cycles per histogram bin. The bins are 1 µs wide near the center and up to 100 µs wide further out. The x-axes are adapted to the measured range and differ between the platforms.

### Standard Linux

```{figure} /img/Eval-Linux-Time.svg
:width: 85%

Standard Linux with Idle, memrate 1 and memrate 2: cycle interval, latency and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### PREEMPT_RT

```{figure} /img/Eval-PREEMPT-RT-Time.svg
:width: 85%

PREEMPT_RT with Idle, memrate 1 and memrate 2: cycle interval, latency and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### AM263P4

The AM263P4 runs the MABY stack without an additional load, so there is only one measurement. All cycle intervals are between 1,996 µs and 2,005 µs. The timer-to-task latency is at most 10 µs and the total execution time at most 15 µs.

The program code of the model core is located in the TCM, so there are no L1 I-cache misses.

```{figure} /img/Eval-AM263P4-Time.svg
:width: 85%

AM263P4 with FreeRTOS: cycle interval, latency and execution times with minimum and maximum
```

```{raw} latex
\clearpage
```

### Cache Misses

```{figure} /img/Eval-All-Cache.svg
:width: 100%

L1 cache misses per model cycle, median and maximum of all platforms and loads
```

The absolute counts of the cache misses are not directly comparable between the two CPUs. For all platforms, the medians are the upper limits of the histogram bins.

## Conclusion

**Standard Linux** shows a relatively poor timing behavior with a large jitter around the cycle time of 2 ms. Even without load, the cycle interval varies between 1,729 µs and 2,273 µs. The higher the load, the less predictable the system becomes: the longest cycle interval increases from 2.3 ms without load to 5.0 ms with memrate 1 and 5.9 ms with memrate 2, which is almost three cycles.

**PREEMPT_RT** removes these large outliers. The longest cycle interval is 2.14 ms, even under high load. The latency is still relatively high with up to 125 µs, but the behavior is much more predictable. This is sufficient for many applications.

**AM263P4** is the better choice if a low latency is required and the higher computing power of the Raspberry Pi 4 is not needed. Its jitter is much smaller: the latency is at most 10 µs and the cycle interval deviates by at most 5 µs, compared to up to 176 µs on PREEMPT_RT.

The results have the following limits:

- There is only one run of about 10 minutes per configuration. The measured maximum is not a guaranteed upper bound.
- The AM263P4 was measured without an additional load.
- There was no CAN or Ethernet traffic during the measurements.
- The CPUs are different, so the execution times of the Raspberry Pi 4 and the AM263P4 are not directly comparable.
- Standard Linux Idle probably ran at a lower CPU clock than the other runs.
