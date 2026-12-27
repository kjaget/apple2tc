// The look of the manual: page, headings, tables, boxes. The text is in manual.typ.

#let navy = rgb("#0b2540")
#let blue = rgb("#17618a")
#let orange = rgb("#e8871e")
#let pale = rgb("#eaf2f7")
#let ink = rgb("#1c2430")
#let gray = rgb("#5b6b7a")

#let display = "Chakra Petch"
#let body-font = "Lato"
#let side = 1in

// Which chapter a page belongs to, for its foot.
#let part = state("part", "")

#let foot = context {
  let page = counter(page).get().first()
  set text(font: display, size: 9pt, fill: gray)
  let wide = if part.get() == "Contents" { 4.2in } else { 100% } // beside the pictures there
  line(length: wide, stroke: 0.6pt + orange)
  v(-4pt)
  block(width: wide, grid(columns: (1fr, auto), part.get(), text(fill: navy, weight: "semibold", str(page))))
}

#let book(title: "", doc) = {
  set document(title: title, date: none) // no date: the same sources give the same file
  set page(paper: "us-letter", margin: (x: side, top: 0.9in, bottom: 0.95in), footer: foot)
  set text(font: body-font, size: 11pt, fill: ink, lang: "en", region: "us")
  set par(leading: 0.68em, spacing: 1.0em, justify: false)
  set list(marker: text(fill: orange, "•"), indent: 2pt, body-indent: 7pt, spacing: 0.75em)
  set enum(
    numbering: n => text(font: display, weight: "semibold", fill: blue, str(n)),
    body-indent: 8pt, spacing: 0.85em)
  set figure(gap: 7pt)
  show figure.caption: it => text(size: 9.5pt, fill: gray, it.body)
  show heading.where(level: 2): it => block(above: 1.6em, below: 0.8em, sticky: true,
    text(font: display, weight: "semibold", size: 16pt, fill: navy, it.body))
  show heading.where(level: 3): it => block(above: 1.3em, below: 0.65em, sticky: true,
    text(font: display, weight: "semibold", size: 12.5pt, fill: blue, it.body))
  doc
}

// Starts a chapter: a strip of a picture across the page with the chapter's name on it.
#let chapter(name, picture, over: none, high: 2.45in) = {
  pagebreak(weak: true)
  part.update(name)
  place(top + left, dx: -side, dy: -0.9in, box(width: 8.5in, height: high, clip: true, {
    place(top, image(picture, width: 8.5in, height: high, fit: "cover"))
    place(bottom, rect(width: 100%, height: 1.25in,
      fill: gradient.linear(navy.transparentize(100%), navy.transparentize(12%), angle: 90deg)))
    place(bottom, rect(width: 100%, height: 4pt, fill: orange))
    place(bottom + left, dx: side, dy: -0.27in, {
      set text(font: display, weight: "semibold", fill: white)
      if over != none { text(size: 11pt, tracking: 2pt, fill: rgb("#ffc070"), upper(over)); v(-7pt) }
      text(size: 28pt, name)
    })
  }))
  // The heading itself is not drawn; it is there for the contents.
  show heading: none
  heading(level: 1, if over == none { name } else { over + ": " + name })
  v(high - 0.9in + 0.3in, weak: false)
}

#let hint(title: "Hint", body) = block(width: 100%, fill: pale, inset: (x: 12pt, y: 10pt),
  stroke: (left: 3pt + orange), breakable: false, above: 1.2em, below: 1.2em, {
    text(font: display, weight: "semibold", size: 11pt, fill: blue, title)
    h(7pt)
    body
  })

#let shot(file, width: 100%, caption: none) = figure(
  box(clip: true, radius: 4pt, stroke: 0.8pt + navy, image("pictures/" + file, width: width)),
  caption: caption)

// A table with a dark head and every second row tinted.
#let sheet(columns: (), align: left, size: 9.5pt, head: (), inset: (x: 5pt, y: 4.2pt), ..cells) = {
  set text(size: size)
  set par(leading: 0.5em)
  table(columns: columns, align: align, inset: inset,
    stroke: (_, y) => if y == 0 { 0.5pt + navy }, // closes the seams between the cells
    fill: (_, y) => if y == 0 { navy } else if calc.even(y) { pale },
    table.header(..head.map(h => text(font: display, weight: "semibold", fill: white, h))),
    ..cells)
}

// "7.0" for a sum of money, "-20" with a real minus sign, nothing for 0.
#let money(x) = if x == 0 { "" } else {
  let t = str(calc.round(x * 10)); t.slice(0, -1) + "." + t.slice(-1) }
#let signed(x) = if x == 0 { "" } else if x > 0 { "+" + str(x) } else { "\u{2212}" + str(-x) }

// A round number on a picture, and the same in the text.
#let badge(n, size: 13pt) = box(width: size, height: size, radius: 50%, fill: orange, baseline: 2.5pt,
  align(center + horizon, text(font: display, weight: "semibold", size: size * 0.68, fill: navy, str(n))))
