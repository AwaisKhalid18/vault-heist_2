# The Engine — Partner 1 (Awais)

Everything under `include/core/`, `src/core/` and `tests/`. No file in this layer includes
an SFML header or anything from `include/game/`.

## Why the layers are split this way

Section 4.1 asks that algorithm logic stay independent of the graphical interface, and
Section 6.1 asks that the interface display algorithm state rather than only the final
answer. Those two requirements pull against each other unless the state is made into data.

So every algorithm here has the same shape:

```cpp
AlgoResult f(const Graph& graph, <parameters>, AlgoTrace& trace);
```

It computes the answer and, as it goes, appends plain records to the trace. It never draws
and never learns what a colour is. The game layer plays the trace back; it never recomputes
anything. `Validator` then re-checks the result against the graph, independently of both.

An `AlgoStep` holds a **complete snapshot** of the visual state rather than a delta. That
costs a little memory — O(V + E) per step on graphs with at most a dozen districts — and
buys two things the game needs for free: the player can scrub to any step, and Restart is
just "go back to step 0".

## Representations

`Graph` is the Section 4.3 model with one deliberate choice: the adjacency list stores
**edge ids**, not neighbour ids.

```cpp
const IntArray& bucket = graph.outgoing(v);
int edgeId   = bucket.at(i);
int neighbour = graph.other(edgeId, v);
```

An algorithm that arrives at a neighbour through an edge id still holds that edge's weight,
capacity and identity. That is what lets Kruskal report *which* streets it chose and lets
the renderer highlight exactly those streets. Storing neighbour ids would have forced a
second lookup for every weight and made multi-edges ambiguous.

An undirected edge is stored once and listed in the buckets of both endpoints, so traversal
can cross it from either end. A one-way edge is listed only in its from-bucket; a parallel
`incoming` list exists because Kahn's algorithm needs an in-degree and Edmonds–Karp needs
to find the reverse residual edge.

The three representations Mission 1.1 compares:

| Representation | Space | Neighbours of v | Is (u,v) an edge? | Used by |
|---|---|---|---|---|
| Adjacency list | O(V + E) | O(deg v) | O(deg u) | every algorithm here |
| Adjacency matrix | O(V²) whether or not the edges exist | O(V) | O(1) | the Mission 1.1 display |
| Edge list | O(E) | O(E) | O(E) | Kruskal, Bellman–Ford |

The campaign graphs are sparse, which is why the adjacency list is the engine's working
representation. Bellman–Ford walks the edge list because it relaxes every edge each pass and
has no use for per-vertex buckets; Kruskal does the same because its first act is to sort.

## Containers

The STL is not available, so `include/core/ds/` holds the structures the complexity bounds
assume.

| Container | Operations | Cost | Used by |
|---|---|---|---|
| `DynArray<T>` | append, index, deep copy | amortised O(1) append, by capacity doubling | everywhere |
| `IntQueue` | enqueue, dequeue, peekAt | O(1), circular buffer | BFS, Kahn, bipartite, Edmonds–Karp |
| `IntStack` | push, pop, peekAt | O(1) | DFS |
| `MinHeap` | push, popMin | O(log n) | Dijkstra, Prim |
| `UnionFind` | find, unite | near-constant amortised, with path compression and union by rank | Kruskal, MST validation |

`peekAt` exists on the queue and the stack only so the state panel can read the frontier in
order without consuming it — showing the algorithm's state is a requirement, not a nicety.

## Algorithms and complexity

V vertices, E edges, adjacency-list representation, binary heap as above.

| Algorithm | Time | Space beyond the graph | Key condition |
|---|---|---|---|
| BFS | O(V + E) | O(V) | gives a fewest-edges path only when edges are treated as unweighted |
| DFS | O(V + E) | O(V) | iterative, so the stack is visible and cannot overflow |
| Connected components | O(V + E) | O(V) | undirected |
| Undirected cycle detection | O(V + E) | O(V) | the entry edge is skipped by id, so parallel edges count as a cycle |
| Dijkstra | O((V + E) log V) | O(V + E) heap entries | **all weights must be non-negative**; refused otherwise |
| Bellman–Ford | O(V E) | O(V) | detects a negative cycle only if reachable from the source |
| Kruskal + Union-Find | O(E log E) | O(V) | dominated by the edge sort |
| Prim | O(E log V) | O(V + E) | connected, undirected, weighted |
| Kahn topological sort | O(V + E) | O(V) | directed acyclic; a short output *is* the cycle proof |
| Bipartite BFS | O(V + E) | O(V) | undirected; a conflict means an odd cycle |
| Bridges / articulation | O(V + E) | O(V) | undirected only |
| Edmonds–Karp | O(V E²) | O(V + E) | BFS augmenting paths; reverse residual edges essential |

Each bound assumes the adjacency list and the stated priority queue. `MinHeap` entries are
pushed lazily rather than decreased in place, so Dijkstra and Prim may hold up to O(E)
entries; the log factor is over that, which is still O(log V) since E ≤ V².

### Three places the reasoning matters

**Dijkstra refuses negative weights.** It settles a vertex permanently the moment that
vertex leaves the heap. A negative edge found later could reduce a settled distance, so the
answer would be wrong — and plausibly wrong, which is worse. `dijkstra()` checks first and
returns `success = false` with the offending streets marked.

**Bellman–Ford's V-th pass is the cycle test.** V−1 passes suffice because a shortest path
uses at most V−1 edges. If a V-th pass still improves something, that improvement came from
going round a loop, so the loop has negative total cost. The cycle is recovered by stepping
back V times from the witness, which lands certainly inside it, then walking once round.

**Low-link gives bridges and cut vertices from one DFS.** `disc[v]` is when DFS first
reached v; `low[v]` is the smallest `disc` reachable from v's subtree using tree edges plus
at most one back edge. A tree edge (v, child) with `low[child] > disc[v]` is a bridge; a
non-root v with a child where `low[child] >= disc[v]` is a cut vertex; the root is a cut
vertex exactly when it has two or more DFS children. The implementation is iterative, and
does the post-visit fold when a child's frame is popped — the explicit-stack equivalent of
the work after a recursive call returns.

## Known limitations

- `Graph::degree` and `Graph::matrixAt` scan the edge list, O(E) each. They are used for
  the Mission 1.1 display and in validation, never inside an algorithm's inner loop, so
  they do not affect any bound in the table above.
- `DynArray::contains` is a linear scan. It is used only on result lists of at most E
  elements during validation.
- `MinHeap` uses lazy deletion rather than decrease-key. On a dense graph a real
  decrease-key with an index would hold fewer entries; on the campaign's sparse graphs it
  would be more bookkeeping for no measurable gain.
- MST on a graph containing one-way streets treats every street as two-way, since a
  minimum spanning tree is defined for undirected graphs. The campaign does not pose that
  combination.
