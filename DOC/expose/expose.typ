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

= Arbeitspakete

#let ap(id, body) = {
  let p = pakete.find(p => p.id == id)
  [#heading(level: 2)[#p.nr: #p.titel]#label("ap-" + id)]
  text(size: 9pt, fill: gray)[#kw(p.start) – #kw(p.start + p.dauer - 1) (#fmt(wdate(p.start)) – #fmt(wdate(p.start + p.dauer - 1) + duration(days: 6)), #p.dauer Wochen) · #link(<gantt>)[→ Gantt-Chart]]
  parbreak()
  body
}

#ap("target")[
  Im ersten Schritt wird die Plattform ausgewählt, auf der später die
  Echtzeitapplikation laufen soll. Zum Zeitpunkt der Erstellung dieses
  Dokuments ist dieser Schritt bereits abgeschlossen: Die Wahl fiel auf
  den Mikrocontroller TI AM263P4. Dieser zeichnet sich durch seine acht
  MCAN-Instanzen und vier Cortex-R5F-Kerne aus, was für unser Projekt von
  Vorteil sein wird. Zudem konnte ich durch meine Tätigkeit als
  Werkstudent bereits Erfahrungen mit der TI-AM26x-Plattform sammeln.
]

#ap("simabs")[
  In diesem Arbeitspaket wird zunächst evaluiert, wie sich die
  Hardwarefunktionalität in Simulink über Funktionsblöcke abbilden lässt.
  Für grundlegende Hardwarefunktionen wie IO, ADC und PWM sollen unter
  Linux bereits erste Funktionalitäten mit der MATLAB-API erprobt werden.
]

#ap("dbc")[
  In diesem Schritt sollen aus DBC-Dateien automatisiert
  Simulink-Funktionsblöcke generiert werden.
]

#ap("bsplinux")[
  In diesem Arbeitspaket wird die Hardwarefunktionalität unter Linux
  hinter einer einheitlichen API implementiert. Die Core-Applikation soll
  später plattformunabhängig auf die Hardware zugreifen können. Diese
  Zwischenschicht soll daher den Hardwareteil für die Plattform Linux
  möglichst sinnvoll abstrahieren. Konkret bedeutet das, dass für IO, ADC
  und PWM Zugriffe ähnlich wie bei Linux-Device-Files mit `cat` und `echo`
  möglich sein sollen. Für CAN wird unter Linux auf SocketCAN gesetzt.
]

#ap("bsptgt")[
  In diesem Arbeitspaket erfolgt dieselbe Arbeit wie für das BSP unter
  Linux, jedoch auf der realen Hardware.
]

#ap("platlinux")[
  In diesem Arbeitspaket werden Plattformfunktionalitäten wie Threads,
  Semaphoren und Mutexe hinter einer einheitlichen API abstrahiert.
  Dadurch ist die Core-Applikation unabhängig davon, ob sie unter Linux
  oder FreeRTOS läuft, und kann Threads und ähnliche Ressourcen generisch
  erzeugen.
]

#ap("platrtos")[
  In diesem Arbeitspaket wird – analog zu Linux – die Plattform FreeRTOS
  abstrahiert. Der einzige Unterschied besteht darin, dass Tasks bzw.
  Threads unter FreeRTOS nicht direkt nach dem Anlegen laufen, sondern
  erst gemeinsam gestartet werden müssen. Dies wird durch eine kleine
  Abstraktionsschicht ermöglicht, die die Core-Applikation startet und
  für jede Plattform unterschiedlich ausfällt.
]

#ap("netlinux")[
  In diesem Arbeitspaket wird eine API zum Erstellen von UDP-Servern und
  -Clients entwickelt, damit später das Senden und Empfangen von
  UDP-Nachrichten plattformunabhängig möglich ist.
]

#ap("netlwip")[
  Wie bei der Network-Abstrahierung unter Linux soll in diesem
  Arbeitspaket die lwIP-API, die später auf dem AM263P4 zum Einsatz kommt,
  an die gemeinsame Abstraktion angepasst werden.
]

#ap("xcp")[
  Um zur Laufzeit live auf Variablen im Modell zugreifen zu können, wird
  auf das im Automotive-Bereich etablierte Protokoll XCP gesetzt. In
  unserem Fall soll die XCPlite-Implementierung von Vector als
  niederpriorer Task neben dem Simulink-Modell laufen und über CAN auf
  Stream-Befehle reagieren.
]

