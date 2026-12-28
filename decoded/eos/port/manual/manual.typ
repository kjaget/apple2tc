#import "style.typ": *

// Names that may still change (see ../NAMES.md). The title's lettering is pictures/name.png.
#let game = "Orbital Works, Inc."
#let tagline = "Vertical Integration in the Space Age"
#let federation = "The Federation of Earth Orbit Stations"
#let fed = "EOS"
#let bank = "EOS Bank"

#let modules = json("modules.json")
#let m(id) = modules.at(id)

#show: book.with(title: game + " Game Manual")

// ------------------------------------------------------------------------------- cover
#page(margin: 0pt, footer: none, fill: rgb("#02040a"), {
  place(bottom, image("pictures/cover.jpg", height: 9.4in, width: 8.5in, fit: "cover"))
  place(top, rect(width: 100%, height: 3.2in, fill: gradient.linear(rgb("#02040a"),
    rgb("#02040a"), rgb("#02040a").transparentize(100%), angle: 90deg)))
  place(top + center, dy: 1.15in, image("pictures/name.png", width: 6.9in))
  place(top + center, dy: 3.6in, text(font: display, weight: "medium", size: 17pt,
    fill: rgb("#ffe9c4"), tagline))
  place(bottom, rect(width: 100%, height: 1.6in, fill: gradient.linear(navy.transparentize(100%),
    navy, angle: 90deg)))
  place(bottom + center, dy: -0.65in, text(font: display, weight: "semibold", size: 21pt,
    fill: white, tracking: 5pt, "GAME MANUAL"))
})

// ---------------------------------------------------------------------------- contents
#part.update("Contents")
#[
  #show outline.entry.where(level: 1): it => block(above: 1.15em, below: 0.55em,
    text(font: display, weight: "semibold", fill: navy, size: 12pt, link(it.element.location(),
      it.body() + h(1fr) + it.page())))
  #show outline.entry.where(level: 2): it => block(above: 0.5em, below: 0.5em, inset: (left: 14pt),
    link(it.element.location(), text(size: 10.5pt, it.body() + [ ] + box(width: 1fr,
      text(fill: gray.lighten(50%), repeat[.#h(3pt)])) + [ ] + it.page())))
  #place(top + right, dx: side, dy: -0.9in, block(width: 2.85in, height: 11in, fill: rgb("#081a2e"), {
    place(left, rect(width: 4pt, height: 100%, fill: orange))
    align(center + horizon, stack(spacing: 0.42in,
      ..("colony", "materials", "drydock", "catcher").map(n => image("pictures/stations/" + n + ".png", width: 2.05in))))
  }))
  #block(width: 4.2in, {
    text(font: display, weight: "semibold", size: 26pt, fill: navy)[Contents]
    v(2pt)
    outline(title: none, depth: 2)
  })
]

// ------------------------------------------------------------------------ introduction
#chapter("Introduction", "pictures/place-low-earth.jpg")

#federation (#fed) welcomes you to the business of space. Your application has been accepted. As of
this spring you are a Space Director, licensed to build and operate stations in orbit around the
Earth, and in time around any other world you can reach.

You begin with one station, which is empty, and a modest sum of money. You buy modules and join them
together. Some of them earn money by selling their services on Earth. Others do research, and what
they find lets you build things that were out of reach the year before. A Director who manages both
well can go from a few cylinders above Florida to a mine on the Moon, a hospital in orbit around
Mars, or a colony that is home to ten thousand people.

You won't be alone up there. As many as three other Directors start on the same day with the same
license. They sell to the same customers and read the same news, and only one of you will be at the
top of the list when the mission ends. They can be friends in the same room, people on other
computers, or opponents run by the game.

This manual explains how the business works and what the rules are. You don't have to finish it
before you begin. Read Chapter 1, follow the example at the end of it, then try the Research mission,
which lasts only two years. Come back for Chapter 2 when you want to know why your labs have no
customers, and for Chapter 3 when Low Earth Orbit starts to feel small. The tables at the back are
meant to be kept open while you play.

The game has its own reference works too. The *Encyclopedia* button at the bottom of the screen
describes every module, station, world and activity. If you hold the mouse over the name of a station
type, the game tells you what that type does and what it takes to build one.

#hint(title: "A word on money")[All sums are in megacredits, written *mcr*. When this manual says a
module costs 25.0, that is 25 million credits, and yes, that is considered cheap.]

// --------------------------------------------------------------------------- chapter 1
#chapter("Getting Started", "pictures/place-ascent.jpg", over: "Chapter 1")

== Setting up a game

Choose *New Game* on the title screen. You are asked for four things.

*Mission.* There are seven, listed in order of length and difficulty. Appendix C describes them. If
this is your first game, take Research.

*Difficulty.* This sets how much money people start with: 200.0 on Normal, 400.0 on Easy and 150.0 on
Hard. Mars Rescue has its own amounts and also changes its deadline.

*Players.* Each of the four seats can be Human, Computer or Off. Computer players come in five levels
from Novice to Expert. Average is a fair opponent for a first game.

*Rules.* Shuttles, Sponsors and Ads are optional, and each mission has its own usual settings.
Leave them alone the first time. The seed decides the luck: the same seed gives the same market and the same
news.

== What happens in a quarter

Every mission begins in Spring 1996 and moves ahead one quarter at a time. During a quarter you may do
as much as you can pay for, in any order. All Directors work at the same time, and nobody sees the
results until everyone has finished. When you press *Next Quarter*, a short report asks each department
whether it is _go_ or on _hold_, which is a good way to notice that you forgot to switch something on.

Then the quarter is settled. The bank adds interest, flights arrive, the market moves, your customers
pay, the labs report what they found and your running costs are taken from your cash. The news for the
new quarter opens and it is your turn again.

