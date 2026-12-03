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

Owns everything under `deliverable_2/include/game/`, `deliverable_2/src/game/` and
`deliverable_2/src/main.cpp`. Consumes the engine only through `GraphAlgorithms`,
`AlgoTrace` and `Validator`; never reimplements an algorithm.

| Spec module | Files | Responsibility |
|-------------|-------|----------------|
| LevelManager | `include/game/LevelManager.h`, `src/game/LevelManager.cpp` | The ten fixed campaign graphs with fixed coordinates, mission text and reference outcomes |
| Renderer | `include/game/Renderer.h`, `src/game/Renderer.cpp` | Vertices, edges, labels, highlights; Section 6.3 colour **plus** a second non-colour cue |
| StatePanel | `include/game/StatePanel.h`, `src/game/StatePanel.cpp` | Queue, stack, distance table, selected edges, flow values |
| ScoreManager | `include/game/ScoreManager.h`, `src/game/ScoreManager.cpp` | Heat, mistakes, heat capacity formula, stars |
| Animation Controller | `include/game/AnimationController.h` | Steps through the `AlgoTrace` the engine returns |
| Level Controller + screens | `include/game/Game.h`, `src/game/Game.cpp`, `src/main.cpp` | Main menu, campaign map, level screen, result view; Run / Step / Restart; vertex and edge selection |

**Deliverables covered:** Section 2 (heat, scoring), Section 3 (ten missions), Section 6
(screens, controls, visual conventions), Section 4.2 rows LevelManager / Renderer /
StatePanel / ScoreManager / Animation Controller.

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
