# Benchmark results

Latency: cyclictest (Linux, PREEMPT_RT) and Xenomai latency. The two
tools are not directly comparable: latency subtracts a calibrated offset.
Cache counters: perf, measured CPU only, whole measurement.
Repetitions: worst case for maximum and 99.99 %, mean otherwise.

## Maximum latency [µs]

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 42.0 | 127.0 | 10252.0 | 9727.0 |
| PREEMPT_RT | 18.0 | 59.0 | 124.0 | 106.0 |
| Xenomai | 4.3 | 10.7 | 22.8 | 27.1 |

## 99.99 % latency [µs]

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 28 | 82 | 132 | 132 |
| PREEMPT_RT | 10 | 36 | 63 | 66 |
| Xenomai | 3 | 8 | 11 | 12 |

## Average latency [µs]

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 19.1 | 23.2 | 55.5 | 47.9 |
| PREEMPT_RT | 6.0 | 15.0 | 31.5 | 30.2 |
| Xenomai | 1.5 | 2.1 | 3.5 | 4.2 |

## L2 refills per wake-up

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 0.0951 | 324 | 512 | 468 |
| PREEMPT_RT | 0.0562 | 193 | 300 | 288 |
| Xenomai | 0.007 | 19.7 | 28 | 48.5 |

## L2 miss rate [%]

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 0.00783 | 28.7 | 49.1 | 44.3 |
| PREEMPT_RT | 0.00716 | 25.1 | 41.1 | 38.1 |
| Xenomai | 0.00459 | 17.7 | 27.6 | 25.3 |

## L1D miss rate [%]

| Configuration | memrate 0 | memrate 1 | memrate 2 | memrate 3 |
|---|---|---|---|---|
| Linux | 2.43 | 2.59 | 2.41 | 2.47 |
| PREEMPT_RT | 3.19 | 3.08 | 2.93 | 3.13 |
| Xenomai | 1.6 | 0.906 | 0.619 | 1.82 |
