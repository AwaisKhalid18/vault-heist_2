# Vault Heist: The Escape Network
## Deliverable 02 — Project Report

**Course:** Design and Analysis of Algorithms

**Partners:** Awais Khalid (core engine) · Ali Muhammad (game layer)

**Repository:** `github.com/AwaisKhalid18/vault-heist_2` — branches `awais`, `ali`, merged into `main`

---

## 1. What was built

A playable graph-algorithms game in C++17 with SFML 3, written without the STL. The thief is
out of the vault and the city alarm is live: districts are vertices, streets are edges, edge
weights are travel costs, directions are one-way streets and capacities are what a route can
carry. Ten missions across five acts each hand the player one algorithm and ask them to
drive it — not to watch it run, but to make the choice the algorithm would make, one step at
a time.

The game is a single self-contained executable, `build/vaultheist.exe`, with no DLLs beside
it. Two console test programs run beside it and need no SFML at all.

| Target | What it does | Result |
|---|---|---|
| `mingw32-make run-tests` | the engine against the Section 7 matrix | 30 cases, 183 checks, 0 failures |
| `mingw32-make run-mission-tests` | all ten missions played through, headless | 68 cases, 469 checks, 0 failures |
| `mingw32-make game` | the playable campaign | 10.5 MB, statically linked |

---

## 2. Architecture

Section 4.1 requires that algorithm logic stay independent of the graphical interface, and
Section 6.1 requires that the interface display the algorithm's *state*, not only its
answer. These pull in opposite directions: the second asks the interface to know a great
deal about what the algorithm is doing, while the first forbids the algorithm from knowing
the interface exists.

One device satisfies both. Every algorithm appends plain data records to an `AlgoTrace` as
it runs, and returns an `AlgoResult`:

```
GraphAlgorithms::dijkstra(graph, source, target, trace)  ->  AlgoResult
AlgoTrace[i] = { message, kind, focusVertex, focusEdge,
                 vertexState[], edgeState[], auxValues[], auxList[] }
Validator::checkShortestPath(graph, source, target, result)  ->  ValidationReport
```

`vertexState[]` and `edgeState[]` carry state codes — `UNUSED`, `CURRENT`, `FRONTIER`,
`VISITED`, `ACCEPTED`, `REJECTED`. The renderer maps a code to a colour, a line style and a
badge. The engine never learns what a colour is. Each step is a full snapshot rather than a
delta, which is what makes stepping *backwards* through a run trivial and exact.

The layering is strict, and only the top layer touches SFML:

```
Game              window, keyboard, mouse, screen switching, drawing   [SFML]
  MissionSession    clicks, mistakes, feedback, win and loss           [no SFML]
    LevelManager    the ten graphs and their reference answers         [no SFML]
    ScoreManager    heat, mistakes, stars                              [no SFML]
      engine        the algorithms                                     [no SFML]
```

The separation is enforced by the build rather than asserted in prose: **neither test target
is given an SFML include path.** If an algorithm picked up a dependency on drawing, or a
game rule drifted into a file that draws, the corresponding build would stop compiling.

**There is no answer key in this project.** A level's reference answer is the output of a
real engine run on that level's own graph, computed when the campaign is built. This is what
Section 7.2 means when it asks the demonstration to establish that the algorithm is
executing rather than displaying a stored answer, and it also means a level's expected
answer cannot drift away from its graph when the graph is edited.

---

## 3. Graph representation

`Graph` stores an adjacency list in which **each bucket holds edge ids, not neighbour ids**.
This is the one representation decision that shaped everything else.