A mission with a time limit is over as soon as its final quarter begins. Research ends in Spring 1998, so
Winter 1998 is the last turn you get.

== The screen

// The picture and what its numbers mean always stay on one page.
#block(breakable: false)[
#let spots = ((1, 39, 4.6), (2, 63, 8.7), (3, 92.5, 8.7), (4, 13, 33.5), (5, 28.6, 26.5),
  (6, 80, 20.8), (7, 80, 50.5), (8, 78.6, 94.6))
#figure(box(clip: false, {
  box(radius: 4pt, clip: true, stroke: 0.8pt + navy, image("pictures/screen.jpg", width: 6.5in))
  for (n, x, y) in spots {
    place(top + left, dx: 6.5in * x / 100 - 7.5pt, dy: 6.5in * 9 / 16 * y / 100 - 7.5pt, badge(n, size: 15pt))
  }
}))

#grid(columns: (auto, 1fr, auto, 1fr), column-gutter: (7pt, 20pt, 7pt), row-gutter: 9pt,
  badge(1), [The pages: stations, finance, commerce, research, probes and rankings. A page for shuttles
    appears when they are in use.],
  badge(5), [The station you are working on, on its grid of 12 by 12.],
  badge(2), [The quarter, how many remain, and your cash.],
  badge(6), [The modules you can buy. A padlock means you lack the technology. Templates are explained in
    Chapter 3.],
  badge(3), [Ends your turn.],
  badge(7), [Details of the module you have chosen.],
  badge(4), [Your stations, with the life support, galley and power each has in use.],
  badge(8), [Options, the news, the Encyclopedia, saving, and the way back to the main menu.],
)
]

== Your first station

Modules come in three kinds. *Support modules* keep the station alive. *Commerce and research modules*
do the work that earns money or knowledge, and you decide which of the two each one does. *Cargo* is for
the advanced stations of Chapter 3.

Every working module needs some of three things: *life* support for its crew, a place at the *galley*
and gym, and electric *power*. Support modules supply them. A station needs one *Command* and one
*Logistics* module before anything else in it can be switched on. Add a Galley & Gym, a Life module and
Station Power, and use connectors to hold it all together.

Modules join port to port. If a module won't fit where you want it, turn it with the *R* key or the
right mouse button. Appendix D shows where the ports are. Look before you press, because a module that
has been placed stays there for good.

After that you can change what a module does whenever you like. Set it to Commerce, to Research or to
Inactive. An inactive module needs no support and costs nothing to run, and of course it does nothing
either.

#hint[Plan for growth. A station that has used up its last open port has stopped growing, and one with six
connectors and two labs has spent its money on corridors. Leave a port or two free where the next
connector should go.]

You have to make a profit from the beginning. Running costs are due every quarter, whether or not
anybody bought anything. In your first turns put every lab in commerce, and think about research once
the station can pay for it.

== Playing a turn

Here is a checklist for your first few quarters. Before long you will have your own.

+ Read the news. It tells you which markets are up or down and which modules have changed in price.
+ Open the *Finance* page. See what you earned, what you paid and what you owe. A double click on a
  module there takes you to its price.
+ Open the *Commerce* page and look at the market. Demand decides what your next module should be.
+ Look at the use of each module you already have in commerce. If it was 100%, you can probably ask for
  more. If it was well below, ask for less.
+ Go to *Stations* and buy what you can afford. Check life, galley and power as you go.
+ Decide which modules should be in commerce and which in research. Set the goals for those in research.
+ If you play with Shuttles, load the modules you will want in the quarters ahead.
+ Launch any probes.
+ Put spare cash in savings, or pay back a loan.
+ Press *Next Quarter*, read the report and say yes.

You don't have to finish a game in one evening. *Save Game* at the foot of the screen writes it to a file, and
*Load Game* on the title screen opens it again. *Main Menu* leaves the game. It asks first, and it offers to
save the game for you.

// ------------------------------------------------------------------------------ example
== An example: the first two quarters

This is a real game that you can repeat. Choose the Research mission on Normal, with yourself in the
first seat, one Average computer player in the second and the seed *1987*. It is a sound
opening, and you are welcome to find a better one.

=== Spring 1996

You have 200.0 mcr and an empty station called E 100. Start with the market.

#shot("market.jpg", width: 5.9in)

An index of 200 is normal. Biology is far above it, but the Biology Lab needs technology you don't have
yet. Resources are up too, but the Resource Platform also serves Forestry and Agriculture, and both of those
have collapsed. Construction, Physics, Materials and Sciences are all a little above normal, and three
modules cover them: the Building Platform, the Space Telescope and the Chemical Lab. Those will do.

#grid(columns: (2.75in, 1fr), column-gutter: 20pt,
  sheet(columns: (1fr, auto, auto), align: (left, right, right), head: ([Bought], [Price], [Upkeep]),
    [Command], [25.0], [5.0],
    [Logistics], [15.0], [3.0],
    [2 Short Connectors], [10.0], [2.0],
    [2 Station Power], [20.0], [4.0],
    [Life B], [15.9], [3.6],
    [Galley & Gym], [25.0], [5.0],
    [Building Platform], [30.0], [2.0],
    [Chemical Lab], [22.0], [2.5],
    [Space Telescope], [34.2], [4.0],
    table.hline(stroke: 0.8pt + navy),
    [*Total*], [*197.1*], [*31.1*],
  ),
  [
    The support modules come first and take more than half of the money. Life B supports eight people for
    15.9, which is cheaper per person than two of Life~A.

    The three labs need 7 life, 7 galley and, together with the support modules, 70 power. The station
    supplies 8, 24 and 70. Everything can be switched on, but there is
    no power left over. The labs go in commerce.
  ])

