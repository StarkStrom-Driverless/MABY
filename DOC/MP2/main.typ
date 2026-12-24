// Master Project 2 – Real-time behavior of cyclic control applications
#set document(title: "Real-Time Behavior of Cyclic Control Applications: Linux, PREEMPT_RT, Xenomai and the AM263P4 Microcontroller", author: "Maximilian Hoffmann")
#set page(paper: "a4", margin: (x: 2.5cm, y: 2.5cm), numbering: "1")
#set text(lang: "en", size: 11pt)
#set par(justify: true, leading: 0.65em)
#show table: set par(justify: false)
#set heading(numbering: "1.1")
#show heading.where(level: 1): it => { v(1em); it; v(0.5em) }

// Experiment 1 tables, generated from the raw values in results/exp1.csv:
// python3 DOC/sphinx/eval/evaluate.py --csv DOC/MP2/results/exp1.csv -o DOC/MP2/results
#import "results/results_tables.typ": *

#let todo(body) = text(fill: rgb("#b45309"))[#box(stroke: 0.5pt + rgb("#b45309"), inset: 3pt, radius: 2pt)[*TODO:* #body]]

// ---------------------------------------------------------------- Title
#align(center)[
  #text(size: 17pt, weight: "bold")[Real-Time Behavior of Cyclic Control Applications:\ Linux, PREEMPT_RT, Xenomai and the AM263P4 Microcontroller]
  #v(0.6em)
  Maximilian Hoffmann · Master Project 2 · #datetime.today().display("[year]-[month]-[day]")
]

#v(1em)
#block(inset: 10pt, stroke: 0.5pt + luma(150), radius: 3pt)[
  *Abstract.* #todo[150–200 words: problem, method, main result, conclusion. Write last.]
]

#outline(indent: auto)
#pagebreak()

// ---------------------------------------------------------------- 1
= Introduction

== Project Context
#todo[We develop a Vehicle Control Unit (VCU) for the MABY vehicle, together with #todo[partner project]. The control software is a Simulink model, compiled with Embedded Coder and run cyclically on the target. Short description of the overall project and the role of this work.]

== Goal of This Work
#todo[The target platform for the VCU is the TI AM263P4. This work makes the reasoning behind that choice explicit: which real-time requirements a VCU has, which platform classes can meet them, and how a general-purpose processor with Linux, PREEMPT_RT and Xenomai compares with a microcontroller running FreeRTOS.]

*Research question:* Which of the platforms Linux (standard and PREEMPT_RT), Xenomai and FreeRTOS on a microcontroller meet the timing requirements of a cyclic VCU control application, and which other requirements decide the platform choice?

#table(
  columns: (auto, 1fr),
  stroke: 0.5pt + luma(180),
  [*H1*], [PREEMPT_RT reduces the maximum wake-up latency compared to standard Linux, in particular under memory load.],
  [*H2*], [Xenomai reduces the maximum wake-up latency further compared to PREEMPT_RT.],
  [*H3*], [Memory load on other cores increases the latency even on an isolated core, because the cores share the L2 cache and the memory bus.],
  [*H4*], [On the AM263P4, placing code and data in TCM reduces jitter and execution time compared to OCRAM.],
)
#todo[Quantify the hypotheses once pilot measurements are available.]

== Structure of the Paper
#todo[One paragraph, once the outline is fixed.]

// ---------------------------------------------------------------- 2
= Technical Background: The Vehicle Control Unit

== Tasks of a VCU
#todo[What a VCU does: torque request, sensor fusion, state machine, safety functions, communication with inverters, BMS and other ECUs over CAN.]

== Why a VCU Is a Real-Time System
#todo[Control loops need a fixed sample period. Late or irregular execution degrades the control quality or violates safety reaction times. Jitter is therefore a quality criterion, not only the average computing power.]

== Requirements
The following requirements lead to the platform question. The timing requirements are examined with measurements in this work, the others are taken from the system design.

