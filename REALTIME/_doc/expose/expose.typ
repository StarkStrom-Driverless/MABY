#set document(title: "Exposé – Embedded Software VCU")
#set text(lang: "de", font: "Liberation Sans", size: 10.5pt)
#set page(paper: "a4", margin: (x: 2.2cm, y: 2.2cm), numbering: "1")
#set par(justify: true)
#set heading(numbering: "1.1")
#show link: set text(fill: rgb("#1a5fb4"))

#let plan = yaml("zeitplan.yaml")
#let startdate = {
  let parts = plan.projektstart.split("-").map(int)
  datetime(year: parts.at(0), month: parts.at(1), day: parts.at(2))
}
#let wdate(w) = startdate + duration(weeks: w - 1)
#let kw(w) = "KW " + wdate(w).display("[week_number padding:none]")
#let fmt(d) = d.display("[day].[month].[year]")
#let kwnum(w) = wdate(w).display("[week_number padding:none]")
// start < 0: Start direkt nach dem Ende des n-ten AP davor; start > 0: Kalenderwoche
#let pakete = {
  let res = ()
  for p in plan.arbeitspakete {
    let w = if p.start < 0 {
      let i = res.len() + p.start
      if i < 0 { 1 } else { res.at(i).start + res.at(i).dauer }
    } else {
      let f = range(1, 105).find(w => kwnum(w) == str(p.start))
      assert(f != none, message: "KW " + str(p.start) + " nicht gefunden (" + p.id + ")")
      f
    }
    res.push((..p, start: w))
  }
  res
}
#let weeks-total = calc.max(..pakete.map(p => p.start + p.dauer - 1))
#let enddate = wdate(weeks-total) + duration(days: 6) // letzter Tag der letzten Projektwoche
#let ref-ap(id) = {
  let p = pakete.find(p => p.id == id)
  link(label("ap-" + id))[#p.nr]
}

#align(center)[
  #text(size: 20pt, weight: "bold")[Exposé] \
  #text(size: 13pt)[Embedded Software für die Vehicle Control Unit (VCU)] \
  #v(2pt)
  #text(size: 10pt, fill: gray)[Plattformen: TI AM263P4 und Linux]
]

= Allgemein

In diesem Teilbereich der Entwicklung einer Vehicle Control Unit (VCU) werden die
notwendigen Arbeitspakete für die Entwicklung der Embedded Software beschrieben.
Die entwickelte Software soll sowohl die Hardwareplattform *TI AM263P4* als auch
*Linux* unterstützen.

Das Herz der Embedded Software ist ein *MATLAB-Simulink-Modell*, das über den
_Embedded Coder_ zu targetunabhängigem Code kompiliert wird. Alle Arbeitspakete
dienen dazu, dieses Modell mit der jeweiligen Plattform (Hardware, Betriebssystem,
Kommunikation) zu verbinden.

Der Zeitplan (@gantt) ist aus `zeitplan.yaml` generiert; die Balken verlinken auf
die jeweilige Beschreibung der Arbeitspakete.

= Arbeitspakete

#let ap(id, body) = {
  let p = pakete.find(p => p.id == id)
  [#heading(level: 2)[#p.nr: #p.titel]#label("ap-" + id)]
  text(size: 9pt, fill: gray)[#kw(p.start) – #kw(p.start + p.dauer - 1) (#fmt(wdate(p.start)) – #fmt(wdate(p.start + p.dauer - 1) + duration(days: 6)), #p.dauer Wochen) · #link(<gantt>)[→ Gantt-Chart]]
  parbreak()
  body
}

#ap("target")[
  Evaluierung geeigneter Targetsysteme für die VCU. Verglichen werden:
  - AM68
  - i.MX95
  - STM32H7
  - TI AM263P4

  Ergebnis ist eine begründete Entscheidung für die Zielplattform. Anschließend werden die
  funktionalen Zusammenhänge auf dem AM263P4 erfasst:
  - Wo läuft das Modell?
  - Wie können Modellvariablen gelesen und geschrieben werden?
  - Wie kommen CAN- und Ethernet-Nachrichten in das Modell?
]

