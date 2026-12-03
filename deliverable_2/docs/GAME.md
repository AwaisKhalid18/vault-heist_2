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

Ten missions, six shapes. Each mission uses the one that matches the decision its algorithm
actually makes.

| Shape | Missions | The player does |
|---|---|---|
| Vertex sequence | 1.2, 2.1, 4.1 | clicks districts in the order the algorithm settles them |
| Edge sequence | 3.1, 3.2 | clicks streets in the order the algorithm accepts them |
| Vertex set | 1.1, 2.2 | clicks a set of districts, then submits |
| Edge set | 5.2 | clicks a set of streets, then submits |
| Critical set | 5.1 | clicks both districts and streets, then submits |
| Two-colour | 4.2 | clicks a district to flip it between the two crews |

Set answers are editable: clicking something again takes it back. An honest mistake while
assembling a set is not the same as a wrong answer, so only submitting can cost a mistake.
A submitted set is wrong in both directions — missing items and extra items are counted and
reported separately, because under-selecting and over-selecting are different errors.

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
| Route mission, non-negative costs (2.1) | `ceil(1.5 × reference optimal cost) + 2` | the travel cost of each street crossed, plus mistakes |
| Everything else, including 2.2 | a mistake count | mistakes only |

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

## Known limitations

- The campaign does not persist between runs: stars are held in memory, so closing the
  window resets progress. Nothing in the specification asks for a save file.
- Run has one speed, 0.55 s per state. `AnimationController::setInterval` exists but no key
  is bound to it.
- The window is a fixed 1280 × 800 and does not reflow. The ten graphs are laid out for
  exactly that canvas.
- Mission 1.2 asks the player for the BFS order only. The component count and the presence
  of a cycle are computed by the engine and shown, but are not themselves clickable
  questions.