#table(
  columns: (auto, 1fr, auto),
  stroke: 0.5pt + luma(180),
  [*ID*], [*Requirement*], [*Value*],
  [R1], [Cycle time of the control model], [#todo[e.g. 1 ms]],
  [R2], [Maximum jitter of the cycle start], [#todo[e.g. ≤ 5 % of R1]],
  [R3], [Execution time of the model within one cycle], [#todo[< R1]],
  [R4], [Number of CAN / CAN FD buses], [#todo[n]],
  [R5], [Further interfaces (Ethernet, ADC, PWM, digital IO)], [#todo[list]],
  [R6], [Cost and availability], [#todo[]],
  [R7], [Functional safety support (e.g. lockstep cores)], [#todo[optional]],
)

// ---------------------------------------------------------------- 3
= Real-Time Technology

== Real-Time Terms and Jitter
#todo[Hard and soft real time, latency, jitter, WCET, deadline. Percentiles and maximum as figures of merit.]

== Causes of Jitter
#todo[Scheduling and preemption, interrupts and their handling, caches and the memory hierarchy, resources shared between cores (L2 cache, memory bus), frequency scaling and thermal throttling, system management interrupts.]

== Caches and the Memory Hierarchy
#todo[Cache levels, hit and miss, eviction by other tasks and cores. The Raspberry Pi 4 (Cortex-A72) has a 1 MB L2 cache shared by all four cores and no cache partitioning.]

== Real-Time Operating Systems
#todo[What a real-time operating system is and why a general-purpose operating system is not one. Overview of the three systems below.]

=== Linux with PREEMPT_RT
#todo[Fully preemptible kernel, threaded interrupts, sleeping spinlocks. Mainline since kernel 6.12. CPU isolation (`isolcpus`, `nohz_full`, `rcu_nocbs`).]

=== Xenomai
#todo[Dual-kernel approach: the Cobalt core runs next to Linux and handles real-time tasks first, via the Dovetail interrupt pipeline. Real-time tasks fall back to Linux (mode switch) when they call regular Linux services. Hardware support depends on a Dovetail port for the SoC.]

=== FreeRTOS on a Microcontroller
#todo[Small preemptive kernel, no MMU and no virtual memory, deterministic interrupt handling. Cortex-R5F on the AM263P4.]

== Tightly Coupled Memory on the AM263P4
#todo[Memory hierarchy of the AM263P4: flash, OCRAM, TCM. TCM is accessed in a single cycle without a cache, so its access time does not depend on what ran before.]

// ---------------------------------------------------------------- 4
= Measurement Methodology

== What Is Measured?

The task is woken up cyclically by a timer with the nominal period $T_"nom"$. In every cycle $k$, the start time $t_k$ and the end time $e_k$ of the task are recorded. Figure 1 shows the quantities derived from them.

#let tl-T = 110pt
#let tl-ox = 20pt
#let tl-off = (6pt, 16pt, 4pt, 18pt)
#let tl-nom(k) = tl-ox + k * tl-T
#let tl-start(k) = tl-ox + k * tl-T + tl-off.at(k)
#let accent = rgb("#2563eb")
#let warn = rgb("#b45309")

#figure(
  box(width: 100%, height: 175pt, {
    set text(size: 8.5pt)
    // Nominal grid (dashed)
    for k in range(4) {
      place(dx: tl-nom(k), dy: 10pt, line(angle: 90deg, length: 160pt, stroke: (paint: luma(150), thickness: 0.6pt, dash: "dashed")))
    }
    // Time axis
    place(dx: 8pt, dy: 106pt, line(length: 3 * tl-T + 80pt, stroke: 0.8pt + luma(60)))
    place(dx: 3 * tl-T + 90pt, dy: 100pt, [$t$])
    // Execution blocks and start times
    for k in range(4) {
      place(dx: tl-start(k), dy: 78pt, rect(width: 36pt, height: 28pt, fill: accent.lighten(75%), stroke: 0.7pt + accent))
      place(dx: tl-start(k) - 3pt, dy: 109pt, [$t_#k$])
    }
    // T_nom
    place(dx: tl-nom(0), dy: 18pt, line(length: tl-T, stroke: 0.8pt))
    place(dx: tl-nom(0), dy: 2pt, box(width: tl-T, align(center, $T_"nom"$)))
    // C_k
    place(dx: tl-start(1), dy: 66pt, line(length: 36pt, stroke: 0.8pt + accent))
    place(dx: tl-start(1) - 10pt, dy: 47pt, text(fill: accent)[$C_k = e_k - t_k$])
    // T_k
    place(dx: tl-start(1), dy: 128pt, line(length: tl-start(2) - tl-start(1), stroke: 0.8pt + warn))
    place(dx: tl-start(1), dy: 131pt, box(width: tl-start(2) - tl-start(1), align(center, text(fill: warn)[$T_k = t_(k+1) - t_k$])))
    // L_k
    place(dx: tl-nom(3), dy: 156pt, line(length: tl-off.at(3), stroke: 1.2pt + warn))
    place(dx: tl-start(3) + 6pt, dy: 150pt, text(fill: warn)[$L_k = t_k - k T_"nom"$])
  }),
  caption: [Measured quantities per cycle. Dashed: nominal grid. Blue: execution of the task. $t_k$: start time, $e_k$: end time, all timestamps taken from a hardware timer.],
)

#table(
  columns: (auto, 1fr, auto),
  stroke: 0.5pt + luma(180),
  [*Quantity*], [*Definition*], [*Unit*],
  [Wake-up latency $L_k$], [$t_k - k T_"nom"$ (deviation from the nominal grid)], [µs],
  [Cycle time $T_k$], [$t_(k+1) - t_k$], [µs],
  [Jitter $J_k$], [$T_k - T_"nom"$], [µs],
  [Execution time $C_k$], [$e_k - t_k$], [µs],
)

The main figures of merit are the maximum, the percentiles (99 % and 99.99 %) and the distribution (histogram). Mean values are given only as a supplement.

== Test Platforms and Configurations

#table(
  columns: (auto, auto, 1fr),
  stroke: 0.5pt + luma(180),
  [*ID*], [*Platform*], [*Configuration*],
  [K1], [Raspberry Pi 4], [Standard Linux 6.12 (`CONFIG_PREEMPT`)],
  [K2], [Raspberry Pi 4], [Linux 6.12 with PREEMPT_RT],
  [K3], [Raspberry Pi 4], [Xenomai 3.3.3 (Cobalt, Dovetail kernel 6.12)],
  [K4], [AM263P4, FreeRTOS], [Code and data in OCRAM],
  [K5], [AM263P4, FreeRTOS], [Code and data in TCM],
)

K1 to K3 use the same kernel version and timer frequency (1000 Hz). CPU isolation is always on: cores 2 and 3 are removed from the scheduler and from the timer tick and RCU callbacks (`isolcpus`, `nohz_full`, `rcu_nocbs`), and all interrupts that can be moved go to cores 0 and 1 (`irqaffinity`). The measured task always runs on core 2. The images are built with Yocto, see the appendix.

== Experiment 1: Timer Wake-Up Latency
A task is woken up by a timer every 1 ms and measures how late it runs. On K1 and K2 this is done with `cyclictest`, on K3 with the Xenomai tool `latency`. Both run with the highest real-time priority on core 2.

#table(
  columns: (auto, 1fr),
  stroke: 0.5pt + luma(180),
  [*Factor*], [*Levels*],
  [Kernel], [Linux (K1), PREEMPT_RT (K2), Xenomai (K3)],
  [Memory load], [none, `stress-ng --memrate N` with $N = 1, 2, 3$ workers],
)

All 12 combinations are measured, always with CPU isolation. For each run the maximum, the 99.99 % percentile and the average latency are recorded, together with the hardware performance counters of core 2 (L1 data and L2 cache accesses and refills, cycles, instructions), read with `perf stat` over the whole run. Because of the isolation, the load runs on cores 0 and 1 only. It does not take CPU time from the measured task, but shares the L2 cache and the memory bus with it (H3).

`cyclictest` and `latency` are not directly comparable: `latency` subtracts a calibrated offset from its results, `cyclictest` does not. Experiment 1 therefore compares the effect of the load within each kernel and between K1 and K2. The direct comparison of all platforms is made in Experiment 2.

Each combination is measured once for 10 minutes, i.e. 600,000 timer wake-ups. The memory load is started about 10 s before the measurement so that it runs at full rate during the whole measurement. On K1 and K2 the following commands are used, with $N$ the number of memrate workers:

```bash
# load (second shell, started first; omitted for N = 0)
stress-ng --memrate N --memrate-bytes 256M --timeout 11m

# measurement: cyclictest on core 2, wrapped by perf counting core 2
perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- \
  cyclictest -m -q -p 99 -t 1 -a 2 -i 1000 -D 10m \
  --histogram=10000 --histfile=/home/root/rt_iso_mN.txt
```

`cyclictest` locks its memory (`-m`), runs one thread (`-t 1`) with priority 99 (`-p`) on core 2 (`-a 2`) with a period of 1000 µs (`-i`) and writes a histogram with 1 µs buckets up to 10 ms. `perf stat -C 2` counts on core 2 for as long as `cyclictest` runs. The raw events are the Cortex-A72 PMU events L1D_CACHE_REFILL (`r03`), L1D_CACHE (`r04`), L2D_CACHE (`r16`) and L2D_CACHE_REFILL (`r17`).

On K3, `latency` takes the place of `cyclictest`, with the same load command:

```bash
perf stat -C 2 -e cycles,instructions,r03,r04,r16,r17 -- \
  latency -t0 -p 1000 -T 600 -c 2 -P 99 -q -g /home/root/xeno_iso_mN.txt
```

`latency` runs a user-space task (`-t0`) with a period of 1000 µs (`-p`) for 600 s (`-T`) on core 2 (`-c 2`) with priority 99 (`-P`), prints only the final summary (`-q`) and writes a histogram of all wake-ups with 1 µs buckets (`-g`).

The raw values of all runs are listed in the appendix.

== Experiment 2: Control Model on All Platforms
The same REALTIME control model runs on K1 to K5. The performance monitor records $t_k$ and $e_k$ in every cycle. Because the same program runs everywhere, this experiment allows the comparison between the Linux variants and the AM263P4.

Experiment 2 runs on K1 to K3 with CPU isolation and on K4 and K5. Besides the timestamps, the performance monitor reads the cache counters in every cycle: on the Raspberry Pi the ARM performance monitoring unit from user space, on the AM263P4 the PMU of the Cortex-R5F. This shows the cache misses per model execution, not only per run.

#todo[Nominal period, computational effort and data size of the model. On K3 the model uses the POSIX interface of Xenomai (Cobalt) so that the same source code runs on all Linux variants.]

== Load Scenarios
The memory load is generated with `stress-ng --memrate N`. Each worker reads and writes a 256 MB buffer at the highest possible rate, which is far larger than the 1 MB L2 cache and therefore continuously evicts its contents and keeps the memory bus busy.

#todo[Decide whether Experiment 2 is also measured under load, and whether the AM263P4 gets a comparable load.]

== Procedure
#todo[Fixed parameters: kernel version, compiler flags, CPU frequency (fixed, no frequency scaling), cooling. Temperature and throttling of the Raspberry Pi are logged during each run. Run duration (e.g. 1 h at 1 ms = 3.6 million cycles), number of repetitions per configuration, warm-up phase that is discarded, order of the runs.]

== Validation of the Measurement
The timestamps are taken by the measured system itself. They are compared with an independent measurement.

#todo[Method: toggle a GPIO in every cycle and capture it with a logic analyzer. State the deviation from the internal timestamps.]

// ---------------------------------------------------------------- 5
= The AM263P4 Software System
#todo[How the real-time behavior is achieved on the VCU: core assignment (lockstep cores for the model), FreeRTOS tasks and priorities, timer that triggers the model, CAN and Ethernet handling over IPC, placement of code and data in TCM. Keep short, reference the software overview.]

// ---------------------------------------------------------------- 6
= Results

== Timer Wake-Up Latency on the Raspberry Pi 4
@tab:lat-max to @tab:l1d-miss show the results of Experiment 1 for all combinations of kernel and memory load (`stress-ng --memrate` workers). Latencies are measured with `cyclictest` on Linux and PREEMPT_RT and with `latency` on Xenomai (see Section 4.3 on comparability), cache counters with `perf` on the measured core 2 over the whole run.

// one histogram per measured kernel, added automatically
#for h in hist_figs [
  #figure(image("results/" + h.file, width: 95%), caption: h.caption) #label(h.label)
]

=== PREEMPT_RT
#todo[Describe the results.]

=== Standard Linux
#todo[Describe the results.]

=== Xenomai
#todo[Describe the results.]

=== Comparison
#todo[Compare the three kernels.]

#figure(image("results/fig_lat_max.svg", width: 80%), caption: [Maximum timer wake-up latency over the memory load (logarithmic axis).]) <fig:lat-max>
#figure(image("results/fig_lat_p9999.svg", width: 80%), caption: [99.99 % percentile of the timer wake-up latency over the memory load (logarithmic axis).]) <fig:lat-p9999>
#figure(image("results/fig_l2_refills.svg", width: 80%), caption: [L2 cache refills on core 2 per timer wake-up over the memory load (logarithmic axis).]) <fig:l2-refills>
#figure(image("results/fig_lat_vs_l2.svg", width: 80%), caption: [Maximum timer wake-up latency over the L2 cache refills per wake-up, one point per kernel and load level.]) <fig:lat-vs-l2>

#figure(tab_lat_max_us, caption: [Maximum timer wake-up latency in µs.]) <tab:lat-max>
#figure(tab_lat_p9999_us, caption: [99.99 % percentile of the timer wake-up latency in µs.]) <tab:lat-p9999>
#figure(tab_lat_avg_us, caption: [Average timer wake-up latency in µs.]) <tab:lat-avg>
#figure(tab_l2_refill_per_wakeup, caption: [L2 cache refills on core 2 per timer wake-up.]) <tab:l2-refills>
#figure(tab_l2_miss_rate, caption: [L2 cache miss rate on core 2 in %.]) <tab:l2-miss>
#figure(tab_l1d_miss_rate, caption: [L1 data cache miss rate on core 2 in %.]) <tab:l1d-miss>

== Control Model on All Platforms
#todo[Describe the results. Add histograms of $J_k$ and $C_k$ per configuration.]

#figure(
  table(
    columns: (auto, auto, 1fr, 1fr, 1fr, 1fr, 1fr),
    inset: (x: 4pt, y: 5pt),
    stroke: 0.5pt + luma(180),
    align: (left, left, right, right, right, right, right),
    [*ID*], [*Configuration*], [*max $|J_k|$* \ [µs]], [*99.99 % $|J_k|$* \ [µs]], [*max $C_k$* \ [µs]], [*mean $C_k$* \ [µs]], [*cache misses* \ per cycle],
    [K1], [Linux, isolated], [–], [–], [–], [–], [–],
    [K2], [PREEMPT_RT, isolated], [–], [–], [–], [–], [–],
    [K3], [Xenomai, isolated], [–], [–], [–], [–], [–],
    [K4], [AM263P4, OCRAM], [–], [–], [–], [–], [–],
    [K5], [AM263P4, TCM], [–], [–], [–], [–], [–],
  ),
  caption: [Control model on all platforms: jitter of the cycle start and execution time of the model.],
) <tab:model>

#todo[Define which cache events are counted on the Raspberry Pi (L1D/L2 refills) and on the AM263P4 (PMU events of the Cortex-R5F), so that the last column is comparable.]

== Memory Placement on the AM263P4
#todo[OCRAM versus TCM (K4, K5).]

// ---------------------------------------------------------------- 7
= Discussion

== Assessment of the Hypotheses
#todo[H1–H4 individually: confirmed / not confirmed, with numbers.]

== Platform Decision
The decision combines the measured timing behavior with the requirements from the system design.

#table(
  columns: (auto, auto, auto, auto),
  stroke: 0.5pt + luma(180),
  [*Requirement*], [*Raspberry Pi 4, Linux / PREEMPT_RT*], [*Raspberry Pi 4, Xenomai*], [*AM263P4, FreeRTOS*],
  [R1–R3 timing], [#todo[measured]], [#todo[measured]], [#todo[measured]],
  [R4 CAN buses], [#todo[]], [#todo[]], [#todo[]],
  [R5 interfaces], [#todo[]], [#todo[]], [#todo[]],
  [R6 cost], [#todo[]], [#todo[]], [#todo[]],
)

#todo[Argument: Xenomai meets the timing requirements, but the Raspberry Pi does not provide enough CAN buses. Other application processors with more interfaces are more expensive and need a Dovetail port for Xenomai. A microcontroller meets the timing requirements and provides the interfaces, therefore the AM263P4.]

== Limitations
- *Workload:* One control model and synthetic memory load. Other load types (network, storage, interrupts) are not covered.
- *Benchmarks:* `cyclictest` and `latency` are not directly comparable (calibrated offset).
- *CPU isolation:* All Linux measurements use CPU isolation. Its effect compared to a non-isolated system is not measured.
- *Measurement setup:* #todo[Residual error of the time measurement, temperature, run duration.]

// ---------------------------------------------------------------- 8
= Conclusion and Outlook

#todo[Answer the research question in a few sentences.]

*Outlook:* Further load types, longer runs and a WCET analysis of the model on the AM263P4 (master's thesis).

// ---------------------------------------------------------------- Appendix
#pagebreak()
#bibliography("refs.bib", style: "ieee")

#heading(numbering: none)[Appendix]

#heading(level: 2, numbering: none)[Raw Data of Experiment 1] <app:raw>
@tab:raw lists the values measured in every run of Experiment 1: the latency summary of `cyclictest` or `latency` and the `perf` counts of core 2. They are kept in `DOC/MP2/results/exp1.csv`, the histograms in `DOC/MP2/results/hist/`. All tables in Section 6.1 are computed from these files.

#[
  #set text(size: 7pt)
  #figure(tab_raw, caption: [Raw values per run of Experiment 1.]) <tab:raw>
]

#todo[Kernel configurations and boot parameters (see `REALTIME/BSP/rpi4/yocto/` in the repository), build flags, scripts.]
