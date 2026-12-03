# Work Division — Deliverable 02: Vault Heist, The Escape Network

Two partners, two branches, one integration point. The split follows the module table in
Section 4.2 of the specification, cut along the architectural seam the specification itself
demands: **algorithm logic must stay independent of the graphical interface**.

| Partner | Branch | Layer |
|---------|--------|-------|
| Partner 1 — Awais | `awais` | Core engine: data structures, graph model, all ten algorithms, validator, test suite |
| Partner 2 — Ali   | `ali`   | Game layer: level data, rendering, state panel, scoring, screens, input |

`ali` is branched from `awais` so the game layer compiles against the finished engine
headers. Both branches merge into `main` for submission.

---

## Partner 1 — Awais (branch `awais`)

Owns everything under `deliverable_2/include/core/`, `deliverable_2/src/core/` and
`deliverable_2/tests/`. Nothing in this layer includes SFML or any rendering header, so the
whole engine builds and is tested as a plain console program.

| Spec module | Files | Responsibility |
|-------------|-------|----------------|
| (foundation) | `include/core/ds/*.h` | Hand-written, STL-free containers: `DynArray<T>`, `IntQueue`, `IntStack`, `MinHeap`, `UnionFind` |
| Graph | `include/core/Graph.h`, `src/core/Graph.cpp` | Vertices, edges, weights, directions, capacities, adjacency list; adjacency-matrix and edge-list views for Level 1.1 |
| (foundation) | `include/core/AlgoTrace.h`, `src/core/AlgoTrace.cpp` | `AlgoStep` / `AlgoTrace` / `AlgoResult` — the GUI-independent state records every algorithm emits |
| GraphAlgorithms | `include/core/GraphAlgorithms.h`, `src/core/Algo*.cpp` | BFS, DFS, components, undirected cycle detection, Dijkstra, Bellman–Ford, Kruskal + Union-Find, Prim, Kahn topological sort, bipartite BFS, bridges / articulation points, Edmonds–Karp |
| Validator | `include/core/Validator.h`, `src/core/Validator.cpp` | Re-checks every result against the Section 7.1 invariants, independently of the algorithm that produced it and independently of the GUI |
| (testing) | `tests/TestMain.cpp`, `tests/TestCases.cpp` | Section 7 test matrix: inputs, expected outputs, actual outputs |

**Deliverables covered:** Section 5 (all algorithms + complexity), Section 7 (testing,
validation, execution evidence), Section 4.2 rows Graph / GraphAlgorithms / Validator.

### Awais's commit sequence

1. `chore: project scaffold, build files and work division`
2. `feat(core/ds): STL-free container library`
3. `feat(core/graph): graph model with adjacency list, matrix and edge-list views`
4. `feat(core/trace): GUI-independent algorithm state records`
5. `feat(core/algo): BFS, DFS, components and undirected cycle detection`
6. `feat(core/algo): Dijkstra and Bellman-Ford shortest paths`
7. `feat(core/algo): Kruskal with Union-Find, and Prim`
8. `feat(core/algo): Kahn topological sort and bipartite BFS`
9. `feat(core/algo): bridges and articulation points`
10. `feat(core/algo): Edmonds-Karp maximum flow and minimum cut`
11. `feat(core/validator): independent result validation`
12. `test(core): algorithm test suite and test report`
13. `docs: engine documentation and complexity table`

---

## Partner 2 — Ali (branch `ali`)

Owns everything under `deliverable_2/include/game/`, `deliverable_2/src/game/`,
`deliverable_2/tests/game/` and `deliverable_2/src/main.cpp`. Consumes the engine only
through `GraphAlgorithms`, `AlgoTrace` and `Validator`; never reimplements an algorithm.

