# Platform Evaluation

The evaluation answers which platform runs the MABY stack with a constant cycle and a small timer-to-task jitter. All values were measured with the MABY stack itself in endurance runs, not with a synthetic benchmark.

## Setup

### Measured Systems

Three systems run the same MABY stack with the same cycle time of 2 ms. The two Linux images are built with Yocto from `REALTIME/BSP/rpi4/yocto`. They use the same kernel version, timer settings and isolation options and differ in the preemption model.

```{table} Measured systems
| | Linux | PREEMPT_RT | AM263P4 |
|---|---|---|---|
| Hardware | Raspberry Pi 4 | Raspberry Pi 4 | TI AM263P4 |
| CPU | 4x Cortex-A72 | 4x Cortex-A72 | Cortex-R5F |
| OS | Linux 6.12 | Linux 6.12 | FreeRTOS |
| Preemption | `PREEMPT` | `PREEMPT_RT` | RTOS kernel |
| Memory | L1 per core, shared L2, DRAM | L1 per core, shared L2, DRAM | Model code in TCM, L1 |
| Isolated cores | 2 and 3 | 2 and 3 | One core for the model |
```

The CPUs are different. Absolute execution times are therefore only comparable between the two Linux systems, while jitter and the margin to the deadline can be compared across all three.

```{todo}
- `maby` sets no CPU affinity, so without `taskset` it runs on cores 0 and 1 together with the load and not on the isolated cores. Confirm how the runs were started
```

```{figure} /DOC/sphinx/img/Eval-Systems.drawio.svg
:width: 100%

Measured systems with the same MABY stack
```

### Load Scenarios

On the Raspberry Pi 4 the load is generated with `stress-ng --memrate N`, where `N` is the number of workers. The workers read and write memory continuously and so stress the shared L2 cache and the memory bus, which core isolation does not separate. Three levels were measured: Idle without load, memrate 1 and memrate 2. The AM263P4 was measured without an additional load.

```{todo}
- CAN and Ethernet traffic during the runs
```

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

There is one run per configuration. Each run takes about 10 minutes, which is about 300,000 cycles on Linux and 308,774 cycles on the AM263P4. The first 100 cycles are not counted. Every value is stored as a histogram together with its exact minimum and maximum. The figures are generated with `DOC/sphinx/eval/plot_maby.py`.

```{figure} /DOC/sphinx/img/Eval-Timestamps.drawio.svg
:width: 100%

Time stamps and derived values
```

## Results

### Step 1: Standard Linux or PREEMPT_RT

The first question is whether PREEMPT_RT is worth using instead of standard Linux. Both kernels run the same MABY stack on the Raspberry Pi 4, once without load (Idle) and once under high memory load with `stress-ng --memrate 2`. Each run takes 10 minutes.

Without load PREEMPT_RT keeps every cycle interval between 1,969 µs and 2,039 µs. On standard Linux the interval ranges from 1,729 µs to 2,273 µs.

Under high load both kernels spread more: 70.7 % of the intervals on standard Linux and 76.3 % on PREEMPT_RT stay within ±10 µs of the 2 ms period. The main difference is in the outliers. The longest interval is 5,911 µs on standard Linux, which is almost three periods, but only 2,142 µs on PREEMPT_RT. The maximum timer-to-task latency is 436 µs compared to 125 µs, and the maximum total execution time is 339 µs compared to 83 µs. Under load PREEMPT_RT does not compute faster in the median, but it limits the worst case. This is the reason to use it for the MABY stack.

```{todo}
- Repeat standard Linux Idle with the CPU governor `performance`: the run needs about as many CPU cycles as PREEMPT_RT Idle but about twice the time, so the CPU clock was probably lower
```

```{raw} latex
\clearpage
```

```{figure} /DOC/sphinx/img/Eval-Memrate2-Time.svg
:width: 85%

Idle and high load (memrate 2): cycle interval, latency and execution times with minimum and maximum. The y-axis shows the number of model cycles per histogram bin. The bins are 1 µs wide near the center and up to 100 µs wide further out
```

