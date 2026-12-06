# The Game Layer — Partner 2 (Ali)

Everything under `include/game/`, `src/game/` and `src/main.cpp`. This layer calls the
engine; the engine has never heard of it.

## What this layer is allowed to do

One rule governs the whole layer: **it does not compute answers.** When a level is built it
asks the engine once, keeps the `AlgoResult` and the `AlgoTrace`, and from then on it only

- compares the player's clicks against the stored answer,
- plays the stored trace back a step at a time, and
- turns `VisState` codes into shapes.

If the renderer had to work out which street belonged to the spanning tree, or the level
controller had to decide which district Dijkstra settles next, the algorithm would have
leaked into the interface and Section 4.1 would be broken in spirit even if the files were
still separate.

That rule also answers a question Section 7.2 raises directly: the demonstration must show
the algorithm is really executing rather than displaying a predefined answer. Here the
reference answer *is* the output of a real execution, computed on the level's own graph
when the campaign is built. There is no answer key anywhere in the project.

## Where the mission rules live

The rules themselves — what a click means, when a click is a mistake, what the feedback
line says, when the mission is won or lost — are not in `Game`. They are in
`MissionSession` (`include/game/MissionSession.h`, `src/game/MissionSession.cpp`), which
**includes no SFML header at all**.

That split was not cosmetic. `Game` owns a window, so anything living inside it can only be
exercised by opening one, and a rule that can only be exercised by hand is a rule that goes
untested. With the rules in `MissionSession`, the whole campaign can be played by a test
program that never creates a window — see below. `Game` is left with what a window layer
should have: events in, screen state out.

```
Game            window, keyboard, mouse, screen switching, drawing
  MissionSession   clicks, mistakes, feedback, win and loss      (no SFML)
    LevelManager   the ten graphs and their reference answers    (no SFML)
    ScoreManager   heat, mistakes, stars                         (no SFML)
      engine       the algorithms                                (no SFML)
```

Only `Game`, `Renderer`, `StatePanel`, `Theme` and `Screenshots` touch SFML. Everything
that decides anything is beneath that line.

## Screens

| Screen | Contents | Keys |
|---|---|---|
| Main menu | Start campaign, instructions, exit; stars collected so far | arrows, ENTER |
| Campaign map | Five acts, ten missions, stars and lock state per mission | arrows or mouse, ENTER, ESC |
| Level | Mission text, graph canvas, heat/mistake meter, algorithm controls, state panel | see below |
| Result | Success or failure, stars, the reference answer and why it works | ENTER, R |

## Controls (Section 6.2)

| Key | Action |
|---|---|
| `SPACE` | **Step** — show the next meaningful algorithm state |
| `R` | **Run** — play the algorithm through to completion |
| `BACKSPACE` | **Restart** — return the mission to its opening state |
| `LEFT` / `RIGHT` | walk back and forth through the recorded states |
| Mouse click | select a district or a street, as the mission asks |
| `ENTER` | submit, on the missions that ask for a whole set |
| `TAB` | Mission 1.1 only: switch between the three representations |
| `ESC` | back to the campaign map |

Run animates rather than jumping to the end. A result that appeared instantly would show
the answer without showing the algorithm.

## The six interaction shapes

Ten missions, seven shapes. Each mission uses the one that matches the decision its
algorithm actually makes, and three of them add follow-up questions on top (see below).

| Shape | Missions | The player does |
|---|---|---|
| Vertex sequence | 1.2, 2.1, 4.1 | clicks districts in the order the algorithm settles them |
| Edge sequence | 3.1, 3.2 | clicks streets in the order the algorithm accepts them |
| Vertex set | 1.1, 2.2 | clicks a set of districts, then submits |
| Choice | 1.1, 1.2 | presses the number beside an answer, in a follow-up |
| Edge set | 5.2 | clicks a set of streets, then submits |
| Critical set | 5.1 | clicks both districts and streets, then submits |
| Two-colour | 4.2 | clicks a district to flip it between the two crews |

Set answers are editable: clicking something again takes it back. An honest mistake while
assembling a set is not the same as a wrong answer, so only submitting can cost a mistake.
A submitted set is wrong in both directions — missing items and extra items are counted and
reported separately, because under-selecting and over-selecting are different errors.

## When one question is not enough

Three missions ask for more than a single click interaction can carry, so they run in
stages: the level's own interaction first, then a short list of follow-ups. The canvas
heading says which stage the player is on, and the state panel prints the question with a
number beside each choice.