#shot("spring.jpg", width: 5.2in, caption: [E 100 in its first quarter. The Building Platform is at the bottom,
  the Telescope and the Chemical Lab are at the top left.])

Now the prices. The Building Platform starts at 26.0, which would be right for an index of 200.
Construction stands at 219, almost a tenth higher, so ask for about a tenth more. The Telescope is linked to
Sciences and Physics, and goes up a little as well. For the Chemical Lab you decide to gamble on a rising
market.

#grid(columns: (1fr, 2.35in), column-gutter: 20pt,
  [
    #sheet(columns: (1fr, auto, auto), align: (left, right, right), head: ([Module], [Start], [Your price]),
      [Building Platform], [26.0], [28.0],
      [Chemical Lab], [18.0], [21.0],
      [Space Telescope], [27.0], [28.0])

    The Commerce page adds it up. If every hour is sold you take in 77.0 and pay 31.1. The estimate is
    lower at 71.7, because somebody at the exchange thinks 21.0 is too much for the Chemical Lab. You
    leave it and press Next Quarter.
  ],
  shot("forecast.jpg"))

#shot("go.jpg", width: 4.4in, caption: [All departments are go. Pressing one of the reports takes you to its page.])

=== Summer 1996

The estimate was right about the Chemical Lab. The Platform and the Telescope sold everything, but
the lab found customers for only 90% of its time.

#sheet(columns: (1fr, auto, auto, auto), align: (left, right, right, right),
  head: ([Spring results], [Price], [Use], [Received]),
  [Building Platform], [28.0], [100%], [28.0],
  [Space Telescope], [28.0], [100%], [28.0],
  [Chemical Lab], [21.0], [90%], [18.9],
  table.hline(stroke: 0.8pt + navy),
  [Income], [], [], [74.9],
  [Running costs], [], [], [\u{2212}31.1],
  [*Profit*], [], [], [*43.8*])

You had 2.9 left, so you now have 46.7 in cash. Construction has gone up again, by 21 points to 240.6.
A second Building Platform makes sense at 30.0, but the station has no power left and only one place in
life support. The platform needs two. The full bill is a connector (5.0), Station Power (up to 11.9, says the
news), Life~A (10.0) and the platform: *56.9*.

You are 10.2 short. The #bank will lend you up to 50.0 at 10% a quarter, so you borrow 12.0. The loan will
cost 1.2. The platform should bring in about 30.0. That is a loan worth having.

#shot("summer.jpg", width: 4.7in, caption: [Summer. The new connector carries Station Power on the left, the
  second Building Platform on the right and Life~A on top.])

Prices again. Construction supports 31.0 now and the Telescope 29.5. The Chemical Lab comes down to 20.0.
Its markets have risen a little too, so that should be enough.

=== Fall 1996

#grid(columns: (1fr, 3.1in), column-gutter: 20pt,
  [
    It was. All four modules sold out. You took in 111.5, paid 37.6 and have 75.7 in cash. Your debt is
    13.2, and paying it off leaves 62.5.

    You have built a business that earns more than 70.0 a quarter in half a year. Helios Corp, the computer
    player, has 76.9 in cash, so you are about level.

    What next? You could add more modules and more income. You could send the Telescope into research, lose
    its 29.5 and start on the technology points that decide this mission. There are five more
    quarters after this one, and your competitor is wondering about the same thing.
  ],
  shot("fall.jpg", caption: [Finance in the fall: what came in, what went out and what is in the tank.]))

// --------------------------------------------------------------------------- chapter 2
#chapter("Running the Business", "pictures/place-cape.jpg", over: "Chapter 2")

== Commerce

Your customers are on Earth. They buy sixteen kinds of service, called *activities*, from
pharmaceutics to entertainment. Each commerce module serves one, two or three of them. Three things decide what a
module earns: demand, your price and the competition.

=== Demand

Every activity has a demand index. It starts near 200, moves every quarter and is the same for all
Directors. Energy, the sciences and the industrial activities drift. Resources, forestry, agriculture,
biology, pharmaceutics and medicine jump, and can double or halve within a year.

A module that serves several activities is worth the average of them. That makes it steadier than a module
with a single market, and it also means that one soaring index may be pulled down by its neighbors.

=== Price and use

*Use* is the share of a module's time that finds a customer, up to 100%. You receive your price multiplied
by the use.

The base charge in Appendix A is a fair price when the index stands at 200. The fair price moves with
the index. If the activities of a module go to 400 you can ask about double, and if they fall to 100
you will get about half. At a fair price you can expect to sell everything. Ask for more and use falls;
ask for less and it recovers.

#block(inset: (left: 14pt, right: 14pt))[_For example,_ the Chemical Lab has a base charge of 18.0 and serves Sciences
and Materials. With Sciences at 260 and Materials at 220 the average is 240, which is 1.2 times
the normal index. A fair price is 1.2 × 18.0 = 21.6.]

The price a module starts with is only a suggestion, and it stays where you put it. Nobody will tell you
that a market has doubled and you still charge last year's rate, except perhaps the 100% in the use
column. If use is at 100%, try a little more. The market moves before your customers decide, so treat
today's index as a good guess about the coming quarter.

=== Competition

A market needs only so many modules of one type. When all Directors together offer more than that,
everybody's use goes down, and no price will bring back the customers you lost to a flood.

Prices are compared as well. Each quarter, the Director with the lowest price for a type of module gains a
little goodwill in its activities, and the one with the highest loses a little. Goodwill turns into use
over time.

== Advertising

If Ads are on, you can buy a campaign for one activity on the Commerce page. There are seven kinds, from a
Pamphlet at 10.0 to an Orbital display at 70.0. Each 10.0 mcr gains you about 1% of use in that activity
and takes 1% away from every other Director.

