// Master Project 2 – Real-time behavior of cyclic control applications
#set document(title: "Real-Time Behavior of Cyclic Control Applications on Linux and the AM263P4 Microcontroller", author: "Maximilian Hoffmann")
#set page(paper: "a4", margin: (x: 2.5cm, y: 2.5cm), numbering: "1")
#set text(lang: "en", size: 11pt)
#set par(justify: true, leading: 0.65em)
#set heading(numbering: "1.1")
#show heading.where(level: 1): it => { v(1em); it; v(0.5em) }

#let todo(body) = text(fill: rgb("#b45309"))[#box(stroke: 0.5pt + rgb("#b45309"), inset: 3pt, radius: 2pt)[*TODO:* #body]]

// ---------------------------------------------------------------- Title
#align(center)[
  #text(size: 17pt, weight: "bold")[Real-Time Behavior of Cyclic Control Applications\ on Linux and the AM263P4 Microcontroller]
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

== Motivation
#todo[Why is deterministic timing important for control applications? Short reference to the application (Simulink model, CAN/XCP).]

== Research Question and Hypotheses
*Research question:* How well do Linux (standard, PREEMPT_RT, PREEMPT_RT with CPU isolation) and a microcontroller (AM263P4 with FreeRTOS) meet the timing requirements of a cyclic control application, and is a microcontroller better suited for such tasks than a Linux system? How does memory placement (OCRAM/TCM) affect the result?

#table(
  columns: (auto, 1fr),
  stroke: 0.5pt + luma(180),
  [*H1*], [PREEMPT_RT reduces the maximum jitter compared to standard Linux by at least a factor of #todo[X]],
  [*H2*], [CPU isolation (`isolcpus`, `nohz_full`, IRQ affinity) reduces the maximum jitter further compared to PREEMPT_RT without isolation.],
  [*H3*], [The AM263P4 with FreeRTOS achieves a smaller jitter than the best Linux setup.],
  [*H4*], [Placing code and data in TCM reduces jitter, execution time and cache misses compared to OCRAM.],
)
#todo[Sharpen and quantify the hypotheses once pilot measurements are available.]

== Scope
Deliberately *no* artificial load: only the model runs and nothing else. This makes the difference between the platforms visible in normal operation. The worst case under load is not part of this work. Xenomai is not investigated (see outlook).

== Structure of the Paper
#todo[One paragraph, once the outline is fixed.]

// ---------------------------------------------------------------- 2
= State of the Art

== Real-Time Terms and Jitter Metrics
#todo[Hard/soft real-time, latency, jitter, WCET, percentiles.]

== Real-Time on Linux: PREEMPT_RT
#todo[Survey papers, OSADL latency data.]

== CPU Isolation and Kernel Configuration
#todo[`isolcpus`, `nohz_full`, `rcu_nocbs`, IRQ affinity.]

== Microcontrollers and RTOS: FreeRTOS on the AM263P4
#todo[Cortex-R5F, memory hierarchy (flash/OCRAM/TCM), cache, PMU.]

== Related Work
#todo[Existing platform comparisons, state the research gap.]

// ---------------------------------------------------------------- 3
= System Overview

== Hardware Setup
#todo[Hardware domain model (diagram): target platforms, interfaces (CAN). Keep short.]

== Software Setup
#todo[Software domain model (diagram): Simulink model, generated code, S-function wrapper, XCP, performance monitor.]

// ---------------------------------------------------------------- 4
= Methodology

== What Is Measured?

The model is executed cyclically with the nominal period $T_"nom"$. In every cycle $k$, the performance monitor records the start time $t_k$ and the end time $e_k$ of the model computation. Figure 1 shows the quantities derived from them.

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
  caption: [Measured quantities per cycle. Dashed: nominal grid. Blue: execution of the model. $t_k$: start time, $e_k$: end time, all timestamps taken from a hardware timer.],
)