A neighbour id answers "where can I go", but almost every algorithm here needs more: the
weight, the capacity, the direction, or the identity of the street itself so it can be
marked `ACCEPTED` on screen. With edge ids, `graph.edge(id)` answers all of that in one
step. An undirected street is appended to both of its endpoints' buckets, and `other(edge,
v)` returns the far end. Directed graphs additionally keep a reverse adjacency, which is
what Kahn's in-degree count and the residual graph both need.

All three Section 3 views are produced from that one structure:

| View | Cost | Where it is used |
|---|---|---|
| Adjacency list | O(V + E) | every traversal and shortest-path algorithm |
| Adjacency matrix | O(V²) | Mission 1.1, for the comparison itself |
| Edge list | O(E) | Kruskal, whose first act is to sort the streets |

### Containers, all hand-written

The STL is prohibited, so `include/core/ds/` contains the lot:

| Container | Implementation | Used by |
|---|---|---|
| `DynArray<T>` | raw heap block, capacity doubling, deep copy | everything; replaces `std::vector` |
| `IntQueue` | circular buffer, O(1) both ends | BFS, Kahn, Edmonds–Karp |
| `IntStack` | array-backed | iterative DFS, bridges |
| `MinHeap` | binary heap, lazy deletion | Dijkstra, Prim |
| `UnionFind` | path compression + union by rank | Kruskal |

Amortised append is O(1): the doubling policy performs at most 2n element copies across n
appends. `MinHeap` uses lazy deletion rather than a decrease-key operation, so a vertex may
appear more than once and stale entries are discarded when popped — which is why Dijkstra's
bound below is O((V + E) log V) rather than O(V log V + E).

---

## 4. Algorithms and complexity

All twelve entry points are implemented from scratch. V is districts, E is streets.

| Act | Algorithm | Time | Space | Notes |
|---|---|---|---|---|
| 1 | BFS | O(V + E) | O(V) | queue; distance measured in streets crossed |
| 1 | DFS | O(V + E) | O(V) | iterative, explicit stack — no recursion |
| 1 | Connected components | O(V + E) | O(V) | one restart per component |
| 1 | Undirected cycle detection | O(V + E) | O(V) | a visited district reached by a second street |
| 2 | Dijkstra | O((V + E) log V) | O(V + E) | binary heap, lazy deletion |
| 2 | Bellman–Ford | O(V · E) | O(V) | V−1 passes, then one more to detect a negative cycle |
| 3 | Kruskal | O(E log E) | O(V + E) | merge sort on edges, then Union-Find |
| 3 | Prim | O((V + E) log V) | O(V + E) | binary heap keyed on crossing cost |
| 4 | Kahn topological sort | O(V + E) | O(V) | fewer than V jobs out ⇒ a directed cycle |
| 4 | Bipartite check (BFS) | O(V + E) | O(V) | two-colouring; a clash is an odd cycle |
| 5 | Bridges / articulation points | O(V + E) | O(V) | disc/low-link, iterative with a post-visit fold |
| 5 | Edmonds–Karp | O(V · E²) | O(V + E) | BFS augmenting paths; min cut from the residual |

Two conventions the specification fixes and this project follows: **the height of a leaf
node is 1, not 0**, and recursion is avoided where an explicit stack is clearer about what
the algorithm is actually storing — which also lets the state panel show that stack to the
player.

Sorting deserves a note. Kruskal needs the edges in cost order and `std::sort` is
unavailable, so `mergeSortRange` is written out: O(E log E), stable, and stable matters —
equal-cost streets are then taken in a reproducible order, which is what lets a test assert
one exact acceptance sequence instead of "any valid tree".

---

## 5. Gameplay rules

**Heat (Section 2.2).** Two budget kinds, kept apart because heat is a gameplay mechanic and
has nothing to do with algorithmic complexity.

| Mission kind | Budget | Heat from |
|---|---|---|
| Route mission, non-negative costs (2.1) | `ceil(1.5 × reference optimal cost) + 2` | the streets on the escape route, plus mistakes |
| Everything else, including 2.2 | a mistake count | mistakes only |

Mission 2.2 is the case the specification singles out. Its weights are negative and they
stay that way, because Bellman–Ford's correctness depends on them; gameplay heat is computed
separately from a penalty that is never negative, and `addTravelHeat` refuses a negative
cost outright so a rebate cannot reduce heat.

*Which* streets are charged turned out to matter more than expected — see §7.

**Stars (Section 2.3).** The 1.25 × reference comparison is kept in integers as
`4 × achieved ≤ 5 × reference`, avoiding a floating-point boundary case at exactly 1.25.
Non-route levels score on correctness and mistakes alone, since Section 2.3 warns against
comparing unlike quantities such as path cost, MST weight and maximum-flow value.

**Look and sound.** The game is set in a criminal underground operations terminal. One
design system covers every screen: near-black panels lit by a cold cyan, corners chamfered
rather than rounded, tracked capitals for headings, the fixed-width face for everything
numeric. Gold is deliberately kept out of the interface so that it can mean two things when
it appears - a star earned, and the one district the algorithm is examining. The backdrop
is eight layers: a gradient, two drifting pools of light, a technical grid, an abstract
network with packets travelling its links, a scan sweep, scan lines, digital noise and a
vignette. Everything that moves is driven by one elapsed-time clock rather than a frame
counter, so it runs at the same speed whatever the machine renders, and every position in
the backdrop comes from its own index rather than from a random generator, so two runs look
identical. Motion carries meaning rather than decorating: the district being examined
breathes and carries four slowly turning ticks, candidate streets crawl their dashes while
rejected ones stay still, and the result screen counts its stars out one at a time.

The picture is drawn at **1920 x 1080**. The layout itself is a fixed 1280 x 800 space and
an `sf::View` maps one onto the other, so no coordinate in the game depends on the
resolution; clicks are converted back with `mapPixelToCoords`. Two details make the
difference between full HD and an enlarged picture: the context is asked for 8x
multisampling, and glyphs are rasterised at three times their nominal size and scaled back
down, so type is downsampled rather than stretched. Gradients are drawn as triangle strips
with a colour at each corner rather than as stacks of flat rectangles, which have countable
steps at this magnification. The heaviest screen renders in 6.2 ms - 161 fps against a
60 fps cap.

The soundtrack is a twenty-seven second loop generated at run time from oscillators: a pad
on a four-chord progression in A minor, a plucked bass, a pentatonic arpeggio through a
delay line and filtered noise on the off-beats, plus seven short interface cues. `M` mutes
the music and `N` the effects. Generating rather than shipping the audio keeps the
single-executable property and avoids attaching someone else's music to a submission.

**Visual conventions (Section 6.3).** Colour is never the only cue. Every state is drawn
three ways at once — colour, line style, and a badge:

| State | Colour | Line | Badge |
|---|---|---|---|
| Unvisited | grey | thin solid | — |
| Current | gold | thick solid | `<>` |
| Frontier | blue | dashed | `?` |
| Visited | teal | medium solid | `-` |
| Accepted | green | thick solid | `+` |
| Rejected | red | dotted | `x` |

The two crews in Mission 4.2 get a letter as well as a ring colour, since telling two groups
apart is exactly where colour alone fails. Coordinates are fixed for all ten graphs; zoom,
pan, drag-to-create and force-directed layout are not implemented, as Section 6.3 permits.

**Staged missions.** Three missions ask more than one click shape can carry: 1.1 adds a
neighbour and a representation question, 1.2 adds DFS, the component count and a cycle
test, and 2.1 adds reading the route back off the parent links. Their answers come from the
engine when the campaign is built, distractors included.

---

## 6. Testing and validation

Three independent passes, because each catches what the others cannot.

**The engine is checked against invariants, not against itself.** `Validator` re-derives what
it needs from the graph and checks a result without consulting the algorithm that produced
it: a shortest-path tree by relaxing every edge, an MST by counting components after
removal, a topological order by confirming no edge points backwards, a maximum flow by
cutting. An algorithm and its checker agreeing because they share a bug is the failure mode
this design is built to avoid. 30 cases, 183 checks.

**The missions are played.** `tests/game/MissionTests.cpp` opens no window: it drives
`MissionSession` with the same calls the mouse and keyboard produce, playing all ten
missions to a win and to a loss. It checks that a perfect run clears each mission with three
stars inside the heat budget, that wrong clicks are counted and the feedback names the rule
without naming the answer, that sets stay editable until submitted, and that step / back /
run / restart agree with each other. 68 cases, 469 checks.

**The screens are looked at.** `vaultheist.exe --shots docs/screens` renders all twenty
screens to PNG for inspection. These captures are supersampled rather than multisampled -
drawn at 3840 x 2160 and averaged down 2x2 - because resolving a multisampled buffer is not
bit-identical between runs on this driver, and evidence that changes when nothing changed
is not evidence. Two runs now produce identical files.

Execution evidence for Section 7.2 is generated straight from the test binaries into
`docs/TEST_REPORT.txt`, `docs/EXECUTION_EVIDENCE.txt` and `docs/MISSION_REPORT.txt` by
`mingw32-make evidence`.

---

## 7. Two bugs worth reporting

Both were found by a pass that did not exist when the code was written, which is the point
of reporting them.

**Mission 2.1 was unwinnable.** Heat was charged for the parent street of every district
Dijkstra settles — that is, for the whole shortest-path tree — against a budget sized for a
single route. Flawless play cost 24 heat against a capacity of 20. The engine was correct,
the validator was satisfied, and the mission simply could not be completed by anyone.
Measuring a single-source run against a route budget is precisely the unlike-quantity
comparison Section 2.3 warns about. Only streets on the route are charged now; a perfect run
costs 12 of 20. No amount of reading the code had revealed this; playing it revealed it
immediately.

**Three algorithms were implemented and never reached the player.**
`GraphAlgorithms::dfs`, `connectedComponents` and `detectUndirectedCycle` were written,
tested and documented, and nothing in the game layer ever called them — while Mission 1.2's
own subtitle advertised all three. The fix was the staged-mission mechanism in §5; a test
now asserts that the DFS order genuinely differs from the BFS order, so the follow-up cannot
quietly become a replay of the answer before it.

---

## 8. Limitations

- **Missions 4.1 and 4.2 present only their successful cases** — a DAG that can be ordered, a
  crew that can be split. Section 3 allows either case, and the engine handles both (Kahn
  returns fewer than V jobs on a directed cycle; the two-colouring fails on an odd cycle),
  but the player never meets a city where that happens. The test suite does.
- **Progress is not saved.** Stars live in memory, so closing the window resets the campaign.
  Nothing in the specification asks for a save file.
- **The layout is a fixed 1280 × 800 and does not reflow.** The window is full HD: an
  `sf::View` maps the layout onto 1920 × 1080 real pixels, so the picture is drawn at that
  resolution, but the ten graphs are still laid out for exactly that canvas and nothing
  rearranges itself when the window is resized.
- **Run has one speed** (0.55 s per state). `AnimationController::setInterval` exists, but no
  key is bound to it.
- **The build is Windows-only.** `SFML_DIR` is overridable, but the link line names
  `opengl32`, `gdi32`, `dwrite` and other Windows libraries, because SFML is linked
  statically. A POSIX build would need that list replaced.
- **No hint system.** Section 6 lists it as optional.
- **The mouse-to-district hit test and the SFML event loop are not covered by automated
  tests**, since both live above the SFML line that makes everything below it testable.

---

## 9. Constraints honoured

- **No STL.** No `vector`, `list`, `map`, `set`, `stack`, `queue`, no `<algorithm>`. Every
  container is hand-written in `include/core/ds/`. The whole project includes exactly six
  system headers: `<SFML/Graphics.hpp>`, `<SFML/Audio.hpp>`, `<cmath>`, `<cstdio>`,
  `<iostream>`, `<string>`.
- **No global variables and no `enum`s.** Named constants are `static constexpr` members of a
  class, which is a class-scoped constant rather than a global.
- `std::string` is used for text; `<cmath>` and `<cstdlib>` where required — all permitted.
- **SFML types appear only in the game layer**, and only `sf::Vector2f`, `sf::Text`,
  `sf::Color`, `sf::Event`, the window/shape types needed to draw, and `sf::Sound` /
  `sf::SoundBuffer` for the audio described in section 5.
- **No audio file ships with the project.** SFML's `loadFromSamples()` takes a
  `std::vector` for its channel map, which the rules do not allow, so the generated audio
  is packed into a RIFF/WAVE image in memory by hand and passed to `loadFromMemory()`,
  which takes a plain pointer and a length.
- **The height of a leaf node is 1, not 0.**

One disclosure rather than a discovery: SFML 3's event loop has the signature
`std::optional<sf::Event> pollEvent()`, so `std::optional` appears once, in `Game::run`. It
is not a container and is not avoidable without abandoning SFML 3's event API. The engine,
where the data structures actually live, compiles and is tested without SFML or
`<optional>` present at all.

---

## 10. Work division

| Partner | Branch | Owns | Commits |
|---|---|---|---|
| Awais Khalid | `awais` | `include/core/`, `src/core/`, `tests/` — containers, graph model, all twelve algorithms, validator, engine test suite | 14, plus 6 merges into `main` |
| Ali Muhammad | `ali` | `include/game/`, `src/game/`, `tests/game/`, `src/main.cpp` — levels, mission rules, renderer, state panel, scoring, screens | 21 |

`ali` was branched from `awais` so the game layer compiled against finished engine headers.
One engine correction — Edmonds–Karp's final state record held flow where every other step
held residual capacity — was fixed on `awais` and merged across, rather than patched twice.
Both branches merge into `main`. Full detail in `docs/WORK_DIVISION.md`.
