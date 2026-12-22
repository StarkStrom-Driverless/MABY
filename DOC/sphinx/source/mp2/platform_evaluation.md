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