A campaign starts to work when the quarter ends, and it lasts for the rest of the mission. If a module
serves three activities, advertising one of them moves its use by a third as much. Other Directors can
buy ads too, and they can answer yours by lowering their prices.

== The bank

The #bank pays 7% a quarter on savings and charges 10% on loans. Savings can be withdrawn at any time. Your
credit follows your last quarter's profit and is never less than 50.0.

If you can't pay your running costs, the bank covers them and adds the missing sum to your
loans, even past your limit. There is no bankruptcy court in orbit, but a debt that grows by 10% a quarter is
hard to outrun.

The Federation won't grant a license for a new station while you owe the bank anything.

== Research

Set a module to Research and it stops selling and starts looking for discoveries. It still needs its crew,
its power and its upkeep. Labs work in the same sixteen fields that the market has, and you have a level
in each of them. The Research page draws lines from your labs to the fields they work for.

#shot("research.jpg", caption: [Research. The Space Telescope works for Sciences and Physics.])

=== Goals

Each type of lab has a goal. With *Enhancements*, every lab has four chances a quarter at a small
discovery worth 5 points, and each succeeds one time in five. With *Breakthroughs*, it has one such chance at a big
discovery worth 20 points. In the long run both find about the same amount. Enhancements arrive in a
steady trickle, while Breakthroughs can leave you with nothing for a year and then
make your quarter.

=== Who gets the points

Points go to every field the lab works for, but a field is shared among all the types of module that can
contribute to it. What the types found is added up and divided by the number of types that serve the
field.

#block(inset: (left: 14pt, right: 14pt))[_For example,_ your Telescopes find 10 points this quarter. Three
types of module serve Sciences, so Sciences goes up by a third of 10, rounded up to 4. Only two serve Physics, so
Physics goes up by 5. If your Chemical Labs had found 5 points as well, Sciences would have shared 15
and gone up by 5.]

So a field moves fastest when every type that serves it is at work. A field with a single type keeps
everything that type finds. Appendix A lists who serves what.

=== Levels

Levels are written as a letter and a number. You start at A 00. After A 99 comes B 00, and so on up the
alphabet to Z 99. From D onward each letter is a tenth harder than the one before.

Levels do two things. They open new modules: the Energy Platform needs Energy A 30, and the parts of a
Space Colony need Construction D 00. They also count for your score: every full letter brings *technology
points*. How many depends on the mission. It is 20 in Research and Shuttle!, 5 in Dry Dock, Mars Rescue and Lunar Base,
and 2 in Space Colony. In Search Life it depends on the field, from 2 for Energy to 25 for Biology. The Encyclopedia has
the number for each field, and the Research page shows what your level is worth.

== Sponsors

Companies like to be seen with a winner. If Sponsors are on, one of your fields is looked at each quarter,
chosen at random. If you hold about half or more of what all Directors together have achieved in it, a
company takes you on and pays the upkeep of all your research modules that serve that field. This goes on until
another Director wins the sponsor over.

== The news

#grid(columns: (1fr, 3.35in), column-gutter: 18pt,
  [
    The news opens at the start of every quarter, and most of it matters to somebody. The price and the upkeep of
    each module have a small chance to rise or fall every quarter. The news is where you hear of it.

    It also reports sponsors, discoveries, points gained by anybody, and Directors who had to be rescued by
    their bank.
  ],
  shot("news.jpg", caption: [Bad news for the energy business.]))

== Shuttles

Normally a module is in place as soon as you pay for it. With the Shuttles rule on, it has to be flown up, and
your business has to be planned.

The Shuttles page lists the flights of the next three quarters. *Orbiters* carry 2 tons and the unmanned heavy
lifters, called SD/HLV, carry 4. Each Director has the whole cargo bay to fill. Some flights have been taken by
NASA, ESA or somebody else, and you can't use those. You choose a flight, load modules and pay at once. In the
quarter of the flight the modules wait in orbit, ready to be placed.

#shot("shuttles.jpg", width: 5in, caption: [A heavy lifter with a Life B, a Weather Center and room for one more ton.])

They wait for one quarter only. Anything you have not placed by the end of it is lost, although you may
give it to another Director first. Nothing can be placed in the very first quarter, so begin by loading a
complete station: with Command on one flight and Logistics on a later one you will be paying for modules that
can't work yet.

#hint[Write down what each flight should bring and what support it will need. Four labs without a Life
module are four very expensive ornaments. Heavy modules like the ShuttlePort fit on a heavy lifter
only.]

== Trade

On the Finance page you can send another Director cash, a technology, or a module that is waiting on a shuttle.
It arrives at the start of the next quarter. A gift of technology can raise the receiver to D 00 at most, and
nobody can receive more than one a quarter.

There is no contract. You send your half of a deal and trust the other Director to send theirs. The
Federation takes no interest in disputes.

// --------------------------------------------------------------------------- chapter 3
#chapter("Advanced Stations and Exploration", "pictures/place-moon.jpg", over: "Chapter 3")

== A second station

Your first station was free. Each further one needs a license for 250.0, and you must be free of debt to
get it. The Federation grants you one license a quarter, plus one for each Transportation Base you own, up to 32
stations in all.

A new station starts empty. You can build it up from modules like the first one, or choose one of the
advanced types and have it assembled from cargo.

Most stations begin with the same few modules, and a *template* saves you from placing them again. Select a
station you like, open the *Templates* tab next to the modules and press *Save This Station*. Then select the
new station, choose the template from the list and press the place on the grid where it should go. *Place Template*
puts it where it was on the old station. All its modules are bought at once and set to work as you saved them. If
you can't pay for the whole, or something stands in the way, nothing is placed. With Shuttles you place what has
arrived and come back for the rest. Your templates are kept for the games you play later.

