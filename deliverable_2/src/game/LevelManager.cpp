#include "game/LevelManager.h"
#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include <cmath>

namespace vh {

Question::Question()
    : kind(Question::CHOICE), prompt(""), answer(0), hasTrace(false), explain(""),
      rule("") {}

Level::Level()
    : code(""), actName(""), name(""), concepts(""), briefing(""), method(""), question(""),
      algorithm(AlgorithmKind::NONE), interaction(InteractionKind::VERTEX_SET),
      source(0), target(-1), routeLevel(false), mistakeBudget(3), mistakePenalty(1),
      heatCapacity(3) {}

int Level::targetCount() const {
    int total = graph.vertexCount();   // TWO_COLOUR: every district has to be placed
    if (interaction == InteractionKind::VERTEX_SEQUENCE)   { total = expectedVertexOrder.size(); }
    else if (interaction == InteractionKind::EDGE_SEQUENCE){ total = expectedEdgeOrder.size(); }
    else if (interaction == InteractionKind::VERTEX_SET)   { total = expectedVertexSet.size(); }
    else if (interaction == InteractionKind::EDGE_SET)     { total = expectedEdgeSet.size(); }
    else if (interaction == InteractionKind::CRITICAL_SET) {
        total = expectedVertexSet.size() + expectedEdgeSet.size();
    }

    // A follow-up costs one answer, or one click per district when it is a sequence.
    for (int i = 0; i < followUps.size(); i = i + 1) {
        const Question& q = followUps.at(i);
        total = total + ((q.kind == Question::VERTEX_SEQUENCE) ? q.expectedOrder.size() : 1);
    }
    return total;
}

LevelManager::LevelManager() {
    buildCampaign();
    stars.resize(levels.size(), 0);
    stars.fill(0);
}

void LevelManager::recordStars(int index, int earned) {
    if (earned > stars.at(index)) { stars[index] = earned; }
}

int LevelManager::totalStars() const {
    int sum = 0;
    for (int i = 0; i < stars.size(); i = i + 1) { sum = sum + stars.at(i); }
    return sum;
}

int LevelManager::clearedCount() const {
    int count = 0;
    for (int i = 0; i < stars.size(); i = i + 1) {
        if (stars.at(i) > 0) { count = count + 1; }
    }
    return count;
}

bool LevelManager::isUnlocked(int index) const {
    // Every mission is open from the start.
    //
    // The campaign used to gate them: Act 1 was open and each later mission needed the one
    // before it cleared with at least one star. That is a reasonable rule for a game played
    // for its own sake, and a bad one for this game's actual use - the ten missions are ten
    // separate pieces of coursework, and anyone looking at them, a marker or a partner
    // included, needs to reach Mission 5.2 without first playing nine others.
    //
    // Nothing else changed. Stars are still recorded per mission, clearedCount() and
    // totalStars() still mean what they meant, and the campaign still tracks progress - it
    // simply no longer withholds anything. To put the gate back, restore these two lines:
    //
    //     if (index <= 1) { return true; }
    //     return stars.at(index - 1) > 0;
    //
    (void)index;
    return true;
}

// Runs the engine on the level's own graph and keeps the answer. Nothing in the campaign
// stores a hand-written answer key.
void LevelManager::computeReference(Level& level) {
    AlgoTrace trace;
    AlgoResult result;

    if (level.algorithm == AlgorithmKind::BFS) {
        result = GraphAlgorithms::bfs(level.graph, level.source, trace);
        level.expectedVertexOrder = result.order;
    } else if (level.algorithm == AlgorithmKind::DIJKSTRA) {
        result = GraphAlgorithms::dijkstra(level.graph, level.source, level.target, trace);
        level.expectedVertexOrder = result.order;
    } else if (level.algorithm == AlgorithmKind::BELLMAN_FORD) {
        result = GraphAlgorithms::bellmanFord(level.graph, level.source, level.target, trace);
        level.expectedVertexSet = result.conflictPath;
    } else if (level.algorithm == AlgorithmKind::KRUSKAL) {
        result = GraphAlgorithms::kruskal(level.graph, trace);
        level.expectedEdgeOrder = result.selectedEdges;
    } else if (level.algorithm == AlgorithmKind::PRIM) {
        result = GraphAlgorithms::prim(level.graph, level.source, trace);
        level.expectedEdgeOrder = result.selectedEdges;
    } else if (level.algorithm == AlgorithmKind::KAHN) {
        result = GraphAlgorithms::kahnTopologicalSort(level.graph, trace);
        level.expectedVertexOrder = result.order;
    } else if (level.algorithm == AlgorithmKind::BIPARTITE) {
        result = GraphAlgorithms::bipartiteCheck(level.graph, trace);
        level.expectedColour = result.colour;
    } else if (level.algorithm == AlgorithmKind::CRITICAL) {
        result = GraphAlgorithms::bridgesAndArticulation(level.graph, trace);
        level.expectedVertexSet = result.cutVertices;
        level.expectedEdgeSet = result.bridges;
    } else if (level.algorithm == AlgorithmKind::MAXFLOW) {
        result = GraphAlgorithms::edmondsKarp(level.graph, level.source, level.target, trace);
        level.expectedEdgeSet = result.minCutEdges;
    }

    level.reference = result;
    level.referenceTrace = trace;

    // Section 2.2's budget. The formula is for route missions with non-negative travel
    // costs only; it is explicitly not for MST, traversal, bipartite or flow missions, so
    // everything else gets a mistake budget instead.
    if (level.routeLevel && !level.graph.hasNegativeWeight()
        && result.value < Graph::infinity()) {
        double reference = (double)result.value;
        level.heatCapacity = (int)std::ceil(1.5 * reference) + 2;
    } else {
        level.heatCapacity = level.mistakeBudget * level.mistakePenalty;
    }

    // Section 3 asks three of these missions for more than one idea. Their extra
    // questions are built here, from this level's own graph and from fresh engine
    // runs, so a question cannot drift away from the city it is asked about.
    if (level.code == "1.1")      { buildReadingFollowUps(level); }
    else if (level.code == "1.2") { buildScoutingFollowUps(level); }
    else if (level.code == "2.1") { buildRouteFollowUp(level); }
}

// --- follow-up question construction ----------------------------------------------------
//
// Every value below comes out of the graph or out of an engine run. The distractors are
// derived too, so a question cannot quietly disagree with the city it is asked about.

// The correct choice is rotated into a slot that depends on the graph, so it is not always
// first, and is in the same place on every run.
static void buildNumericChoices(Question& question, const IntArray& values, int correctValue,
                                int rotateBy) {
    IntArray unique;
    for (int i = 0; i < values.size(); i = i + 1) {
        if (!unique.contains(values.at(i))) { unique.push(values.at(i)); }
    }
    int n = unique.size();
    if (n == 0) { return; }
    int shift = ((rotateBy % n) + n) % n;
    for (int i = 0; i < n; i = i + 1) {
        int value = unique.at((i + shift) % n);
        question.choices.push(TextUtil::fromInt(value));
        if (value == correctValue) { question.answer = i; }
    }
}

static void buildLabelChoices(Question& question, const Graph& graph, int correctVertex,
                              const IntArray& distractors, int rotateBy) {
    IntArray pool;
    pool.push(correctVertex);
    for (int i = 0; i < distractors.size() && pool.size() < 4; i = i + 1) {
        if (!pool.contains(distractors.at(i))) { pool.push(distractors.at(i)); }
    }
    int n = pool.size();
    if (n == 0) { return; }
    int shift = ((rotateBy % n) + n) % n;
    for (int i = 0; i < n; i = i + 1) {
        int v = pool.at((i + shift) % n);
        question.choices.push(graph.labelOf(v));
        if (v == correctVertex) { question.answer = i; }
    }
}

static void neighboursOf(const Graph& graph, int v, IntArray& out) {
    const IntArray& leaving = graph.outgoing(v);
    for (int i = 0; i < leaving.size(); i = i + 1) {
        int n = graph.other(leaving.at(i), v);
        if (n != v && !out.contains(n)) { out.push(n); }
    }
}

// Mission 1.1 - Section 3 asks for degree, neighbour and representation questions. The
// click interaction covers degree; these two cover the rest.
void LevelManager::buildReadingFollowUps(Level& level) {
    const Graph& g = level.graph;
    if (g.vertexCount() < 4) { return; }

    int hub = 0;
    for (int v = 1; v < g.vertexCount(); v = v + 1) {
        if (g.degree(v) > g.degree(hub)) { hub = v; }
    }

    IntArray neighbours;
    neighboursOf(g, hub, neighbours);
    IntArray strangers;
    for (int v = 0; v < g.vertexCount(); v = v + 1) {
        if (v != hub && !neighbours.contains(v)) { strangers.push(v); }
    }

    if (neighbours.size() > 0 && strangers.size() >= 2) {
        Question q;
        q.kind = Question::CHOICE;
        q.prompt = "Read a neighbour off the map: which of these districts has a street "
                   "straight to " + g.labelOf(hub) + "?";
        buildLabelChoices(q, g, neighbours.at(0), strangers, g.vertexCount());
        q.rule = "A district's neighbours are exactly the entries in its adjacency-list row, "
                 "and the 1s in its matrix row.";
        q.explain = g.labelOf(hub) + " has " + TextUtil::fromInt(neighbours.size())
                  + " neighbours, and " + g.labelOf(neighbours.at(0)) + " is one of them.";
        level.followUps.push(q);
    }

    {
        int v = g.vertexCount();
        int e = g.edgeCount();
        Question q;
        q.kind = Question::CHOICE;
        q.prompt = "The adjacency matrix keeps one cell for every ordered pair of districts. "
                   "How many cells is that for this city?";
        IntArray values;
        values.push(v * v);
        values.push(2 * e);
        values.push(v + e);
        values.push(e);
        buildNumericChoices(q, values, v * v, e);
        q.rule = "The matrix is V by V whether the streets exist or not.";
        q.explain = "The matrix holds V x V = " + TextUtil::fromInt(v * v)
                  + " cells for " + TextUtil::fromInt(e) + " streets. The adjacency list "
                    "costs O(V + E) and the edge list O(E) - the same city, three very "
                    "different amounts of memory.";
        level.followUps.push(q);
    }
}

// Mission 1.2 - Section 3 asks this mission for a traversal, the connected components and a
// cycle test. BFS is the click interaction; DFS, the component count and the cycle question
// are asked here, each answered by the engine entry point of the same name.
void LevelManager::buildScoutingFollowUps(Level& level) {
    const Graph& g = level.graph;

    {
        AlgoTrace scratch;
        AlgoResult depth = GraphAlgorithms::dfs(g, level.source, scratch);
        if (depth.order.size() >= 2) {
            Question q;
            q.kind = Question::VERTEX_SEQUENCE;
            q.expectedOrder = depth.order;
            q.hasTrace = true;
            q.trace = scratch;
            q.prompt = "Same city, same start, different rule. Click the districts in the "
                       "order DEPTH-first search visits them.";
            q.rule = "DFS takes the district pushed most recently onto the stack; BFS takes "
                     "the one that has waited on the queue longest.";
            q.explain = "DFS follows one street as far as it goes before trying another, so "
                        "it leaves the same Vault and arrives in a different order.";
            level.followUps.push(q);
        }
    }

    {
        AlgoTrace scratch;
        AlgoResult comps = GraphAlgorithms::connectedComponents(g, scratch);
        Question q;
        q.kind = Question::CHOICE;
        q.prompt = "A sweep from the Vault reaches everything the thief can drive to. How "
                   "many separate groups of districts does the whole city split into?";
        IntArray values;
        values.push(comps.componentCount);
        values.push(1);
        values.push(comps.componentCount + 1);
        values.push(g.vertexCount());
        buildNumericChoices(q, values, comps.componentCount, g.edgeCount());
        q.rule = "Each component is one sweep: restart the search at any district not yet "
                 "visited, and count how many restarts it takes.";
        q.explain = "The city has " + TextUtil::fromInt(comps.componentCount)
                  + " connected component(s). Anything outside the Vault's component cannot "
                    "be reached by road at all, whatever the search.";
        level.followUps.push(q);
    }

    {
        AlgoTrace scratch;
        AlgoResult cyc = GraphAlgorithms::detectUndirectedCycle(g, scratch);
        Question q;
        q.kind = Question::CHOICE;
        q.prompt = "Is there a round trip in this city - a route that leaves a district and "
                   "returns to it without driving any street twice?";
        q.choices.push("Yes");
        q.choices.push("No");
        q.answer = cyc.hasCycle ? 0 : 1;
        q.rule = "A search finds a cycle when it meets an already-visited district by a "
                 "street other than the one it arrived on.";
        q.explain = cyc.hasCycle
                  ? "Yes. The search reaches a district it has already seen by a second "
                    "street, which closes a loop."
                  : "No. Every street leads somewhere new, so the city is a forest.";
        level.followUps.push(q);
    }
}

// Mission 2.1 - the settle order shows Dijkstra deciding; the route is what the thief
// actually drives, and reading it back off the parent links is the other half of the
// algorithm.
void LevelManager::buildRouteFollowUp(Level& level) {
    const Graph& g = level.graph;
    if (level.target < 0 || level.target == level.source) { return; }
    if (level.reference.parent.size() != g.vertexCount()) { return; }

    IntArray route;
    int cursor = level.target;
    int guard = 0;
    while (cursor != level.source) {
        route.push(cursor);
        cursor = level.reference.parent.at(cursor);
        guard = guard + 1;
        if (cursor < 0 || guard > g.vertexCount()) { return; }
    }
    route.push(level.source);
    route.reverse();

    Question q;
    q.kind = Question::VERTEX_SEQUENCE;
    q.expectedOrder = route;
    q.prompt = "Now drive it. Click the districts of the cheapest route from "
             + g.labelOf(level.source) + " to " + g.labelOf(level.target) + ", in order.";
    q.rule = "Walk the parent links back from the destination: each one names the street the "
             "route arrived by.";
    q.explain = "The cheapest route costs "
              + TextUtil::fromDistance(level.reference.value, Graph::infinity())
              + ". Dijkstra settles districts by distance; the route itself is read back "
                "afterwards from the parent links it left behind.";
    level.followUps.push(q);
}

void LevelManager::buildCampaign() {
    levels.resize(10, Level());

    // ===================================================================================
    // ACT 1 - REPRESENTATIONS AND TRAVERSAL
    // ===================================================================================

    // --- 1.1 Map the City --------------------------------------------------------------
    // Degrees: Vault 2, Market 3, Docks 3, Bridge 3, Tower 2, Airfield 1. The answer is the
    // three districts of degree three, which the player reads off whichever representation
    // they find easiest — that comparison is the lesson.
    {
        Level& lv = levels[0];
        lv.code = "1.1";
        lv.actName = "Act 1 - Reading the City";
        lv.name = "Map the City";
        lv.concepts = "Adjacency list, adjacency matrix, edge list";
        lv.briefing =
            "Before the thief moves, read the map. The same city is shown three ways: as an "
            "adjacency list, as an adjacency matrix and as an edge list. Press TAB to switch "
            "between them. They hold identical information and cost very different amounts "
            "of memory.";
        lv.method =
            "Adjacency list costs O(V + E) and lists a district's neighbours directly. The "
            "matrix costs O(V^2) whether the streets exist or not, but answers 'is there a "
            "street from here to there' in one step. The edge list costs O(E) and is what "
            "Kruskal wants, because its first act is to sort the streets.";
        lv.question = "Click every district with THREE or more streets, then press ENTER.";
        lv.algorithm = AlgorithmKind::NONE;
        lv.interaction = InteractionKind::VERTEX_SET;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    140, 560);
        g.addVertex("Market",   320, 350);
        g.addVertex("Docks",    320, 650);
        g.addVertex("Bridge",   500, 500);
        g.addVertex("Tower",    640, 300);
        g.addVertex("Airfield", 730, 560);
        g.addUndirectedEdge(0, 1, 4);
        g.addUndirectedEdge(0, 2, 1);
        g.addUndirectedEdge(1, 2, 2);
        g.addUndirectedEdge(1, 3, 5);
        g.addUndirectedEdge(2, 3, 8);
        g.addUndirectedEdge(3, 4, 3);
        g.addUndirectedEdge(4, 5, 6);

        for (int v = 0; v < g.vertexCount(); v = v + 1) {
            if (g.degree(v) >= 3) { lv.expectedVertexSet.push(v); }
        }
    }