#table(
  columns: (auto, 1fr, auto),
  stroke: 0.5pt + luma(180),
  [*Quantity*], [*Definition*], [*Unit*],
  [Cycle time $T_k$], [$t_(k+1) - t_k$], [µs],
  [Jitter $J_k$], [$T_k - T_"nom"$], [µs],
  [Start latency $L_k$], [$t_k - k T_"nom"$ (deviation from the nominal grid)], [µs],
  [Execution time $C_k$], [$e_k - t_k$], [µs],
  [Cache misses $M_k$], [Count per cycle (Linux: `perf`, AM263P4: PMU)], [–],
)
#todo[Check whether $L_k$ can be determined meaningfully on all platforms (reference of the nominal grid). If not, use only $T_k$, $J_k$, $C_k$.]

The main figures of merit are the maximum, the percentiles (99 % and 99.99 %) and the distribution (histogram) of $J_k$ and $C_k$. Mean values are given only as a supplement.

== Performance Monitor
The performance monitor records timestamps via a hardware timer. The overhead of taking a timestamp is negligible. #todo[Substantiate: timer resolution, duration of the timer read access, storing the measurement values without influencing the cycle.]

== Measurement Configurations

#table(
  columns: (auto, auto, 1fr),
  stroke: 0.5pt + luma(180),
  [*ID*], [*Platform*], [*Configuration*],
  [K1], [Linux system #todo[define hardware]], [Standard kernel],
  [K2], [as K1], [PREEMPT_RT kernel],
  [K3], [as K1], [PREEMPT_RT, CPU isolation (`isolcpus`, `nohz_full`, IRQ affinity)],
  [K4], [AM263P4, FreeRTOS], [Code and data in OCRAM],
  [K5], [AM263P4, FreeRTOS], [Code and data in TCM],
)
#todo[Optional K0: AM263P4 from flash (XIP). Decide whether to include.]

The same test model runs on all configurations without additional load. #todo[Describe briefly: nominal period, computational effort, data size.]

== Procedure
#todo[Fixed parameters (cycle time, kernel version, compiler flags, clock frequency, governor), run duration per configuration (hours), warm-up phase, order of the runs.]

// ---------------------------------------------------------------- 5
= Validation of the Measurement

== External Reference Measurement
The timestamps of the performance monitor are compared with an independent measurement. #todo[Define method (without oscilloscope), e.g. a GPIO toggle per cycle captured with a logic analyzer or a second device. State the deviation from the performance monitor.]

== Classification with `cyclictest` (optional)
#todo[Short baseline measurement on the Linux configurations K1–K3, only to classify the order of magnitude. Decide whether it is needed.]

// ---------------------------------------------------------------- 6
= Results

== Linux: Standard, PREEMPT_RT and CPU Isolation
#todo[Histograms, percentiles, maximum for K1–K3.]

== AM263P4 with FreeRTOS
#todo[Results, cache misses, comparison OCRAM/TCM (K4, K5).]

== Cross-Platform Comparison
#todo[Joint presentation (e.g. histograms with logarithmic axis), summary table K1–K5.]

== Statistical Evaluation
No assessment based on mean values alone. Histograms, percentiles and extreme value analysis are used. #todo[Handling of rare outliers.]

// ---------------------------------------------------------------- 7
= Discussion

== Assessment of the Hypotheses
#todo[H1–H4 individually: confirmed / not confirmed, with numbers.]

== Microcontroller versus Linux
#todo[Answer the second part of the research question. Classify the causes: scheduler, interrupts, MMU/caches, memory hierarchy, absence of a multi-process operating system.]

== Limitations
- *Workload:* A single test model, deliberately without artificial load. The worst case under load is not covered.
- *Measurement setup:* #todo[Residual error of the time measurement, temperature, run duration.]

== Practical Recommendations
#todo[Which platform is sufficient when?]

// ---------------------------------------------------------------- 8
= Conclusion and Outlook

#todo[Answer the research question in a few sentences.]

*Outlook:* Further platforms, e.g. a Raspberry Pi, also with PREEMPT_RT and Xenomai. In addition, measurements under load and a WCET analysis (master's thesis).

// ---------------------------------------------------------------- Appendix
#pagebreak()
#bibliography("refs.bib", style: "ieee")

#heading(numbering: none)[Appendix]
#todo[Kernel configurations, boot parameters, build flags, references to raw data, scripts.]