== Specialized stations

A station with seven working modules of the same family becomes a station of that kind and gives you a
benefit on top of what its modules earn. For instance, seven modules from among the Computer Lab, the Chemical Lab, the Space
Telescope and their relatives make a *Science Lab*, which gives every one of your labs an additional try
at each discovery. The modules may be in commerce or in research, but they must be active. Appendix B
has the full list.

Low Earth Orbit is the only place where modules can be joined together. A finished station can still
go elsewhere, as you will see.

== Advanced stations

Advanced stations have a single purpose. They are made of *cargo*, a set number of identical units, and the
cargo needs a high level of technology. In Low Earth Orbit you buy the units and press Deliver. You can do it all
at once or over several quarters.

When you open the station you choose its type and its place. Both can be changed until the first
unit is delivered. Once it is complete, an advanced station costs nothing more to run, except for the Space
Hospital, which is a business of its own.

#grid(columns: (0.88in, 1fr), column-gutter: 16pt, row-gutter: 6pt, align: horizon,
  image("pictures/stations/drydock.png", width: 0.88in),
  [
    *Dry Dock.* Twenty units in Low Earth Orbit. Without one you can build neither Cargoliners nor Jupiter
    Explorers, which makes it the gate to everything beyond.
  ],
  image("pictures/stations/hospital.png", width: 0.88in),
  [
    *Space Hospital.* Twelve units and a hollowed-out asteroid. A finished hospital does the work of 24 hospital
    modules, half in commerce and half in research, and has running costs to match.
  ],
)

== Cargoliners

Cargo can be delivered directly only in Low Earth Orbit. Everywhere else it has to come by Cargoliner. A
Cargoliner is an ordinary station of yours that can fly.

+ Build a station in Low Earth Orbit with Command, Logistics, support and a *Propulsion Unit*. Leave ports
  open for the cargo. You must own a finished Dry Dock.
+ Buy cargo and place it on the station like any other module.
+ Open the station's *Details* and make it a Cargoliner. From now on nothing more can be added.
+ Open the *Flight Plan*, choose a world and launch. You can't turn it around or change its modules until it
  arrives.
+ Deliver the cargo to your station there. That station must exist, so remember to open it.
+ Fly home. To take on new cargo, turn the ship back into a modular station first.

A Cargoliner carries 20 units of *fuel*. It burns fuel to leave a world, and nothing to arrive. It is
filled up in Low Earth Orbit, and anywhere you own a finished *Fuel Depot*.

#sheet(columns: (1fr, ..(auto,) * 9), align: (left, ..(center,) * 9), size: 9pt,
  head: ([], [Mercury], [Venus], [Earth], [Mars], [Jupiter], [Saturn], [Uranus], [Neptune], [Pluto]),
  [Fuel to leave], [5], [10], [10], [5], [15], [15], [10], [10], [5],
  [Quarters from Earth], [5], [3], [], [4], [6], [8], [10], [12], [16])

Leaving a moon takes 2 units. The flight to the Moon or to a Lagrange point takes one quarter. Between two
other worlds, the time is the difference of their distances, so ask the Flight Plan.

#hint[Do the sum for the return trip before you leave. A ship that reaches Jupiter with 10 units of fuel
is stuck there, because leaving takes 15.]

== Settlements, mines and depots

A *Settlement* is a base on the surface of a world. It takes 4 units of Settlement Life and 8 of Settlement
Power. Add 8 units of mining equipment and it is a *Fuel Depot*, where Cargoliners can refuel. Add 16 Mass
Drivers as well and it becomes an *Ore Mine*. You choose which of the three you are building when you open the station.

== The Space Colony

The largest thing you can build takes 100 units of cargo and 40 units of processed ore. The cargo comes by
Cargoliner. The ore has to pass through four other stations, and all four must be yours.

#shot("ore.jpg", width: 3.4in, caption: [The Colony's page shows where the chain is broken.])

The *Ore Mine* digs ore and throws it into space with its mass drivers. The *Catcher* catches it at Lagrange 2,
behind the Moon. The *Materials Plant* and then the *Fabrication Plant*, both at Lagrange 1, turn it into building
parts. Once a link is finished it works by itself.

A mine and a catcher move 1 unit a quarter each. A plant can process 4. Compare that with the 40 units you need, and
decide how many of each you want to pay for. Ore that arrives before you have opened a Space Colony is
lost.

#figure(box(radius: 4pt, clip: true, stroke: 0.8pt + navy, box(width: 6.5in, height: 3.05in, clip: true,
  align(horizon, image("pictures/colony.jpg", width: 6.5in, height: 3.05in, fit: "cover")))),
  caption: [Eden, a Space Colony with about a quarter of its cargo.])

== Probes

A probe costs 40.0 and goes to any world you choose. It is slow. It needs one quarter to the Moon,
4 to Mars and 16 to Pluto. When it gets there it reports once, and what it reports is worth mission points if there is
something to discover.

#grid(columns: (1fr, 2.75in), column-gutter: 20pt,
  [
    Somebody has to listen. Around the Earth and the Moon anyone can. From other worlds, reports arrive only
    through a *Communications Base*. Each base can hear 7 probes and 3 stations a quarter, and a base must be at
    Jupiter or farther out to hear anything from Saturn and beyond.

    Nothing is lost if you can't listen yet. A probe that has arrived waits until there is a free channel.

    This goes for stations too. A hospital in Mars orbit brings no points until a
    Communications Base has heard about it.
  ],
  shot("probes.jpg", caption: [Each mark on the way is one quarter.]))

== Exploring the solar system

