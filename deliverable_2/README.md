# Vault Heist: The Escape Network

Deliverable 02 — a graph-algorithms game prototype for Design and Analysis of Algorithms.

The thief is out of the vault and the city alarm is live. Districts are vertices, streets are
edges, edge weights are travel costs, directions are one-way streets and capacities are what a
route can carry. Ten missions across five acts each hand the player one algorithm and make
them drive it.

> Build, run and controls: see **Getting started** below.
> Who built what: see [`docs/WORK_DIVISION.md`](docs/WORK_DIVISION.md).

## Getting started

Requirements: a C++17 compiler (MSYS2 UCRT g++ 16 was used) and, for the playable campaign,
SFML 3.

```sh
# engine only — no SFML required
mingw32-make tests
./build/engine_tests.exe

# playable campaign
mingw32-make game
./build/vaultheist.exe
```

## Project structure

```
deliverable_2/
  include/core/      engine headers   — no GUI reference anywhere  (Awais)
    ds/              hand-written STL-free containers
  include/game/      game-layer headers                            (Ali)
  src/core/          engine implementation                         (Awais)
  src/game/          renderer, panels, scoring, screens            (Ali)
  src/main.cpp       entry point                                   (Ali)
  tests/             engine test suite                             (Awais)
  docs/              work division, test report, complexity notes
```

## The engine

All ten algorithms, the hand-written containers, the graph model and the independent
validator are documented in [`docs/ENGINE.md`](docs/ENGINE.md), together with the
complexity table and the reasoning behind the three choices most likely to be asked about.
The test checklist is in [`docs/TESTING.md`](docs/TESTING.md).

## Constraints

C++ only. No STL: every container used by the engine is hand-written in
`include/core/ds/`. No global variables and no `enum`s. `std::string`, `<cmath>`,
`<cstdlib>` and SFML utility types are permitted and used.