#ap("simabs")[
  Hardware wie CAN, IO und ADC wird in Simulink als funktionale Blöcke abgebildet.
  Dazu werden Wrapper-Funktionen erstellt, die Simulink in eine Bibliothek überführt und die im
  Modell verwendet werden können. Die Blöcke sind plattformunabhängig und werden in den
  Paketen #ref-ap("simlinux") und #ref-ap("simtgt") mit der jeweiligen Plattform verbunden:
  - `maby_input`, `maby_output`, `maby_pwm`, `maby_adc`
  - CAN: CAN in Simulink, CAN-Dekodierung, CAN Shared Memory
]

#ap("simlinux")[
  Die Simulink-Abstraktion wird mit dem Linux-Target verbunden, sodass das zyklisch unter Linux
  laufende Modell mit der Umgebung interagiert:
  - Input, Output, ADC, PWM als Device-File-ähnliche Dateien. Beispiel: mit
    `echo 1 > dev/input/A1` wird eine Eingabe simuliert, mit `cat dev/output/A2` kann das
    Verhalten des Modells nach außen eingesehen werden.
  - CAN über ein Wrapper-System auf Basis von SocketCAN.
  - Trennung von CAN-Kodierung/-Dekodierung und Modell über IPC.

  Voraussetzung ist die Platform-Lib Linux (#ref-ap("libLinux")).
]

#ap("board")[
  Inbetriebnahme des LP-AM263P4-Boards. Folgende Aspekte werden beleuchtet:
  - Start aller 4 Cores aus dem Flash
  - Lockstep-Betrieb von Core0 und Core1
  - FreeRTOS auf allen Cores
  - SDK-Beispiele für CAN TX/RX auf Core2
  - Erstes lwIP-Beispiel auf Core3
]

#ap("simtgt")[
  Die Simulink-Abstraktion wird mit der realen Hardware des AM263P4 verbunden. Dazu gehören
  Wrapper für Input, Output, ADC, PWM und CAN(-FD) über die SDK-Treiber. Anschließend wird
  das Simulink-Modell erstmals mit einem Demo-Modell auf dem Target getestet.

  Voraussetzung ist die Platform-Lib AM263P4 (#ref-ap("libtgt")).
]

#ap("libLinux")[
  Plattform-Bibliothek für Linux, die plattformabhängige Funktionen hinter einer gemeinsamen API
  bereitstellt:
  - `maby_mem` (malloc, free, …)
  - `maby_thread` (Threads)
  - `maby_sem` und `maby_ipc` (IPC über Semaphoren), `maby_shared_mem` (Shared Memory)
  - `maby_xcp`: XCP über SocketCAN
  - `maby_perfm`: Performance Monitoring (Linux-Timestamp), Task-Jitter und Task-Ausführungszeit
]

#ap("libtgt")[
  Plattform-Bibliothek für den AM263P4 mit derselben API wie unter Linux (#ref-ap("libLinux")):
  - `maby_mem`, `maby_thread`, `maby_sem`, `maby_ipc`, `maby_shared_mem` unter FreeRTOS
  - IPC zwischen Modell und Kommunikations-Cores über Shared Memory, inklusive CAN
    (Kodierung/Dekodierung getrennt vom Modell) und Ethernet (lwIP → UDP → Protobuf → Simulink)
  - `maby_xcp`: XCP über CAN-FD; auf Core0/Core1 (Lockstep) läuft neben dem Modell der
    XCP-Client mit niedriger Priorität und greift zyklisch auf Modellvariablen zu
  - `maby_perfm`: Performance Monitoring mit High Precision Timer, Task-Jitter und
    Task-Ausführungszeit
]

#ap("som")[
  Inbetriebnahme des Ganzen auf dem realen SOM. Zuvor wurde alles auf dem LP-AM263P4-Board
  getestet.
]

#ap("boot")[
  Bootloader für den AM263P4:
  - A/B-Bootloader aus dem Flash (als Secondary Bootloader)
  - Update über XCP
]

#ap("tools")[
  Build und Deployment werden so weit wie möglich über Tools automatisiert. Das Paket läuft
  projektbegleitend.
]