In Search Life, almost every place has something for those who come to look. The better your equipment, the more
you find. In rising order:

- a *probe*
- a *Jupiter Explorer*
- a *Cargoliner that is also a specialized station*, such as a Science Lab, a Construction Base or a Life Science station
- a *Settlement*, on the worlds where one is worthwhile

Each of these can pay once per place for each Director, so a probe's report doesn't use up the discovery that a
laboratory could make there. What the worlds hold changes from game to game. A Cargoliner has to be turned back
into a modular station after it arrives. Until then it is a ship, and its laboratories don't count.

== The Jupiter Explorer

#grid(columns: (1fr, 2.5in), column-gutter: 20pt,
  [
    The Jupiter Explorer is a crewed scout ship. It takes 15 units of cargo in Low Earth Orbit and a finished
    Dry Dock. It flies twice as fast as a Cargoliner or a probe, needs no fuel, and can go on from one
    world to the next for as long as you like.
  ],
  box(height: 1.05in, clip: true, align(center + horizon, image("pictures/stations/explorer.png", width: 2.5in))))

// --------------------------------------------------------------------------- chapter 4
#chapter("Playing with Others", "pictures/place-lagrange.jpg", over: "Chapter 4")

== At one computer

Set a seat to Human for each person. Press the player's name at the top of the screen to hand over to
somebody else. You can take turns in any order and go back as often as you like. When everyone is done, one of you presses Next
Quarter for all.

== Over a network

Up to four people can play on their own computers. Seats left over can be given to computer players.

One of you is the host. Choose *Network Game*, then *Host a new game*, set it up as usual and open the lobby. The
lobby shows a code. The others choose Network Game as well, pick your game from the list if they are on
the same network, or type your address, and enter the code.

Everybody plays at the same time. The quarter ends when all have pressed Next Quarter, or when the timer
runs out if the host has set one. If somebody drops out, they can join again with the same name and code.
The host can finish the quarter without them or let a computer take the seat. The host can also save, and
host the saved game again another evening. When the host leaves, the game is over for everybody.

The game uses port 24642. If a firewall asks, allow the game on private networks. Across the internet,
the host's router must forward this port. Nothing is encrypted: anyone on the path can read the game and the code.

A relay passes the game on when the guests cannot reach the host. The host enters the relay's name and a
key from its owner, ticks *Also through a relay* and opens the lobby. The guests choose *Join*, then *Relay*,
and enter the name and the code. The relay's owner can read the game.

== Keys

#sheet(columns: (auto, 1fr, auto, 1fr), size: 10pt, head: ([Key], [], [Key], []),
  [F1], [Stations], [F8], [Open view or whole screen],
  [F2], [Finance: bank and trade], [F10], [Look: Mission Control or Flight Deck],
  [F3], [Commerce and advertising], [F11], [Size of the text],
  [F4], [Research], [Esc], [Close a window],
  [F5], [Probes], [Enter], [Yes, when asked to end the quarter],
  [F6], [Rankings], [R, right click], [Turn a module before placing it],
  [F7], [Shuttles, when in use], [Arrow keys], [Shift the station; previous or next news])

// ------------------------------------------------------------------------- appendix A
#chapter("Modules", "pictures/place-jupiter.jpg", over: "Appendix A", high: 1.75in)

Prices and upkeep are those at the start of a game and may change; the news has the current ones. *Life*, *Galley* and
*Power* show what a module supplies (+) or needs (\u{2212}). *Tons* matter for shuttles only.

=== Support modules

#let c5 = (right, right, right, right, right, right, right)
#sheet(columns: (1fr, ..(auto,) * 7, 1.35in), align: (left, ..c5, left), size: 9.5pt,
  head: ([Module], [Price], [Upkeep], [Crew], [Life], [Galley], [Power], [Tons], [Technology]),
  ..(0, 1, 2, 3, 4, 5, 6, 7, 8, 38).map(m).map(k => (k.name, money(k.price), money(k.upkeep),
    str(k.crew).replace(regex("^0$"), ""), signed(k.life), signed(k.galley), signed(k.power), str(k.tons), k.needs)).flatten())

=== Cargo

#sheet(columns: (1fr, auto, auto, auto, 1.3in, 2.1in), align: (left, right, right, right, left, left), size: 9.5pt,
  head: ([Cargo], [Price], [Upkeep], [Tons], [Technology], [For]),
  ..range(27, 38).map(m).map(k => (
    if k.id == 27 { [Space Hospital #super[1]] } else { k.name }, money(k.price), money(k.upkeep), str(k.tons), k.needs,
    ("27": [12 for a Space Hospital], "28": [20 for a Dry Dock], "29": [4 for each surface base],
     "30": [8 for each surface base], "31": [8 for a Fuel Depot or an Ore Mine], "32": [16 for an Ore Mine],
     "33": [8 for a Catcher], "34": [32 for a Materials Plant], "35": [40 for a Fabrication Plant],
     "36": [100 for a Space Colony], "37": [15 for a Jupiter Explorer]).at(str(k.id)))).flatten())

#text(size: 9.5pt)[Upkeep is due while the cargo is active on a station of modules, such as a ship being loaded. #super[1] The Space Hospital's modules have a charge of
#money(m(27).charge). In Space Colony and Search Life they cost #money(m(27).late_price) and have a charge of #money(m(27).late_charge).]

#pagebreak(weak: true)
=== Commerce and research modules

#sheet(columns: (auto, ..(auto,) * 7, auto, 1fr), align: (left, ..c5, left, left), size: 9pt, inset: (x: 3pt, y: 3.6pt),
  head: ([Module], [Price], [Upkeep], [Charge], [Life], [Galley], [Power], [Tons], [Technology], [Serves]),
  ..range(9, 27).map(m).map(k => (k.name, money(k.price), money(k.upkeep), money(k.charge),
    signed(k.life), signed(k.galley), signed(k.power), str(k.tons), k.needs, k.serves.join(", "))).flatten())

