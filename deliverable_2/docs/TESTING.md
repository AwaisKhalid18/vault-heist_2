# Test Checklist — Engine

Run it:

```sh
mingw32-make tests
./build/engine_tests.exe              # the Section 7 test matrix
./build/engine_tests.exe --evidence   # the Section 7.2 execution evidence
```

The committed output of those two commands is [`TEST_REPORT.txt`](TEST_REPORT.txt) and
[`EXECUTION_EVIDENCE.txt`](EXECUTION_EVIDENCE.txt). The report is generated, not written by
hand: every case prints its input, its expected output and its actual output whether it
passes or fails, and then the Section 7.1 invariants as re-checked by `Validator`.

Current status: **30 cases, 183 checks, 0 failures.**

The test program links the engine only. It never includes an SFML header or anything from
`include/game/`, which is the practical proof that Section 4.1's separation holds — if an
algorithm had picked up a dependency on the interface, this build would fail.

## Section 7 matrix

| Algorithm / feature | Minimum test cases required | Covered by |
|---|---|---|
| BFS / DFS | connected graph, disconnected graph, single vertex; verify reachable vertices and valid traversal | Cases 2–7 |
| Components / cycle detection | multiple components; tree with no cycle; graph containing a cycle | Cases 8–11 |
| Dijkstra | multiple candidate paths, unreachable vertex, zero-weight edge; reject negative weights | Cases 12–14 |
| Bellman–Ford | negative edge without negative cycle; source-reachable negative cycle; unreachable negative cycle | Cases 15–17 |
| MST | connected graph, equal-weight edges; verify V−1 edges, connectivity and acyclicity | Cases 18–20 |
| Topological sort | DAG with multiple valid orders; directed graph with a cycle | Cases 21–23 |
| Bipartite check | tree or even cycle; odd cycle | Cases 24–26 |
| Bridges / articulation | path graph, simple cycle, graph with no cut vertex | Cases 27–29 |
| Maximum flow | small network with multiple augmenting paths; verify capacity constraints and min-cut equality | Cases 30–31 |
| Containers | growth, FIFO/LIFO order, heap order, Union-Find set counting | Case 1 |

Beyond the required minimum, three cases exist because they are where an implementation is
most likely to be quietly wrong rather than obviously broken:

- **Dijkstra refuses a negative weight.** Section 5.1 says it must not be used on such a
  graph. Returning a plausible wrong number would be worse than failing, so the test asserts
  the refusal.
- **Bellman–Ford ignores an unreachable negative cycle.** The cycle is present in the graph
  and has total cost −4, but no path leads to it from the source, so it must not be
  reported.
- **Kahn refuses an undirected graph.** A topological order is defined for directed acyclic
  graphs, not arbitrary graphs.

## What the validator re-checks (Section 7.1)

`Validator` does not consult the algorithm's internals. It re-derives reachability,
component counts and acyclicity from the graph itself, then asks whether the claimed result
is consistent with it.

| Invariant | How it is checked |
|---|---|
| Traversal: each reachable vertex visited at most once; parent links are real edges | Occurrence count per vertex; each parent link looked up in the edge list and confirmed to join those two vertices; reached set compared with the validator's own sweep |
| Shortest path: route valid, total weight equals reported distance | The route is walked edge by edge, one-way directions respected, and the weights summed; additionally no edge may still reduce any distance, which is what makes the distances optimal rather than merely consistent |
| MST: V−1 edges, connected, acyclic; Kruskal and Prim agree | Edge count against V − components; a fresh Union-Find for acyclicity; both algorithms run independently and their totals compared |
| Topological order: u before v for every edge (u, v) | Position table, then every directed edge tested |
| Bipartite: no edge joins two vertices of one colour | Every edge tested; when the answer is "not bipartite", the returned witness is checked for odd length |
| Bridges / articulation: verify by removal and recount | Every edge removed in turn and components recounted, and every vertex likewise — in **both** directions, so a missed bridge fails as surely as an invented one |
| Maximum flow: capacities, conservation, min-cut equality | Per-edge bounds; net flow zero at every vertex but source and sink; arrival at the sink equal to the reported value; every cut edge running the right way and full; cut capacity equal to the flow |
| Trace is displayable | Every state sized to the graph, using only codes the renderer knows, each carrying a message |

## Hand-worked graphs

Each graph in `tests/TestGraphs.h` exists to exercise one named condition. A randomised set
is useful but, as Section 7 notes, does not replace chosen edge cases — so these are chosen.

| Graph | Exercises |
|---|---|
| `connectedCity` | the ordinary connected, undirected, weighted case |
| `splitCity` | disconnected traversal, component counting, minimum spanning forest |
| `lonelyDistrict` | a single vertex and no edges |
| `pathGraph` | a tree: no cycle, every edge a bridge, every internal vertex a cut vertex |
| `evenCycle` | no bridge, no cut vertex, bipartite |
| `oddCycle` | not bipartite |
| `barbell` | exactly one bridge and exactly two cut vertices |
| `dijkstraNetwork` | two candidate routes, a zero-weight edge, an unreachable vertex |
| `negativeTolls` | a negative edge with no negative cycle |
| `reachableNegativeCycle` | a negative cycle the source can reach |
| `unreachableNegativeCycle` | a negative cycle the source cannot reach |
| `equalWeights` | every edge the same weight, so any spanning tree is minimum |
| `heistPlan` | a DAG with more than one valid order |
| `circularPlan` | a directed cycle, so no order exists |
| `flowNetwork` | three augmenting paths, the third needing the middle edge |