| Spec module | Files | Responsibility |
|-------------|-------|----------------|
| LevelManager | `include/game/LevelManager.h`, `src/game/LevelManager.cpp` | The ten fixed campaign graphs with fixed coordinates, mission text and reference outcomes |
| Renderer | `include/game/Renderer.h`, `src/game/Renderer.cpp` | Vertices, edges, labels, highlights; Section 6.3 colour **plus** a second non-colour cue |
| StatePanel | `include/game/StatePanel.h`, `src/game/StatePanel.cpp` | Queue, stack, distance table, selected edges, flow values |
| ScoreManager | `include/game/ScoreManager.h`, `src/game/ScoreManager.cpp` | Heat, mistakes, heat capacity formula, stars |
| Animation Controller | `include/game/AnimationController.h` | Steps through the `AlgoTrace` the engine returns |
| Level Controller | `include/game/MissionSession.h`, `src/game/MissionSession.cpp` | Every mission rule: what a click means, when it is a mistake, the feedback line, win and loss. No SFML, so it is testable without a window |
| Screens | `include/game/Game.h`, `src/game/Game.cpp`, `src/game/GameScreens.cpp`, `src/main.cpp` | Main menu, campaign map, level screen, result view, instructions; Run / Step / Restart; window, keyboard and mouse |
| (theme) | `include/game/Theme.h`, `include/game/CanvasOverlay.h` | Section 6.3 colour / line-style / badge table; the overlay record the renderer draws from |
| (testing) | `tests/game/MissionTests.cpp` | Plays all ten missions headless: 62 cases, 429 checks |
| (evidence) | `include/game/Screenshots.h`, `src/game/Screenshots.cpp` | `--shots` mode: renders all sixteen screens to PNG for Section 7.2 evidence |

**Deliverables covered:** Section 2 (heat, scoring), Section 3 (ten missions), Section 6
(screens, controls, visual conventions), Section 4.2 rows LevelManager / Renderer /
StatePanel / ScoreManager / Animation Controller.

### Ali's commit sequence

1. `feat(game/theme): Section 6.3 visual conventions with non-colour cues`
2. `feat(game/levels): ten campaign graphs, missions and reference outcomes`
3. `feat(game/score): heat, mistakes and stars`
4. `feat(game/render): graph canvas with colour, line style and badge`
5. `feat(game/panel): algorithm state panel`
6. `merge: take Awais's max-flow state-table fix into the game branch`
7. `feat(game/anim): animation controller`
8. `feat(game/screens): menu, campaign map, level screen and result view`
9. `build: link SFML 3 statically, and probe for a font quietly`
10. `docs: game layer documentation and README`
11. `docs: state the one std::optional in the project up front`
12. `refactor(game): lift the mission rules out of Game into MissionSession`
13. `test(game): play every mission, without opening a window`
14. `fix(game): Mission 2.1 was unwinnable - heat must come from the route`
15. `feat(game): draw every screen to a PNG, so the interface can be looked at`

Commit 6 is where the engine fix travelled in the direction the branch model expects:
Awais corrected Edmonds-Karp's final state record on `awais`, and `ali` merged it rather
than patching a copy.

Commits 12 to 15 are one piece of work. Lifting the rules out of the window layer is what
made the campaign playable by a test program; that test program then found Mission 2.1 to
be unwinnable, which no amount of reading the code had revealed.

---

## The contract between the two layers

The game layer calls an engine entry point, receives an `AlgoResult` plus an `AlgoTrace`,
and does nothing but display them. This is the only coupling:

```
GraphAlgorithms::bfs(graph, source, trace)  ->  AlgoResult
AlgoTrace  ->  AlgoStep[i] = { message, kind, focusVertex, focusEdge,
                               vertexState[], edgeState[], auxValues[], auxList[] }
Validator::checkX(graph, result)            ->  ValidationReport
```

`vertexState[]` and `edgeState[]` carry the Section 6.3 state codes (`VisState::UNVISITED`,
`CURRENT`, `FRONTIER`, `VISITED`, `ACCEPTED`, `REJECTED`). The renderer maps a code to a
colour and a second cue; the engine never knows what a colour is.

The seam is checked mechanically rather than trusted. Two test targets exist, and
**neither is given an SFML include path**:

```sh
mingw32-make run-tests           # Awais: 30 cases, 183 checks  — the engine
mingw32-make run-mission-tests   # Ali:   62 cases, 429 checks  — the ten missions
```

The engine target compiling without SFML shows no algorithm has learned about drawing. The
mission target compiling without SFML shows no game rule has drifted into a file that
draws. If either boundary were crossed, the corresponding build would stop.

---

## Project constraints honoured by both partners

- C++ only; **no STL** — no `std::vector`, `list`, `map`, `stack`, `queue`, `set`, no
  `<algorithm>`. Every container in `include/core/ds/` is hand-written.
- `std::string` is permitted and used for text.
- `<cmath>` and `<cstdlib>` are permitted and used where required.
- **No global variables and no `enum`s.** Named constants are `static const int` members of
  a class, which is a class-scoped constant, not a global variable.
- SFML types (`sf::Vector2f`, `sf::Text`, `sf::Color`, `sf::Event`) appear only in the game
  layer, never in the engine.