=== Activities and the modules that serve them

#let serving(name) = modules.filter(k => name in k.serves).map(k => k.name).join(", ")
#sheet(columns: (auto, 2.5in, 1fr), size: 9pt, inset: (x: 4pt, y: 3.6pt), head: ([Activity], [What it is], [Modules]),
  ..(("Energy", [Solar power for space and Earth]),
    ("Sciences", [Chemistry, geology and biology]),
    ("Physics", [Astronomy, weather and plasma]),
    ("Information", [Semiconductors and data services]),
    ("Communications", [Transmissions for business]),
    ("Entertainment", [Transmissions for everybody else]),
    ("Resources", [Mapping what the Earth has left]),
    ("Forestry", [Watching the Earth's forests]),
    ("Agriculture", [Crops on Earth and food for colonies]),
    ("Biology", [Life without gravity, here and elsewhere]),
    ("Pharmaceutics", [Medicines that can only be made in orbit]),
    ("Medical", [Treating patients in space]),
    ("Transport", [People and cargo, up and down]),
    ("Materials", [Alloys and processed ore]),
    ("Fabrication", [Finished parts for large structures]),
    ("Construction", [Building ships and stations])).map(((n, t)) => (n, t, serving(n))).flatten())

// ------------------------------------------------------------------------- appendix B
#chapter("Stations", "pictures/place-saturn.jpg", over: "Appendix B", high: 1.75in)

== Modular stations

Built from modules in Low Earth Orbit. The modules that count must be active.

#sheet(columns: (1.35in, 2.7in, 1fr), size: 9.5pt, head: ([Type], [What it takes], [What it does]),
  [Free Form], [Nothing placed yet], [Can become anything],
  [Class 2], [Any modules; Command and Logistics to put them to work], [Whatever its modules do],
  [Science Lab], [7 of: Energy Platform, Chemical Lab, Space Telescope, Weather Center, Computer Lab],
  [Better research in all fields],
  [Communications Base], [7 of: Communications, Deep Space Relay], [Hears 7 probes and 3 stations each quarter],
  [Life Science], [7 of: Resource Platform, Forestry Lab, Agriculture Lab, Biology Lab, Pharmaceutic Lab],
  [Raises the use of all your modules in commerce],
  [Transportation Base], [3 ShuttlePorts or 7 SpaceTugs], [One more new station each quarter],
  [Construction Base], [7 of: Space Alloys Lab, Fabrication Lab, Building Platform],
  [Better research with those three modules],
  [Class 1], [Two or more of the five kinds above], [All of their benefits],
  [Cargoliner], [A Propulsion Unit, and a Dry Dock elsewhere], [Carries cargo and laboratories to other worlds],
)

== Advanced stations

Built from cargo. Any of them can be built at other places too; the ones here are where they are usually wanted.

#let adv(file, name, where, takes, does) = (
  image("pictures/stations/" + file + ".png", width: 0.62in),
  [*#name* \ #text(fill: gray, where)], takes, does)
#sheet(columns: (0.72in, 1.45in, 2.2in, 1fr), size: 9.5pt, align: horizon + left, inset: (x: 5pt, y: 3pt),
  head: ([], [Type and place], [Cargo], [What it does]),
  ..adv("drydock", "Dry Dock", "Low Earth Orbit", [20 Dry Dock], [Lets you build Cargoliners and Jupiter Explorers]),
  ..adv("hospital", "Space Hospital", "Low Earth Orbit", [12 Space Hospital], [Commerce and research in medicine and pharmaceutics]),
  ..adv("explorer", "Jupiter Explorer", "Low Earth Orbit", [15 Jupiter Explorer, and a Dry Dock], [Explores other worlds at twice the speed]),
  ..adv("settlement", "Settlement", "The Moon", [4 Settlement Life, 8 Settlement Power], [Explores the world it stands on]),
  ..adv("depot", "Fuel Depot", "The Moon", [4 Settlement Life, 8 Settlement Power, 8 Mine/Ore Benef], [Refuels Cargoliners]),
  ..adv("mine", "Ore Mine", "The Moon", [4 Settlement Life, 8 Settlement Power, 8 Mine/Ore Benef, 16 Mass Driver], [Sends 1 unit of ore a quarter to the Catcher]),
  ..adv("catcher", "Catcher", "Lagrange 2", [8 Catcher], [Passes 1 unit of ore a quarter to the Materials Plant]),
  ..adv("materials", "Materials Plant", "Lagrange 1", [32 Materials Plant], [Processes up to 4 units of ore a quarter]),
  ..adv("fabrication", "Fabrication Plant", "Lagrange 1", [40 Fabrication Plant], [Makes up to 4 units into parts for the Colony]),
  ..adv("colony", "Space Colony", "Lagrange 1", [100 Space Colony and 40 units of processed ore], [A home for 10,000 people]),
)

// ------------------------------------------------------------------------- appendix C
#chapter("Missions and Hints", "pictures/place-mars.jpg", over: "Appendix C", high: 1.75in)

All missions begin in Spring 1996. Your score is your *technology points* plus your *mission points*. A mission with a
goal ends at once when somebody reaches the goal's mission points. The others go to the highest score
when time is up. If you would rather not leave your stations behind, press Play on below the result, and the game goes on
for as long as you like. The hints are there to get you started.