| Mission | Stage 1 | Then |
|---|---|---|
| 1.1 Map the City | click every district of degree 3 or more | a neighbour question, then a representation question |
| 1.2 Scout the Districts | click the BFS order | click the **DFS** order, then the component count, then whether a cycle exists |
| 2.1 Fastest Escape | click Dijkstra's settle order | click the cheapest **route** itself, in order |

This exists because the missions were quietly under-delivering. Section 3 asks Mission 1.2
for a traversal, the connected components and a cycle test; it asked only for BFS. The
level's own subtitle listed four ideas and tested one. Worse, `GraphAlgorithms::dfs`,
`connectedComponents` and `detectUndirectedCycle` were written, tested and documented — and
never called by the game at all. A reviewer reading the engine would have found all three;
a player would have met none of them.

Two consequences worth stating:

**The city in Mission 1.2 is now deliberately in two pieces.** Depot and Pier are joined to
each other and to nothing else. A connected city would make "how many components?" a
question with only one possible answer, which teaches nothing. It also makes the sharper
point that a traversal answers *reachability*, not *connectivity*: BFS from the Vault
reaches seven of the nine districts and is right to stop there.

**The DFS follow-up carries its own recorded run.** Section 3 asks this mission to visualise
a queue *or* a stack; it now shows both, because the follow-up attaches the DFS trace and
the state panel renders the stack from it. Had the follow-up replayed the BFS trace it would
have been decoration, so a test asserts the two orders genuinely differ.

Follow-up answers are produced by the engine when the campaign is built, like every other
reference answer here — including the wrong choices, which are derived from the same graph
(`V x V`, `2E`, `V + E`, `E`). Nothing in the level file is a hand-written answer key. A
wrong answer costs a mistake and restates the rule; a test checks that no rule reminder
contains the correct choice, since one that did would hand the mission over on a wrong
guess.

## Feedback names the rule, never the answer

A wrong click never reveals which district or street was correct. It restates the rule:

> *Dijkstra settles the unsettled district with the smallest tentative distance.*

The one place the feedback goes further is Kruskal, where the two ways of being wrong are
genuinely different and the difference is the algorithm:

- a street that belongs to the tree but is not due yet → *cost order decides when*
- a street that is never taken → *by the time it is reached both ends are already joined,
  so it would close a cycle*

## Heat and stars

Section 2.2 defines two budget kinds and `ScoreManager` keeps them apart, because heat is a
gameplay mechanic and has nothing to do with algorithmic complexity.

| Mission kind | Budget | Heat comes from |
|---|---|---|
| Route mission, non-negative costs (2.1) | `ceil(1.5 × reference optimal cost) + 2` | the travel cost of the streets on the escape route, plus mistakes |
| Everything else, including 2.2 | a mistake count | mistakes only |

Which streets are charged matters, and getting it wrong made Mission 2.1 unwinnable until
the playthrough harness caught it. The budget is sized against **one route**, so only the
streets on that route may be charged. Charging the parent street of every district Dijkstra
settles charges the whole shortest-path tree instead, which is a different quantity
entirely: flawless play cost 24 heat against a capacity of 20. Measuring a single-source
run against a route budget is exactly the unlike-quantity comparison Section 2.3 warns
about. A perfect run now costs 12 of 20.

Mission 2.2 is the case the specification singles out. Its weights are negative and they
stay exactly as they are, because Bellman–Ford's correctness depends on them. Gameplay heat
is computed separately from a penalty that is never negative, and `addTravelHeat` refuses a
negative cost outright so a rebate can never reduce heat.

Stars follow Section 2.3. The 1.25 × reference comparison is kept in integers as
`4 × achieved ≤ 5 × reference`, which avoids a floating-point boundary case at exactly 1.25.
Non-route levels score on correctness and mistakes alone, since Section 2.3 says not to
compare unlike quantities such as path cost, MST weight and maximum-flow value.

## Visual conventions, and why colour is never alone

Section 6.3 gives a colour per state and then forbids relying on it. Every state is drawn
three ways at once:

| State | Colour | Line | Badge |
|---|---|---|---|
| Unvisited / unused | grey | thin solid | — |
| Current | gold | thick solid, thick outline | `<>` |
| Frontier / candidate | blue | dashed | `?` |
| Visited / processed | teal | medium solid | `-` |
| Accepted | green | thick solid | `+` |
| Rejected | red | dotted | `x` |

