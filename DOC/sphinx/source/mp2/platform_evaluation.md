# Platform Evaluation

```{todo}
- Goal: which platform runs the MABY stack with a constant cycle and small timer-to-task jitter
- All measurements with the MABY stack, no synthetic benchmarks
```

## Setup

### Measured Systems

```{todo}
- Table with hardware, kernel/OS, memory system and isolation of the three systems
  - Raspberry Pi 4 (Cortex-A72, shared 1 MB L2): Linux standard kernel 6.12 as reference
  - Raspberry Pi 4: Linux PREEMPT_RT 6.12
  - TI AM263P4 (Cortex-R5F, TCM): FreeRTOS
- Same MABY stack, same Simulink model and same cycle time (2 ms) on all systems
- Linux images built with Yocto from `LINUX_RT`, cyclic task on isolated core 2
- Limit: different CPUs, absolute execution times are not comparable, jitter and margin to the deadline are
```

```{figure} /DOC/sphinx/img/Eval-Systems.drawio.svg
:width: 100%

Measured systems with the same MABY stack
```

### Load Scenarios

```{todo}
- Memory load with `stress-ng --memrate N`, levels 0–3, on the non-isolated cores
- Why memory load: stresses the shared L2 cache and the memory bus
- CAN and Ethernet traffic as in the vehicle
```

## Measurement Method

```{todo}
- Time stamps with `maby_perf_mon`: timer expiry, task start, model start/end, outputs written
- Derived values: timer-to-task latency, cycle period, execution time, overruns
- Cache counters: `perf` on Linux, PMU of the R5F on FreeRTOS, L2 refills only on the Pi 4, normalized per cycle
- Run duration, number of cycles and repetitions
- Maximum and 99.99 % percentile as worst case over all repetitions, average as mean
- Evaluation with `LINUX_RT/bench/evaluate.py`
```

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

The cache misses show the same picture. The program code of the model core is located in the TCM, so the AM263P4 has no L1 I-cache misses. The absolute counts of the two CPUs are not directly comparable.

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

```{todo}
- One histogram per system, one line per load level, logarithmic count axis
- Table: average, 99.99 % percentile and maximum per system and load level
```

### Execution Time and Deadline

```{todo}
- Execution time of the model per system and load level
- Margin to the 2 ms deadline, overruns
```

### Influence of Cache Misses

```{todo}
- One plot: maximum latency and execution time over L2 refills per cycle (Pi 4)
- Core isolation protects CPU time, not the shared L2 cache
- No hardware cache partitioning on the Cortex-A72 → misses caused by other cores cannot be prevented
- Correlation is not causation: memory load also increases bus contention
```

## Conclusion

```{todo}
- Comparison Linux / PREEMPT_RT / FreeRTOS
- Scheduling is only one part of real-time capability, the memory system is the other
- Consequence for the MABY architecture
```
