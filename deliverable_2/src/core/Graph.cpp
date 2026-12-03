#include "core/Graph.h"
#include "core/TextUtil.h"

namespace vh {

Graph::Graph() {}

void Graph::clear() {
    vertices.clear();
    edges.clear();
    adjacency.clear();
    reverseAdjacency.clear();
}

int Graph::addVertex(const std::string& label, float x, float y) {
    int id = vertices.size();
    vertices.push(Vertex(id, label, x, y));
    // Every vertex gets its own adjacency bucket immediately, so bucket index == vertex id
    // forever afterwards.
    adjacency.push(IntArray());
    reverseAdjacency.push(IntArray());
    return id;
}

int Graph::addEdge(int from, int to, long long weight, long long capacity, bool directed) {
    int id = edges.size();
    edges.push(Edge(id, from, to, weight, capacity, directed));

    adjacency[from].push(id);
    reverseAdjacency[to].push(id);
    if (!directed) {
        // An undirected street must be traversable from either end, which Section 4.3 calls
        // for explicitly. The edge is stored once but listed in both buckets, so a traversal
        // starting at either endpoint can cross it.
        adjacency[to].push(id);
        reverseAdjacency[from].push(id);
    }
    return id;
}

int Graph::addUndirectedEdge(int from, int to, long long weight) {
    return addEdge(from, to, weight, 0, false);
}

int Graph::addDirectedEdge(int from, int to, long long weight) {
    return addEdge(from, to, weight, 0, true);
}

int Graph::addCapacityEdge(int from, int to, long long capacity) {
    return addEdge(from, to, 0, capacity, true);
}

int Graph::other(int edgeId, int v) const {
    const Edge& e = edges.at(edgeId);
    if (e.from == v) { return e.to; }
    return e.from;
}

int Graph::degree(int v) const {
    int total = 0;
    for (int i = 0; i < edges.size(); i = i + 1) {
        const Edge& e = edges.at(i);
        if (e.from == v) { total = total + 1; }
        if (e.to == v) { total = total + 1; }
    }
    return total;
}

bool Graph::hasDirectedEdge() const {
    for (int i = 0; i < edges.size(); i = i + 1) {
        if (edges.at(i).directed) { return true; }
    }
    return false;
}

bool Graph::hasNegativeWeight() const {
    for (int i = 0; i < edges.size(); i = i + 1) {
        if (edges.at(i).weight < 0) { return true; }
    }
    return false;
}

bool Graph::hasSelfLoop() const {
    for (int i = 0; i < edges.size(); i = i + 1) {
        if (edges.at(i).from == edges.at(i).to) { return true; }
    }
    return false;
}

long long Graph::matrixAt(int i, int j) const {
    long long best = noEdge();
    for (int k = 0; k < edges.size(); k = k + 1) {
        const Edge& e = edges.at(k);
        bool forward = (e.from == i && e.to == j);
        bool backward = (!e.directed && e.from == j && e.to == i);
        if (forward || backward) {
            if (e.weight < best) { best = e.weight; }
        }
    }
    return best;
}

std::string Graph::labelOf(int v) const {
    if (v < 0 || v >= vertices.size()) { return std::string("-"); }
    return vertices.at(v).label;
}

std::string Graph::adjacencyListText() const {
    // O(V + E) to print, and O(V + E) memory to hold: the representation that is cheapest
    // for the sparse city graphs this campaign uses, and the one every algorithm here runs on.
    std::string out;
    for (int v = 0; v < vertices.size(); v = v + 1) {
        out += TextUtil::padRight(vertices.at(v).label, 10);
        out += "-> ";
        const IntArray& bucket = adjacency.at(v);
        if (bucket.size() == 0) { out += "(none)"; }
        for (int i = 0; i < bucket.size(); i = i + 1) {
            const Edge& e = edges.at(bucket.at(i));
            int neighbour = other(bucket.at(i), v);
            if (i > 0) { out += ", "; }
            out += vertices.at(neighbour).label;
            out += "(";
            out += TextUtil::fromInt(e.weight);
            out += ")";
        }
        out += "\n";
    }
    return out;
}

std::string Graph::adjacencyMatrixText() const {
    // O(V^2) memory whether or not the streets exist. Printed here so the player can see
    // the cost of the representation they are being asked to compare.
    std::string out = TextUtil::padRight("", 10);
    for (int j = 0; j < vertices.size(); j = j + 1) {
        out += TextUtil::padLeft(vertices.at(j).label, 6);
    }
    out += "\n";
    for (int i = 0; i < vertices.size(); i = i + 1) {
        out += TextUtil::padRight(vertices.at(i).label, 10);
        for (int j = 0; j < vertices.size(); j = j + 1) {
            long long w = matrixAt(i, j);
            if (w >= noEdge()) {
                out += TextUtil::padLeft(".", 6);
            } else {
                out += TextUtil::padLeft(TextUtil::fromInt(w), 6);
            }
        }
        out += "\n";
    }
    return out;
}

std::string Graph::edgeListText() const {
    // O(E) memory, and the representation Kruskal wants, because Kruskal's first act is to
    // sort the edges and it has no use for per-vertex buckets until the Union-Find stage.
    std::string out;
    for (int i = 0; i < edges.size(); i = i + 1) {
        const Edge& e = edges.at(i);
        out += TextUtil::padLeft(TextUtil::fromInt(e.id), 3);
        out += "  ";
        out += TextUtil::padRight(vertices.at(e.from).label, 10);
        out += (e.directed ? " -> " : " -- ");
        out += TextUtil::padRight(vertices.at(e.to).label, 10);
        out += " w=";
        out += TextUtil::padLeft(TextUtil::fromInt(e.weight), 4);
        out += "  cap=";
        out += TextUtil::padLeft(TextUtil::fromInt(e.capacity), 4);
        out += "\n";
    }
    return out;
}

} // namespace vh