The two crews in Mission 4.2 get a letter as well as a ring colour — telling two groups
apart is precisely where colour alone would fail. The player's own selections are drawn as
a halo *outside* the algorithm's state outline, so a selection never hides the state
underneath it. The key is drawn on the canvas, so the conventions never need looking up.

Coordinates are fixed for all ten graphs. Zoom, pan, drag-to-create and force-directed
layout are not implemented, as Section 6.3 says they need not be.

## Two typefaces, and why the panel needs the second one

The renderer loads two fonts: a proportional one for prose and a **monospace** one for
anything tabular. `Renderer::drawMono` draws with the second.

The state panel pads its columns with spaces — `TextUtil::padLeft` and `padRight` — which
only lines up if every character is the same width. Drawn proportionally, the adjacency
matrix header collapsed into `VaultMarket DocksBridge TowerAirfield`: the padding was
there, it just measured nothing. The queue contents, the distance table, the in-degree
table and the residual capacities have the same problem in milder form. Prose stays
proportional because it reads better.

Both fonts are found by probing a short list of system paths with `std::fopen` before
handing the path to SFML. SFML prints its own failure message to stderr for every path it
is asked for and misses, so probing first keeps a clean console. If no font is found at
all, the program says so and exits with code 2 rather than drawing an invisible interface.

## Playing the whole campaign without a window

`tests/game/MissionTests.cpp` plays all ten missions start to finish with no window, no
SFML and no human. It builds a `MissionSession` directly and drives it with the same calls
the mouse and keyboard produce.

```sh
mingw32-make run-mission-tests
```

It checks, per mission:

- **Mission content** — the graph is non-empty, the reference answer is non-empty, the
  mission text and the rule reminder are set, the interaction shape matches the algorithm.
- **A perfect run wins.** Submitting the engine's own answer, in order, clears the mission
  with three stars and finishes inside the heat capacity. This is the check that caught
  Mission 2.1.
- **A wrong run loses.** Deliberately wrong clicks register as mistakes, the feedback
  names the rule, and the mission fails once the budget is gone.
- **The feedback never leaks the answer** — no reported line contains the name of the
  district or street that was actually correct.
- **Set missions are editable** before submission and cost nothing until submitted; the
  missing-item and extra-item counts are reported separately.
- **Playback controls** — step, back, run, restart. Stepping to the end and walking back
  returns the identical state, and restart returns the mission to its opening state.
- **Campaign progression** — every mission is open from the start, and stars are recorded
  per mission as they are earned. The campaign used to gate each mission behind the one
  before it; that gate was removed because the ten missions are ten separate pieces of
  coursework, and reaching 5.2 should not require playing nine others first.

The report is generated the same way as the engine's:

```sh
mingw32-make evidence      # writes docs/MISSION_REPORT.txt alongside the engine reports
```

Current result: **68 cases, 469 checks, 0 failures.**

This target, like the engine's, builds **with no SFML include path at all**. That it links
is itself a check: it proves no mission rule has drifted back into a file that draws.

## Looking at the screens

The interface can also be inspected without a person at the keyboard:

```sh
./build/vaultheist.exe --shots docs/screens
```

Every screen renders to an `sf::RenderTexture` and is written out as a PNG — the menu, the
campaign map in two progress states, each interaction shape mid-algorithm, the state panel
showing a queue, a distance table and residual capacities, all three representations of
Mission 1.1, the legend, the instructions, and both result screens. Twenty images, in
`docs/screens/`. The adjacency-matrix alignment bug above was found this way and in no
other.

## Motion, and what it is allowed to say

Everything that moves is driven by one elapsed-time clock that `Game` advances each frame
and hands to the renderer. Nothing counts frames, so the interface runs at the same speed
on a machine that manages 30 fps and one that manages 200, and the screenshot mode can
freeze that clock at a fixed moment to keep its captures reproducible.

The rule applied throughout is that **motion carries meaning rather than decorating**:

| What moves | What it means |
|---|---|
| A district breathes and carries a halo | the algorithm is examining it right now |
| A street's dashes crawl along it | it is a candidate being weighed |
| A rejected street is dotted but still | it has been decided against; it is not live |
| The selected menu row widens and glows | this is what ENTER will do |
| Stars land one at a time on the result screen | the score being counted out, not displayed |
| A quarter-second wipe between screens | the view changed; here is where you are now |

