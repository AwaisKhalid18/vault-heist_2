# Vault Heist: The Escape Network

Deliverable 02 — a graph-algorithms game prototype for Design and Analysis of Algorithms.

The thief is out of the vault and the city alarm is live. Districts are vertices, streets
are edges, edge weights are travel costs, directions are one-way streets and capacities are
what a route can carry. Ten missions across five acts each hand the player one algorithm
and ask them to drive it — not to watch it run, but to make the choice it would make, one
step at a time.

Written in C++ with no STL. Every container the engine uses is hand-written.

---

## Getting started

Requirements: a C++17 compiler (built and tested with MSYS2 UCRT64 g++ 16.1.0) and, for the
playable campaign, SFML 3.

```sh
cd deliverable_2

# the engine on its own — no SFML needed at all
mingw32-make run-tests

# the playable campaign
mingw32-make game
./build/vaultheist.exe
```

If SFML lives somewhere other than `C:/msys64/ucrt64`, point the build at it:

```sh
mingw32-make game SFML_DIR=/your/sfml
```

The game links statically, so `build/vaultheist.exe` is one self-contained file with no
DLLs to chase.

### Controls

| Key | Action |
|---|---|
| `SPACE` | **Step** — show the next meaningful algorithm state |
| `R` | **Run** — play the algorithm through to completion |
| `BACKSPACE` | **Restart** — return the mission to its opening state |
| `LEFT` / `RIGHT` | walk back and forth through the recorded states |
| Mouse click | select a district or a street, as the mission asks |
| `ENTER` | submit, on the missions that ask for a whole set |
| `TAB` | Mission 1.1: switch between adjacency list, matrix and edge list |
| `ESC` | back to the campaign map |

---

## The campaign

| Level | Mission | Algorithm | What the player does |
|---|---|---|---|
| 1.1 | Map the City | adjacency list / matrix / edge list | reads degrees off whichever representation suits |
| 1.2 | Scout the Districts | BFS | clicks districts in dequeue order |
| 2.1 | Fastest Escape | Dijkstra | clicks districts in settle order |
| 2.2 | Toll Trap | Bellman–Ford | runs the passes, then names the negative loop |
| 3.1 | Build the Tunnel | Kruskal + Union-Find | clicks streets in acceptance order |
| 3.2 | Power the District | Prim | clicks the cheapest crossing street each time |
| 4.1 | Schedule the Heist | Kahn topological sort | clicks jobs in a valid order |
| 4.2 | Crew Assignment | bipartite BFS | splits the crew in two |
| 5.1 | Find the Weak Point | bridges and articulation points | names the critical districts and streets |
| 5.2 | Escape Capacity | Edmonds–Karp | sends the flow, then names the minimum cut |

---

## Project structure

```
deliverable_2/
  include/core/      engine headers — no GUI reference anywhere        (Awais)
    ds/              hand-written STL-free containers
  include/game/      game-layer headers                                 (Ali)
  src/core/          engine implementation                              (Awais)
  src/game/          renderer, panel, scoring, levels, screens          (Ali)
  src/main.cpp       entry point                                        (Ali)
  tests/             engine test suite                                  (Awais)
  docs/              work division, engine notes, game notes, test report
  Makefile
```

## Documentation

| Document | What is in it |
|---|---|
| [`docs/WORK_DIVISION.md`](docs/WORK_DIVISION.md) | the two-partner split, the branch model, the contract between the layers |
| [`docs/ENGINE.md`](docs/ENGINE.md) | graph representations, containers, the full complexity table, and the reasoning behind the awkward parts |
| [`docs/GAME.md`](docs/GAME.md) | screens, controls, the six interaction shapes, heat and stars, visual conventions |
| [`docs/TESTING.md`](docs/TESTING.md) | the Section 7 test matrix and what the validator re-checks |
| [`docs/TEST_REPORT.txt`](docs/TEST_REPORT.txt) | generated: 30 cases, 183 checks, 0 failures |
| [`docs/EXECUTION_EVIDENCE.txt`](docs/EXECUTION_EVIDENCE.txt) | generated: one complete execution per algorithm, Section 7.2 |

Both generated files come straight out of the test binary:

```sh
mingw32-make evidence
```

---

## How it is put together

Algorithm logic is kept independent of the interface, as Section 4.1 requires, and the
interface displays the algorithm's state rather than only its answer, as Section 6.1
requires. One device satisfies both: every algorithm appends plain data records to an
`AlgoTrace` as it runs and returns an `AlgoResult`.

```
GraphAlgorithms::dijkstra(graph, source, target, trace)  ->  AlgoResult
AlgoTrace[i] = { message, kind, focusVertex, focusEdge,
                 vertexState[], edgeState[], auxValues[], auxList[] }
Validator::checkShortestPath(graph, source, target, result)  ->  ValidationReport
```

The engine never draws and never learns what a colour is. The game layer plays the trace
back and never recomputes anything. `Validator` re-derives what it needs from the graph
itself and checks the result independently of both.

There is no answer key in this project. A level's reference answer is the output of a real
engine run on that level's own graph, computed when the campaign is built — which is what
Section 7.2 means when it asks the demonstration to establish that the algorithm is
executing rather than displaying a stored answer.

## Constraints honoured

- C++ only; **no STL** — no `vector`, `list`, `map`, `stack`, `queue`, `set`, no
  `<algorithm>`. `DynArray`, `IntQueue`, `IntStack`, `MinHeap` and `UnionFind` are all
  hand-written in `include/core/ds/`.
- `std::string` is used for text, `<cmath>` and `<cstdlib>` where needed — all permitted.
- **No global variables and no `enum`s.** Named constants are `static constexpr` members of
  a class, which is a class-scoped constant rather than a global.
- SFML types appear only in the game layer. No engine file includes an SFML header, and the
  `tests` target proves it by linking the engine with no SFML present at all.

One thing worth stating plainly rather than leaving to be discovered: SFML 3's event loop
has the signature `std::optional<sf::Event> pollEvent()`, so `std::optional` appears once,
in `Game::run`. It is not a container and not avoidable without abandoning SFML 3's event
API; every container in the project is still hand-written. The whole engine, where the data
structures actually live, compiles and is tested without SFML or `<optional>` present.