#let mission(n, name, facts, body, tip) = block(breakable: false, above: 1.5em, below: 1.5em,
  grid(columns: (1.05in, 1fr), column-gutter: 16pt, align: (center + top, left),
    image("pictures/patches/" + str(n) + ".png", width: 1.05in),
    [
      #text(font: display, weight: "semibold", size: 14pt, fill: navy, name)
      #h(6pt) #text(size: 9.5pt, fill: gray, facts)
      #v(-3pt)
      #body

      #text(font: display, weight: "semibold", size: 10pt, fill: orange.darken(15%))[Hint] #h(4pt) #tip
    ]))

#mission(0, "Research", [Ends Spring 1998, 8 quarters])[
  You have two years and one task: be ahead in technology at the end. There are no sponsors and no ads.
][
  Build a basic station, follow the market and use commerce to grow. At some point your modules have to go into
  research. The question is when. Remember that a technology with several kinds of module at work on it moves faster.
]

#mission(1, "Dry Dock", [Goal 200 points, no time limit])[
  The first Director to finish a Dry Dock in Low Earth Orbit wins. You need Construction B 50.
][
  Look up which modules serve Construction. The dock costs 200.0 in cargo and 250.0 for the license, so keep a reserve. If you
  turn to research too early, the upkeep of the labs will eat it before the technology is ready.
]

#mission(2, "Shuttle!", [Ends Spring 2000, 16 quarters])[
  Like Research, but twice as long, and everything you build has to come up on a shuttle.
][
  The delivery schedule often decides who wins. Some Directors bring up more life support and power than they need, and
  sell it at outrageous prices to those who forgot theirs. If nobody forgot, they are left with a lot of
  spare air.
]

#mission(3, "Mars Rescue", [Goal 300 points, ends Spring 2000, or Spring 2004 with Shuttles])[
  An explosion has crippled the settlement on Mars and there are many casualties. A Space Hospital must be
  built in Mars orbit. Everyone starts with 1000.0 to speed the rescue. A Dry Dock is worth 50 points and the hospital 250. On Easy
  you have more money and two more quarters; on Hard you have two fewer. With Shuttles it is four.
][
  You need three technologies: Construction for the Dry Dock, Transport for the Propulsion Unit and Medical for
  the hospital. Work on all three from the start. The flight takes a year, and no one on Earth will know that the hospital is there
  without a Communications Base. Count back from the deadline.
]

#mission(4, "Lunar Base", [Goal 250 points, no time limit])[
  Put a base on the Moon. A Dry Dock is worth 50 points, a Settlement 200, a Fuel Depot 225, an Ore Mine
  250, and a probe to the Moon 20.
][
  Settlement Life needs Fabrication and Settlement Power needs Energy, both at C 00. More modules for both fields open up as
  you learn, so make a start on them early. You will also want what a Cargoliner needs. Several stations, each good at one
  thing, are easier to manage than one that does everything.
]

#mission(5, "Space Colony", [Goal 800 points, no time limit])[
  Build a home for ten thousand people. Points are given for a Dry Dock (50), a Space Hospital in Low Earth Orbit (25), an Ore Mine
  on the Moon (75), a Catcher (100), a Materials Plant and a Fabrication Plant (150 each), the Colony (250), and a probe to the Moon
  (20). You need every one of the stations.
][
  This is a long mission, and it rewards a broad, healthy business more than an early sprint. Ore is slow. Get
  the chain running, and a colony opened to receive it, well before you have the last of the cargo.
]

#mission(6, "Search Life", [Ends Spring 2006, 40 quarters])[
  You have ten years to look for life in the solar system. Probes, Jupiter Explorers, flying laboratories and settlements
  all bring points for what they discover.
][
  The planets are far apart, so what you launch late may arrive after the mission is over. Get a Communications Base early, or your
  probes will talk to nobody. Let their reports help you choose where to send people. And don't neglect
  technology: it counts for the score as well.
]

// ------------------------------------------------------------------------- appendix D
#chapter("Module Views", "pictures/place-low-earth.jpg", over: "Appendix D", high: 1.75in)

The orange dots are docking ports. Two modules are joined when a port of one meets a port of the other.
All are shown as they come from the factory, before you turn them, and one square of the station's grid is
always the same size here.

#let c = 0.36in
#let view(k) = {
  let across = calc.max(..k.cells.map(s => s.at(1))) + 1
  let up = 1 - calc.min(..k.cells.map(s => s.at(0)))
  align(center, {
    box(width: across * c, height: up * c, {
      image("pictures/modules/" + (if k.id < 10 { "0" } else { "" }) + str(k.id) + ".png", width: across * c)
      for (r, s, sides) in k.cells {
        let x = s * c
        let y = (up - 1 + r) * c
        for (bit, dx, dy) in ((1, 0, .5), (2, .5, 0), (4, 1, .5), (8, .5, 1)) {
          if calc.rem(calc.quo(sides, bit), 2) == 1 {
            place(top + left, dx: x + dx * c - 2.6pt, dy: y + dy * c - 2.6pt,
              circle(radius: 2.6pt, fill: orange, stroke: 0.6pt + navy))
          }
        }
      }
    })
    v(-5pt)
    text(size: 8.5pt, k.name)
  })
}
#let shelf(..ids) = grid(
  columns: ids.pos().map(i => 1fr * (calc.max(..m(i).cells.map(s => s.at(1))) + 2)), align: bottom,
  ..ids.pos().map(i => view(m(i))))
#set par(spacing: 0.9em)
#stack(spacing: 26pt,
  shelf(0, 1, 2, 3, 4, 5, 6),
  shelf(7, 8, 11, 13, 17, 18, 23),
  shelf(10, 12, 14, 15, 16),
  shelf(20, 21, 24, 25, 26, 38),
  shelf(9, 19, 22, 27))
#text(size: 9.5pt, fill: gray)[All kinds of cargo have the same shape and the same port as the Space Hospital's.]