A rejected street is deliberately the one dashed thing that does not move. If everything
dashed also crawled, the line style would be decoration; because only candidates crawl,
movement itself is a third cue on top of Section 6.3's colour and line style.

## The design system

The game is set in a criminal underground operations terminal - the machine a professional
thief would plan an escape on. Every screen is built from the same small set of parts, and
they are defined once, in `Theme.h` and in four functions on `Renderer`, rather than five
times over.

**The palette.** Near-black surfaces lit by a cold cyan, with warm gold held back:

| Role | Colour | Where |
|---|---|---|
| Background | `#080B12` | the whole stage |
| Panel | `#111C2A` | every surface, at 92% opacity |
| Elevated panel | `#172638` | the selected row, the active card |
| Border | `#26374A` | every panel edge that is not lit |
| Primary cyan | `#00D9FF` | headings, selection, live borders |
| Electric blue | `#368BFF` | the frontier state |
| Gold | `#FFC857` | stars, and the one district being examined |
| Green | `#35D07F` | accepted, cleared |
| Red | `#FF4D5A` | rejected, failed |
| Text | `#E8F0F8` / `#8998AA` | primary and secondary |

The discipline that matters is restraint. Cyan on everything is a screensaver; cyan on the
few things that need the eye is what makes those things read. So the surfaces are
desaturated, the borders are dim, and a saturated colour appears only where it carries
meaning. Gold in particular is kept out of the general interface, which is what lets it
mean *earned* on the campaign map and *live* on the graph.

**The surface.** Every panel in the game - menu rows, mission cards, the canvas, the state
panel, the result sheet - is drawn by one function, `Renderer::drawCard`, so all of them
share a shadow, a chamfered outline, one lit segment on the top edge and four registration
brackets. Corners are cut at 45 degrees rather than rounded: a rounded corner reads as a
card in a web page, a cut corner reads as a panel on a machine.

**The type.** Three roles. Tracked capitals for headings and operational labels, through
`drawDisplay`; the proportional face for prose; and the fixed-width face for everything
numeric or tabular - distances, weights, capacities, heat, step counts, the state tables.
The design calls for Inter and JetBrains Mono, and both are probed for at startup, but
neither can be assumed installed and shipping either raises a licensing question a
coursework submission should not have to answer. Failing them the game falls back to Segoe
UI and Cascadia Mono, which are close in proportion and are on every modern Windows
install. No display face is relied on at all: headings are the body face tracked out, which
at heading sizes reads as a machine's labelling rather than as prose.

**The backdrop.** Eight layers, back to front: a gradient; two cold pools of light drifting
on periods that do not divide into one another; a technical grid, every fourth line
brighter; an abstract network of eighteen nodes with packets travelling the links between
them; a scan sweep that crosses the screen once every twenty-two seconds; scan lines;
digital noise; and the vignette.

Every node position, every packet and every speck comes from its own index rather than from
a random generator, so two runs of the game look identical and a screenshot taken after a
change can be compared with one taken before it.

Two things in there are worth recording, because both were measured rather than assumed.

The light is one 512 x 512 image of a radial falloff, built once at startup and then
stretched and tinted wherever light is needed. Stacking filled circles also works, but a
pool 400 units across needs about forty of them before the rings stop showing, and that is
a great deal of overdraw every frame for a worse picture.

The scan lines are a four-pixel repeating texture stretched over the stage, not two hundred
thin lines. Drawn as lines they cost **three milliseconds of an eight millisecond frame** -
a thin blended quad is not cheap under 8x multisampling, and two hundred of them are not
cheap at all. As one texture they cost almost nothing. With that change the heaviest screen
renders in 6.2 ms at 1920 x 1080: **161 fps against a 60 fps cap**.

## Resolution: two coordinate systems

Everything in this layer is positioned in **layout units** - a fixed 1280 x 800 space the
whole interface was authored in. Section 6.3 rules out zoom and pan, which is what makes a
fixed space workable at all. The window is **1920 x 1080**, and an `sf::View` maps one onto
the other. Nothing between the two is stretched, because the view fits the layout's height
and lets the width fall where the window's aspect ratio puts it; at 16:9 that leaves about
seventy units of extra room either side, which the backdrop fills rather than letterboxing
the picture with black bars.

Three things follow from that, and each had to be dealt with:

**The mouse arrives in pixels.** `Renderer::vertexAt` and `edgeAt` test against layout
coordinates, so every click and every hover goes through `window.mapPixelToCoords` first.
Without that step the hit test is out by the full-HD scale factor and nothing on the canvas
can be clicked.

**Text would go soft.** One layout unit is 1.35 real pixels, so a face rasterised at its
nominal size has to be magnified to fit, and every edge blurs. Instead the four text helpers
in `Renderer` ask the face for glyphs at **three times** the requested size and scale the
`sf::Text` back down by the same factor. The glyph lands on exactly the coordinate it was
asked for, but rasterised with three times the detail, so the view has something to
downsample rather than something to stretch. Measurements - `textWidth`, and the bounds the
centring helper uses - come back in oversampled units and are divided out.

**Edges would staircase.** Every district is a circle and every street a rotated rectangle,
so the window asks its context for 8x multisampling. That has to be requested when the
context is created; it cannot be switched on afterwards.

The screenshot mode takes a different road to the same place, and the reason is worth
recording. Asking a `RenderTexture` for the same multisampling works and looks identical -
but it broke reproducibility. Two runs of `--shots`, same frozen clock, same everything,
produced files with different checksums, because resolving a multisampled buffer on this
driver does not round every sample the same way twice. So captures are **supersampled**
instead: drawn at twice the width and twice the height with no multisampling, then averaged
down 2x2. That is deterministic, because it is integer arithmetic on pixels, and it
anti-aliases the insides of glyphs as well, which multisampling does not touch. It costs
about a second a frame, which no player ever waits on, because this mode does not run
during play.

The backdrop's gradients - the sky, the flames and the vignette - are drawn as triangle
strips with a colour at each corner rather than as stacks of flat rectangles. Sixty-four
bands across eight hundred units is fine at 1280 x 800 and shows countable steps once the
picture is magnified; interpolating across a quad has no steps in it and costs one draw
instead of sixty-four. The heaviest screen, backdrop and all, measures 6.2 ms a frame at
1920 x 1080 with 8x multisampling - 161 fps against a 60 fps cap.

## Sound

There is a soundtrack, and no audio file ships with the project. Both the music and the
seven interface cues are generated from oscillators when the game starts, packed into a
RIFF/WAVE image in memory and handed to SFML. That keeps the single-executable property
the build works for, and it avoids attaching someone else's recording to a piece of
coursework.

The music is a twenty-seven second loop at 72 BPM: a three-voice detuned pad over `Am - F -
C - G`, a plucked bass on beats one, three and the push before the bar turns, a pentatonic
arpeggio through a dotted-eighth delay that enters only in the second half, filtered noise
on the off-beats, and a slow sub underneath. The loop is a whole number of beats long and
its last twelve milliseconds cross-fade into its first, so the loop point is inaudible.

The cues each have their own shape rather than being one blip at different pitches - a
rising fifth for a correct answer, a falling filtered rasp for a mistake, a minor-seventh
arpeggio when a mission clears and the same figure downward when it fails.

`M` mutes the music, `N` the effects. A machine with no audio device plays nothing and the
game runs normally; `AudioEngine::available()` reports which happened.

To hear the music without playing the game:

```sh
./build/vaultheist.exe --audio-dump heist.wav
```

That mode exists because synthesis is easy to get subtly wrong - a loop that clicks, a mix
that clips, a buffer that is silent - and none of that is visible in code review.

## Known limitations

- The campaign does not persist between runs: stars are held in memory, so closing the
  window resets progress. Nothing in the specification asks for a save file.
- Run has one speed, 0.55 s per state. `AnimationController::setInterval` exists but no key
  is bound to it.
- The music is one loop. There is no second track and no change of mood between acts.
- The layout is a fixed 1280 × 800 and does not reflow. The window is full HD and an
  `sf::View` maps one onto the other, so the picture is drawn at 1920 × 1080 real pixels and
  resizing the window only changes how much backdrop is visible either side of it - but the
  ten graphs are still laid out for exactly that canvas, and nothing rearranges itself.
- Missions 4.1 and 4.2 present only their successful cases: a DAG that can be ordered and
  a crew that can be split. Section 3 allows either the success or the failure case, and
  the engine handles both - a directed cycle makes Kahn return fewer than V jobs, and an
  odd cycle makes the two-colouring fail - but the player never meets a city where that
  happens. The test suite does.
