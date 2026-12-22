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

Without load the two kernels are still similar. 95.0 % of the cycle intervals on standard Linux and 93.1 % on PREEMPT_RT are within ±10 µs of the 2 ms period. Under high load the spread grows clearly, and on PREEMPT_RT only 70.3 % of the intervals stay within ±10 µs.

```{todo}
- Add standard Linux with `stress-ng --memrate 2` to both figures and compare it with PREEMPT_RT
```

```{figure} /DOC/sphinx/img/Eval-Memrate2-Time.svg
:width: 100%

Idle and high load (memrate 2): cycle interval, latency and execution times, logarithmic count axis
```

The load also makes each model cycle more expensive. On PREEMPT_RT the model task executes about the same number of instructions in the median, but needs about 3.2 times as many CPU cycles.

```{figure} /DOC/sphinx/img/Eval-Memrate2-PMU.svg
:width: 100%

Idle and high load (memrate 2): PMU counters per model cycle, logarithmic count axis
```

```{raw} latex
\clearpage
```

### Step 2: Normal Load and AM263P4

The second step looks at the load that is expected in a normal system and adds the AM263P4. `stress-ng --memrate 1` represents this load on the Raspberry Pi 4. The AM263P4 runs the MABY stack without an additional load generator.

Under this load PREEMPT_RT keeps the cycle better than standard Linux: 88.0 % of the intervals are within ±10 µs, compared to 80.0 %. Both still have intervals of 2,099 µs or more. The AM263P4 has much lower upper bounds. Its longest cycle interval is 2,004 µs, and its total execution time stays below 20 µs, compared to up to 59 µs on standard Linux and up to 79 µs on PREEMPT_RT.

```{figure} /DOC/sphinx/img/Eval-Memrate1-Time.svg
:width: 100%

Normal load (memrate 1) and AM263P4: cycle interval, latency and execution times, logarithmic count axis
```

The PMU counters show the same picture. The program code of the model core is located in the TCM, so the AM263P4 has no L1 I-cache misses, and its CPU cycles per model cycle stay in a narrow range. The absolute counts of the two CPUs are not directly comparable.

```{figure} /DOC/sphinx/img/Eval-Memrate1-PMU.svg
:width: 100%

Normal load (memrate 1) and AM263P4: PMU counters per model cycle, logarithmic count axis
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