    // --- 1.2 Scout the Districts -------------------------------------------------------
    // BFS from the Vault, then DFS, then the component count, then the cycle question -
    // the four things Section 3 asks of this mission.
    //
    // The city is deliberately in two pieces. Depot and Pier are joined to each other and
    // to nothing else, so no search starting at the Vault can reach them. A one-component
    // city would make "how many components" a question with only one possible answer, and
    // would teach the player nothing about why the count is worth computing. It also makes
    // the point that BFS answers reachability, not connectivity: the traversal stops at the
    // edge of its own component and is right to.
    //
    // Vault-Market-Rail-Docks-Vault is a cycle, so the cycle question has a real answer too.
    {
        Level& lv = levels[1];
        lv.code = "1.2";
        lv.actName = "Act 1 - Reading the City";
        lv.name = "Scout the Districts";
        lv.concepts = "BFS, DFS, connected components, undirected cycle detection";
        lv.briefing =
            "Sweep the city in layers. Breadth-first search takes districts off a queue in "
            "the order they were discovered, so it finds everything one street away before "
            "anything two streets away.";
        lv.method =
            "BFS settles the oldest district on the frontier next, which is why its distance "
            "is measured in streets crossed rather than travel cost. A street leading "
            "somewhere already discovered is ignored, and that is what keeps every reachable "
            "district visited exactly once. O(V + E).";
        lv.question = "Click districts in the exact order BFS dequeues them, starting at the Vault.";
        lv.algorithm = AlgorithmKind::BFS;
        lv.interaction = InteractionKind::VERTEX_SEQUENCE;
        lv.source = 0;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",   130, 420);
        g.addVertex("Market",  300, 250);
        g.addVertex("Docks",   300, 590);
        g.addVertex("Rail",    470, 420);
        g.addVertex("Tower",   620, 260);
        g.addVertex("Yard",    640, 580);
        g.addVertex("Airfield", 760, 420);
        g.addVertex("Depot",    230, 715);
        g.addVertex("Pier",     450, 715);
        g.addUndirectedEdge(0, 1, 1);
        g.addUndirectedEdge(0, 2, 1);
        g.addUndirectedEdge(1, 3, 1);
        g.addUndirectedEdge(2, 3, 1);
        g.addUndirectedEdge(3, 4, 1);
        g.addUndirectedEdge(4, 5, 1);
        g.addUndirectedEdge(5, 6, 1);
        g.addUndirectedEdge(7, 8, 1);   // Depot - Pier, cut off from the rest of the city
    }