```{table} Idle and high load (memrate 2): L1 cache misses per model cycle
| System | I-cache min | I-cache max | D-cache min | D-cache max |
|---|---:|---:|---:|---:|
| Linux, Idle | 582 | 5,977 | 146 | 1,397 |
| PREEMPT_RT, Idle | 671 | 1,551 | 198 | 598 |
| Linux, memrate 2 | 549 | 5,275 | 125 | 1,182 |
| PREEMPT_RT, memrate 2 | 664 | 1,977 | 189 | 889 |
```

```{raw} latex
\clearpage
```

### Step 2: Normal Load and AM263P4

The second step looks at the load that is expected in a normal system and adds the AM263P4. `stress-ng --memrate 1` represents this load on the Raspberry Pi 4. The AM263P4 runs the MABY stack without an additional load generator.

Under this load PREEMPT_RT again keeps the cycle better than standard Linux: 90.8 % of the intervals are within ±10 µs, compared to 81.3 %. The longest interval is 2,123 µs on PREEMPT_RT and 5,006 µs on standard Linux.

The AM263P4 is clearly the most predictable system. All of its cycle intervals are between 1,996 µs and 2,005 µs, the timer-to-task latency is at most 10 µs, and the total execution time is at most 15 µs, compared to 66 µs on standard Linux and 69 µs on PREEMPT_RT. In the median the model needs 8 µs on all three systems. The advantage of the AM263P4 is therefore not the computing speed, but the small spread.

```{figure} /DOC/sphinx/img/Eval-Memrate1-Time.svg
:width: 85%

Normal load (memrate 1) and AM263P4: cycle interval, latency and execution times with minimum and maximum. The y-axis shows the number of model cycles per histogram bin. The bins are 1 µs wide near the center and up to 100 µs wide further out
```

The program code of the model core is located in the TCM, so the AM263P4 has no L1 I-cache misses. The absolute counts of the two CPUs are not directly comparable.

```{table} Normal load (memrate 1) and AM263P4: L1 cache misses per model cycle
| System | I-cache min | I-cache max | D-cache min | D-cache max |
|---|---:|---:|---:|---:|
| Linux, memrate 1 | 563 | 1,681 | 169 | 724 |
| PREEMPT_RT, memrate 1 | 652 | 2,060 | 178 | 669 |
| AM263P4, FreeRTOS | 0 | 0 | 0 | 206 |
```

```{raw} latex
\clearpage
```

### Latency and Jitter

The following table summarizes both steps. 99.99 % of all cycles stay at or below the percentile, so about 30 cycles per run are above it.

```{table} Timer-to-task latency (MTJ) and deviation of the cycle interval (MCI) from 2,000 µs, all values in µs
| System | MTJ med. | MTJ 99.99 % | MTJ max | MCI med. | MCI 99.99 % | MCI max |
|---|---:|---:|---:|---:|---:|---:|
| Linux, Idle | 28 | 130 | 301 | 1 | 179 | 273 |
| Linux, memrate 1 | 43 | 108 | 1,182 | 2 | 199 | 3,006 |
| Linux, memrate 2 | 54 | 137 | 436 | 5 | 129 | 3,911 |
| PREEMPT_RT, Idle | 11 | 36 | 39 | 0 | 30 | 39 |
| PREEMPT_RT, memrate 1 | 34 | 87 | 97 | 2 | 93 | 123 |
| PREEMPT_RT, memrate 2 | 46 | 92 | 125 | 4 | 110 | 176 |
| AM263P4, FreeRTOS | 5 | 9 | 10 | 0 | 4 | 5 |
```

Median and percentile are read from the histograms. Where a bin is wider than 1 µs, its upper limit is given.

On standard Linux the maximum is far above the 99.99 % percentile, so the worst case consists of a few single events. On PREEMPT_RT and on the AM263P4 both values are close together. The load raises the median latency on both Linux kernels, but only standard Linux shows outliers in the range of milliseconds.

### Execution Time and Deadline

The margin is what is left of the 2 ms period after the maximum MTJ and the maximum XET. The two maxima do not have to occur in the same cycle, so this is a cautious estimate.