#ap("appmodel")[
  Die Core-Applikation ist vollständig unabhängig von der jeweiligen
  Plattform. Sie nutzt ausschließlich die verallgemeinerten APIs der
  Platform- und BSP-Abstraktion. In ihr läuft das Simulink-Modell
  zyklisch und wird dabei von einem Hardware-Timer geweckt. In einem
  zweiten, niederprioren Task läuft die XCP-Applikation und reagiert auf
  CAN-Nachrichten.

  Die gesamte Core-Applikation soll lediglich eine einzige
  Interruptquelle besitzen: den Timer-Interrupt, der den Modell-Task
  weckt. Der Hardwarezugriff erfolgt direkt über Register. CAN und
  Ethernet sind über Shared Memory an die beiden anderen Kerne
  angebunden, sodass das Modell ohne Interrupts und ohne den Aufwand für
  das Decodieren und Encodieren von CAN- und Ethernet-Nachrichten laufen
  kann. Zusätzlich soll optional ein Performance Monitor in einer TUI
  laufen.
]

#ap("appcan")[
  Die CAN-Applikation läuft auf einem eigenen Kern und verarbeitet
  eingehende und ausgehende CAN-Nachrichten. Eingehende Nachrichten
  werden dabei mittels generiertem Code direkt in ein aus den DBC-Dateien
  abgeleitetes C-Struct im Shared Memory decodiert. Analog dazu werden
  ausgehende Nachrichten encodiert; ihr Versand wird vom Modell über
  einen IPC-Aufruf ausgelöst. Durch mehrere Tasks und die automatische
  Generierung lässt sich die Verarbeitung wichtiger CAN-Busse und
  -Nachrichten direkt priorisieren. Das sehr aufwendige Decodieren und
  Encodieren der CAN-Nachrichten wird so vollständig vom Modell getrennt,
  wodurch das Modell deutlich schlanker und schneller wird.
]

#ap("appeth")[
  Im Arbeitspaket für Ethernet geschieht im Endeffekt etwas sehr
  Ähnliches für eingehende und ausgehende UDP-Frames wie bei der
  CAN-Applikation. Die UDP-Frames enthalten hierbei Protobuf-codierte
  Nachrichten, die über Codegenerierung automatisch umgewandelt werden
  müssen. Auch hier erfolgt der Datenaustausch zwischen Modell und
  Ethernet-Applikation über den Shared Memory.
]

#ap("proto")[
  In diesem Arbeitspaket sollen aus Protobuf-Dateien automatisiert
  Simulink-Blöcke generiert werden.
]

#ap("boot")[
  In diesem Arbeitspaket wird ein Bootloader implementiert, der auf der
  Plattform AM263P4 die Software für alle vier Kerne aus dem Flash
  startet. Zudem soll er als A/B-Bootloader ausgelegt sein, sodass
  Software-Updates während der Laufzeit der Applikation durchgeführt
  werden können.
]

#ap("perfm")[
  Es soll ein Performance Monitor erstellt werden, der das zeitliche
  Ausführungsverhalten der einzelnen Softwarekomponenten überwacht.
  Konkret sollen beispielsweise die Latenz zwischen dem Timer-Interrupt
  und der tatsächlichen Ausführung des Modells sowie die
  Ausführungszeiten der einzelnen Module gemessen werden.
]

#ap("som")[
  Sobald das selbst entwickelte SOM auf Basis des AM263P4 fertiggestellt
  ist, soll die Software darauf getestet werden. Bis dahin wird auf einem
  AM263P4-LP-Evaluationsboard von TI getestet.
]

#ap("cli")[
  Modell, CAN und ETH sind eigenständige Applikationen. Auf der Plattform
  AM263P4 handelt es sich um separate Software-Applikationen für die
  einzelnen CPU-Kerne, unter Linux um eigene Prozesse. Diese
  Applikationen sollen ein Command-Line-Interface erhalten, um z. B. den
  Performance Monitor oder XCP beim Start optional mitzustarten.
]

#ap("canflash")[
  Wie bereits beim Bootloader beschrieben, sollen Software-Updates über
  CAN möglich sein. Diese sollen direkt über XCP abgewickelt werden.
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