// ---------------------------------------------------------------- Gantt
#page(flipped: true, margin: (x: 1cm, y: 1cm))[
  #let gcolors = (
    "Grundlagen": rgb("#8e8e93"),
    "Linux": rgb("#2f7dd1"),
    "AM263P4": rgb("#e0663a"),
    "Querschnitt": rgb("#3a9d6a"),
  )
  #let weeks = weeks-total
  #let label-w = 7.2cm
  #let row-h = 0.9cm
  #let avail = 29.7cm - 2cm - label-w
  #let wk = avail / weeks
  = Gantt-Chart <gantt>
  #text(size: 12pt)[*Projektstart:* #fmt(startdate) (#kw(1)) · *Projektende:* #fmt(enddate) (#kw(weeks)) · #weeks Wochen]
  #v(4pt)

  // Monatsfarben (Woche zaehlt zu dem Monat, in dem sie beginnt)
  #let mcolors = (rgb("#dbe8f7"), rgb("#fbe3d3"), rgb("#dcefe3"))
  #let months = ("Jan", "Feb", "Mrz", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez")
  #let mkey(w) = wdate(w).year() * 12 + wdate(w).month()
  #let mfirst = mkey(1)
  #let mcolor(w) = mcolors.at(calc.rem(mkey(w) - mfirst, mcolors.len()))

  // Monatszeile
  #stack(dir: ltr,
    box(width: label-w, height: row-h),
    ..range(1, weeks + 1).filter(w => w == 1 or mkey(w) != mkey(w - 1)).map(w => {
      let n = range(w, weeks + 1).filter(x => mkey(x) == mkey(w)).len()
      let d = wdate(w)
      box(width: n * wk, height: row-h, fill: mcolor(w), stroke: 0.3pt + luma(200),
        align(center + horizon, if n < 3 { text(size: 6.5pt, weight: "bold", months.at(d.month() - 1)) } else { text(size: 9.5pt, weight: "bold")[#months.at(d.month() - 1) #d.year()] }))
    }),
  )
  #v(-1.3em)
  // Wochenzeile
  #stack(dir: ltr,
    box(width: label-w, height: row-h, align(right + horizon, text(size: 8pt, fill: gray)[KW #h(2pt)])),
    ..range(1, weeks + 1).map(w => box(
      width: wk, height: row-h, fill: mcolor(w), stroke: 0.3pt + luma(200),
      align(center + horizon, text(size: 8.5pt)[#kw(w).slice(3)]),
    )),
  )
  #v(2pt)

  #for p in pakete [
    #let c = gcolors.at(p.gruppe)
    #box(width: label-w + avail, height: row-h)[
      #place(top + left, box(width: label-w, height: row-h, inset: (left: 2pt),
        align(left + horizon, layout(sz => {
          let t = text(size: 11pt, link(label("ap-" + p.id))[#p.nr #p.titel])
          let w = measure(t).width
          // zu lange Titel proportional verkleinern statt umzubrechen
          if w > sz.width { scale(sz.width / w * 100%, origin: left + horizon, reflow: true, t) } else { t }
        }))))
      // Gitterlinien
      #for w in range(0, weeks + 1) {
        place(top + left, dx: label-w + w * wk, line(angle: 90deg, length: row-h, stroke: 0.3pt + luma(225)))
      }
      #place(top + left, dx: label-w + (p.start - 1) * wk, dy: 0.12cm,
        link(label("ap-" + p.id), box(width: p.dauer * wk, height: row-h - 0.24cm, fill: c, radius: 2pt,
          align(center + horizon, text(size: 8.5pt, fill: white, weight: "bold")[#p.dauer#if p.dauer * wk > 1.1cm [ W]]))))
    ]
    #v(-0.65em)
  ]

  // Meilensteine: Projektstart und -ende
  #box(width: label-w + avail, height: 0.9cm)[
    #place(top + left, box(width: label-w, height: row-h, inset: (left: 2pt),
      align(left + horizon, text(size: 11pt, weight: "bold")[Projektstart / -ende])))
    #place(top + left, dx: label-w, dy: 0.1cm, polygon.regular(size: 0.4cm, vertices: 4, fill: black))
    #place(top + left, dx: label-w + 0.5cm, dy: 0.17cm, text(size: 10.5pt)[Start #fmt(startdate)])
    #place(top + left, dx: label-w + avail - 0.4cm, dy: 0.1cm, polygon.regular(size: 0.4cm, vertices: 4, fill: black))
    #place(top + left, dx: label-w + avail - 4.2cm, dy: 0.17cm, box(width: 3.6cm, align(right, text(size: 10.5pt)[Ende #fmt(enddate)])))
  ]
  #v(0.1cm)
  #set text(size: 12pt)
  #for (g, c) in gcolors [
    #box(width: 0.45cm, height: 0.45cm, fill: c, radius: 1pt, baseline: 20%) #g #h(0.6cm)
  ]
]