```{table} Execution times and margin to the deadline, all values in µs
| System | MET med. | MET 99.99 % | MET max | XET med. | XET 99.99 % | XET max | Margin |
|---|---:|---:|---:|---:|---:|---:|---:|
| Linux, Idle | 4 | 15 | 77 | 17 | 33 | 250 | 1,449 |
| Linux, memrate 1 | 8 | 35 | 46 | 23 | 58 | 66 | 752 |
| Linux, memrate 2 | 10 | 35 | 130 | 28 | 59 | 339 | 1,225 |
| PREEMPT_RT, Idle | 2 | 7 | 10 | 9 | 16 | 25 | 1,936 |
| PREEMPT_RT, memrate 1 | 8 | 35 | 43 | 26 | 58 | 69 | 1,834 |
| PREEMPT_RT, memrate 2 | 10 | 39 | 57 | 33 | 67 | 83 | 1,792 |
| AM263P4, FreeRTOS | 8 | 12 | 12 | 10 | 14 | 15 | 1,975 |
```

Measured from the timer time stamp, all systems finish well within the period. The execution time is not the critical part. Under load PREEMPT_RT is not faster than standard Linux, neither in the median nor in the 99.99 % percentile.

The margin does not contain a late wake-up of the timer thread. On standard Linux each of the two load runs has one interval that is more than one period too long, with 5,006 µs and 5,911 µs. In both cases the model task started more than 2 ms late, so this cycle missed its deadline. The runs on PREEMPT_RT and on the AM263P4 contain no such interval.

```{raw} latex
\clearpage
```

### Influence of Cache Misses

```{table} L1 cache misses, instructions and CPU cycles per model cycle, median
| System | I-cache misses | D-cache misses | Instructions | CPU cycles |
|---|---:|---:|---:|---:|
| Linux, Idle | 735 | 197 | 9,727 | 20,223 |
| Linux, memrate 1 | 791 | 237 | 9,727 | 56,831 |
| Linux, memrate 2 | 751 | 211 | 9,599 | 68,607 |
| PREEMPT_RT, Idle | 807 | 221 | 10,367 | 20,991 |
| PREEMPT_RT, memrate 1 | 799 | 215 | 10,367 | 60,415 |
| PREEMPT_RT, memrate 2 | 783 | 253 | 10,367 | 70,655 |
| AM263P4, FreeRTOS | 0 | 0 | 2,527 | 6,591 |
```

The values are the upper limits of the histogram bins.

On both Linux kernels the memory load hardly changes the number of instructions and L1 misses, but the median of the CPU cycles is about three times as high. The model cycle executes the same work and waits longer. This fits to L1 misses that take longer to serve while the load uses the shared L2 cache and the memory bus. The runs do not prove this, because L2 misses were not measured and the histograms do not show which values belong to the same cycle.

On the AM263P4 the model code is located in the TCM and causes no I-cache misses. 94 % of the cycles also have no D-cache miss, and the maximum is 206.

## Conclusion

- **Standard Linux** is fast enough on average, but does not limit the worst case. Under load single cycles started more than one period late.
- **PREEMPT_RT** does not compute faster under load, but keeps the deviation of the cycle interval at or below 176 µs in all runs. If the MABY stack runs on Linux, it should use PREEMPT_RT.
- **AM263P4 with FreeRTOS** is the most predictable system. The cycle interval deviates by at most 5 µs and the total execution time is at most 15 µs.

For functions with tight timing requirements the AM263P4 is the better choice. PREEMPT_RT is suitable when the function tolerates a jitter in the range of 200 µs. The CPU cycles under load also show that scheduling is only one part of real-time capability. The memory system is the other part, and PREEMPT_RT does not change it.

The results have the following limits:

- There is only one run of about 10 minutes per configuration. The measured maximum is not a guaranteed upper bound.
- The AM263P4 was measured without an additional load.
- The CPUs are different, so the execution times of the Raspberry Pi 4 and the AM263P4 are not directly comparable.
- Standard Linux Idle probably ran at a lower CPU clock than the other runs.