    // ===================================================================================
    // ACT 2 - SHORTEST PATHS
    // ===================================================================================

    // --- 2.1 Fastest Escape ------------------------------------------------------------
    // Cheapest Vault -> Airfield route costs 12, via Alley, Market, Yard, Rail. The settle
    // order has a genuine tie at Rail (9 either way), which is the point: Dijkstra's choice
    // is on tentative distance, not on how the district was reached.
    {
        Level& lv = levels[2];
        lv.code = "2.1";
        lv.actName = "Act 2 - Shortest Paths";
        lv.name = "Fastest Escape";
        lv.concepts = "Dijkstra with a binary heap";
        lv.briefing =
            "Every street costs time. Dijkstra settles the unsettled district with the "
            "smallest tentative distance, then relaxes the streets leaving it. Because no "
            "street has a negative cost, a settled district can never be improved later.";
        lv.method =
            "The binary heap gives the smallest tentative distance in O(log V), which makes "
            "the whole run O((V + E) log V). An improved distance is pushed as a new heap "
            "entry and the stale one skipped when it surfaces. Dijkstra must not be used on "
            "a network with a negative cost - that is the next mission.";
        lv.question = "Click districts in the order Dijkstra settles them.";
        lv.algorithm = AlgorithmKind::DIJKSTRA;
        lv.interaction = InteractionKind::VERTEX_SEQUENCE;
        lv.source = 0;
        lv.target = 6;
        lv.routeLevel = true;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    120, 420);
        g.addVertex("Alley",    280, 250);
        g.addVertex("Market",   280, 580);
        g.addVertex("Rail",     480, 250);
        g.addVertex("Yard",     480, 590);
        g.addVertex("Tower",    650, 600);
        g.addVertex("Airfield", 740, 400);
        g.addUndirectedEdge(0, 1, 2);
        g.addUndirectedEdge(0, 2, 5);
        g.addUndirectedEdge(1, 2, 2);
        g.addUndirectedEdge(1, 3, 7);
        g.addUndirectedEdge(2, 4, 4);
        g.addUndirectedEdge(3, 6, 3);
        g.addUndirectedEdge(4, 3, 1);
        g.addUndirectedEdge(4, 5, 6);
        g.addUndirectedEdge(5, 6, 2);
    }

    // --- 2.2 Toll Trap -----------------------------------------------------------------
    // One-way tolls, two of them negative rebates. Toll A -> Toll B -> Toll C -> Toll A
    // totals -3, and the Vault can reach it, so no cheapest route exists at all.
    {
        Level& lv = levels[3];
        lv.code = "2.2";
        lv.actName = "Act 2 - Shortest Paths";
        lv.name = "Toll Trap";
        lv.concepts = "Bellman-Ford, negative edges, negative cycle detection";
        lv.briefing =
            "Some tolls pay out instead of charging. Bellman-Ford copes with that: it never "
            "settles anything, it just relaxes every street V-1 times. Press STEP or RUN to "
            "watch the passes, then name the districts caught in the negative loop.";
        lv.method =
            "V-1 passes suffice because a cheapest route uses at most V-1 streets. If a V-th "
            "pass still improves something, that improvement came from going round a loop, "
            "so the loop has negative total cost and no cheapest route exists - go round "
            "again and the price drops again. O(V E). Only a loop the source can reach is "
            "detected, which is the condition that matters.";
        lv.question = "Run the passes, then click every district on the negative loop and press ENTER.";
        lv.algorithm = AlgorithmKind::BELLMAN_FORD;
        lv.interaction = InteractionKind::VERTEX_SET;
        lv.source = 0;
        lv.target = 4;
        lv.routeLevel = false;   // negative costs: heat must come from mistakes, not weights
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    130, 420);
        g.addVertex("Toll A",   340, 250);
        g.addVertex("Toll B",   560, 330);
        g.addVertex("Toll C",   440, 590);
        g.addVertex("Airfield", 740, 480);
        g.addDirectedEdge(0, 1, 4);
        g.addDirectedEdge(1, 2, 3);
        g.addDirectedEdge(2, 3, -2);
        g.addDirectedEdge(3, 1, -4);
        g.addDirectedEdge(1, 4, 6);
    }

    // ===================================================================================
    // ACT 3 - SPANNING TREES
    // ===================================================================================

    // --- 3.1 Build the Tunnel ----------------------------------------------------------
    // Kruskal accepts, in order, Market-Docks(1), Market-Rail(2), Tower-Airfield(2),
    // Vault-Docks(3), Yard-Tower(6), Rail-Yard(7): six streets, total 21.
    {
        Level& lv = levels[4];
        lv.code = "3.1";
        lv.actName = "Act 3 - Spanning Trees";
        lv.name = "Build the Tunnel";
        lv.concepts = "Kruskal and Union-Find";
        lv.briefing =
            "Dig a tunnel reaching every district for the least total cost. Kruskal walks "
            "the streets in nondecreasing cost order and takes one whenever its two ends are "
            "still in different components.";
        lv.method =
            "Union-Find answers 'are these two ends already joined?' in near-constant "
            "amortised time, so the sort dominates: O(E log E). A street whose ends are "
            "already joined is rejected for being redundant, not for being expensive - that "
            "distinction is the whole algorithm. Stop at V-1 streets.";
        lv.question = "Click streets in the order Kruskal ACCEPTS them. Skip the ones it rejects.";
        lv.algorithm = AlgorithmKind::KRUSKAL;
        lv.interaction = InteractionKind::EDGE_SEQUENCE;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    130, 300);
        g.addVertex("Market",   330, 180);
        g.addVertex("Docks",    300, 470);
        g.addVertex("Rail",     520, 330);
        g.addVertex("Yard",     470, 620);
        g.addVertex("Tower",    700, 480);
        g.addVertex("Airfield", 740, 200);
        g.addUndirectedEdge(0, 1, 4);
        g.addUndirectedEdge(0, 2, 3);
        g.addUndirectedEdge(1, 2, 1);
        g.addUndirectedEdge(1, 3, 2);
        g.addUndirectedEdge(2, 3, 5);
        g.addUndirectedEdge(3, 4, 7);
        g.addUndirectedEdge(4, 5, 6);
        g.addUndirectedEdge(3, 5, 8);
        g.addUndirectedEdge(5, 6, 2);
    }

    // --- 3.2 Power the District --------------------------------------------------------
    // Prim from the Vault accepts Vault-Docks(1), Vault-Market(3), Market-Rail(2),
    // Rail-Tower(4), Tower-Yard(2): five streets, total 12.
    {
        Level& lv = levels[5];
        lv.code = "3.2";
        lv.actName = "Act 3 - Spanning Trees";
        lv.name = "Power the District";
        lv.concepts = "Prim with a binary heap";
        lv.briefing =
            "Same goal, opposite method. Prim grows one tree outward from the Vault, always "
            "taking the cheapest street that crosses from inside the tree to a district "
            "still outside it.";
        lv.method =
            "Both algorithms are correct for the same reason - the cut property: for any "
            "split of the districts into two groups, the cheapest street crossing the split "
            "is safe to take. Kruskal applies it to the components it has built; Prim "
            "applies it to the split between the tree and everything else. O(E log V).";
        lv.question = "Click the cheapest crossing street each time, in the order Prim takes them.";
        lv.algorithm = AlgorithmKind::PRIM;
        lv.interaction = InteractionKind::EDGE_SEQUENCE;
        lv.source = 0;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    150, 420);
        g.addVertex("Market",   340, 230);
        g.addVertex("Docks",    340, 610);
        g.addVertex("Rail",     540, 230);
        g.addVertex("Yard",     560, 610);
        g.addVertex("Tower",    740, 420);
        g.addUndirectedEdge(0, 1, 3);
        g.addUndirectedEdge(0, 2, 1);
        g.addUndirectedEdge(1, 2, 4);
        g.addUndirectedEdge(1, 3, 2);
        g.addUndirectedEdge(2, 4, 5);
        g.addUndirectedEdge(3, 4, 6);
        g.addUndirectedEdge(3, 5, 4);
        g.addUndirectedEdge(4, 5, 2);
    }

    // ===================================================================================
    // ACT 4 - ORDERING AND SPLITTING
    // ===================================================================================

    // --- 4.1 Schedule the Heist --------------------------------------------------------
    // A DAG with more than one valid order. The ready queue is seeded in id order, so this
    // run produces Case, Tools, Lookout, Cut Power, Entry, Crack.
    {
        Level& lv = levels[6];
        lv.code = "4.1";
        lv.actName = "Act 4 - Ordering and Splitting";
        lv.name = "Schedule the Heist";
        lv.concepts = "Topological sort, Kahn's algorithm";
        lv.briefing =
            "Each arrow means 'this job must finish before that one'. Kahn's algorithm "
            "repeatedly places a job with nothing left waiting on it, then crosses that job "
            "off its successors' wait lists.";
        lv.method =
            "The cycle test is the algorithm's own output: if fewer than V jobs come out, "
            "every job still unplaced is waiting on another unplaced job, which can only be "
            "a directed cycle. O(V + E). Several orders can be valid; the ready queue is "
            "taken in id order so this run is reproducible.";
        lv.question = "Click jobs in the order Kahn's algorithm schedules them.";
        lv.algorithm = AlgorithmKind::KAHN;
        lv.interaction = InteractionKind::VERTEX_SEQUENCE;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Case",     130, 420);
        g.addVertex("Tools",    320, 250);
        g.addVertex("Lookout",  320, 600);
        g.addVertex("CutPower", 500, 600);
        g.addVertex("Entry",    560, 400);
        g.addVertex("Crack",    750, 400);
        g.addDirectedEdge(0, 1, 0);
        g.addDirectedEdge(0, 2, 0);
        g.addDirectedEdge(1, 4, 0);
        g.addDirectedEdge(2, 3, 0);
        g.addDirectedEdge(3, 4, 0);
        g.addDirectedEdge(4, 5, 0);
    }

    // --- 4.2 Crew Assignment -----------------------------------------------------------
    // A six-cycle plus two chords, all of which join opposite parities, so the graph is
    // bipartite and the crew does split.
    {
        Level& lv = levels[7];
        lv.code = "4.2";
        lv.actName = "Act 4 - Ordering and Splitting";
        lv.name = "Crew Assignment";
        lv.concepts = "Bipartite check by BFS two-colouring";
        lv.briefing =
            "Two crews. A street between two members means they cannot be on the same crew. "
            "Click a district to flip it between crew A and crew B, and get every street "
            "joining opposite crews.";
        lv.method =
            "Colour a district, colour everything one street away the opposite shade, and "
            "keep going. A street whose two ends end up the same colour is a conflict, and "
            "such a conflict always means an odd cycle - which is exactly when no two-way "
            "split exists. O(V + E).";
        lv.question = "Flip districts until every street joins crew A to crew B, then press ENTER.";
        lv.algorithm = AlgorithmKind::BIPARTITE;
        lv.interaction = InteractionKind::TWO_COLOUR;
        lv.mistakeBudget = 4;

        Graph& g = lv.graph;
        g.addVertex("Driver",  180, 250);
        g.addVertex("Safe",    440, 180);
        g.addVertex("Lookout", 700, 250);
        g.addVertex("Wheels",  700, 560);
        g.addVertex("Forger",  440, 640);
        g.addVertex("Fence",   180, 560);
        g.addUndirectedEdge(0, 1, 0);
        g.addUndirectedEdge(1, 2, 0);
        g.addUndirectedEdge(2, 3, 0);
        g.addUndirectedEdge(3, 4, 0);
        g.addUndirectedEdge(4, 5, 0);
        g.addUndirectedEdge(5, 0, 0);
        g.addUndirectedEdge(0, 3, 0);
        g.addUndirectedEdge(2, 5, 0);
    }

    // ===================================================================================
    // ACT 5 - CRITICAL STRUCTURE AND CAPACITY
    // ===================================================================================

    // --- 5.1 Find the Weak Point -------------------------------------------------------
    // Two triangles joined by Docks-Rail, plus a dead-end Safehouse hanging off Rail. The
    // bridges are Docks-Rail and Rail-Safehouse; the cut vertices are Docks and Rail.
    {
        Level& lv = levels[8];
        lv.code = "5.1";
        lv.actName = "Act 5 - Weak Points and Capacity";
        lv.name = "Find the Weak Point";
        lv.concepts = "Articulation points and bridges by DFS low-link";
        lv.briefing =
            "Find what the police only need to close once. A bridge is a street whose "
            "removal splits the city; an articulation point is a district whose removal does "
            "the same. Click both, then press ENTER.";
        lv.method =
            "One DFS gives both. A district's discovery number is when the search first "
            "reached it; its low-link is the earliest district its own subtree can still "
            "reach using at most one shortcut. A tree street to a child with low-link above "
            "the parent's discovery number is a bridge; a non-root parent with such a child "
            "is an articulation point; the root is one when it has two or more subtrees. "
            "O(V + E).";
        lv.question = "Click every critical district AND every critical street, then press ENTER.";
        lv.algorithm = AlgorithmKind::CRITICAL;
        lv.interaction = InteractionKind::CRITICAL_SET;
        lv.mistakeBudget = 4;

        Graph& g = lv.graph;
        g.addVertex("Vault",     140, 250);
        g.addVertex("Market",    140, 560);
        g.addVertex("Docks",     330, 400);
        g.addVertex("Rail",      540, 400);
        g.addVertex("Tower",     720, 230);
        g.addVertex("Yard",      720, 540);
        g.addVertex("Safehouse", 500, 680);
        g.addUndirectedEdge(0, 1, 0);
        g.addUndirectedEdge(1, 2, 0);
        g.addUndirectedEdge(2, 0, 0);
        g.addUndirectedEdge(2, 3, 0);   // bridge
        g.addUndirectedEdge(3, 4, 0);
        g.addUndirectedEdge(4, 5, 0);
        g.addUndirectedEdge(5, 3, 0);
        g.addUndirectedEdge(3, 6, 0);   // bridge to a dead end
    }

    // --- 5.2 Escape Capacity -----------------------------------------------------------
    // Maximum flow 13, needing three augmenting paths, the third of which runs
    // Vault -> North -> South -> East -> West -> Airfield and uses a reverse step. The
    // minimum cut is the pair of streets entering the Airfield, 7 + 6 = 13.
    {
        Level& lv = levels[9];
        lv.code = "5.2";
        lv.actName = "Act 5 - Weak Points and Capacity";
        lv.name = "Escape Capacity";
        lv.concepts = "Edmonds-Karp maximum flow, max-flow min-cut";
        lv.briefing =
            "How much traffic can leave the Vault for the Airfield at once? Each one-way "
            "street shows capacity and current load. Press STEP or RUN to send traffic down "
            "augmenting paths, then name the streets of the minimum cut.";
        lv.method =
            "Each street's capacity minus its load says how much more can be sent; its load "
            "says how much can be taken back, and that reverse direction is what lets a "
            "wrong early choice be undone without backtracking. Choosing the augmenting path "
            "by BFS is what bounds the work at O(V E^2). When nothing more can be sent, the "
            "districts still reachable from the Vault form one side of a minimum cut, and "
            "the streets crossing it are all full - so their capacity equals the flow.";
        lv.question = "Run the flow, then click the minimum-cut streets and press ENTER.";
        lv.algorithm = AlgorithmKind::MAXFLOW;
        lv.interaction = InteractionKind::EDGE_SET;
        lv.source = 0;
        lv.target = 5;
        lv.mistakeBudget = 3;

        Graph& g = lv.graph;
        g.addVertex("Vault",    120, 400);
        g.addVertex("North",    320, 230);
        g.addVertex("South",    320, 580);
        g.addVertex("East",     550, 230);
        g.addVertex("West",     550, 580);
        g.addVertex("Airfield", 760, 400);
        g.addCapacityEdge(0, 1, 10);
        g.addCapacityEdge(0, 2, 8);
        g.addCapacityEdge(1, 2, 4);
        g.addCapacityEdge(1, 3, 5);
        g.addCapacityEdge(2, 4, 9);
        g.addCapacityEdge(3, 5, 7);
        g.addCapacityEdge(4, 3, 3);
        g.addCapacityEdge(4, 5, 6);
    }

    for (int i = 0; i < levels.size(); i = i + 1) { computeReference(levels[i]); }
}

} // namespace vh
