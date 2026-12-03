#ifndef VH_CORE_GRAPH_H
#define VH_CORE_GRAPH_H

#include <string>
#include "ds/DynArray.h"

// The city. Districts are vertices, streets are edges, edge weights are travel costs,
// directions are one-way streets and capacities are what a route can carry.
//
// Section 4.3 of the specification fixes the model:
//     Vertex = { id, label, x, y }
//     Edge   = { id, from, to, weight, capacity, directed }
//     Graph  = { vertices[], edges[], adjacencyList[] }
//
// Ids are stable integers handed out in insertion order, so a vertex id is also its index
// into every per-vertex array an algorithm builds, and an edge id indexes the renderer's
// highlight table. Nothing here knows that a graphical interface exists.
//
// The adjacency list stores *edge ids*, not neighbour ids. That one decision matters: an
// algorithm that reaches a neighbour through an edge id still has the weight, the capacity
// and the edge's identity in hand, which is what lets Kruskal report which streets it chose
// and lets the renderer highlight them.

namespace vh {

class Vertex {
public:
    Vertex() : id(-1), label(""), x(0.0f), y(0.0f) {}
    Vertex(int vertexId, const std::string& vertexLabel, float posX, float posY)
        : id(vertexId), label(vertexLabel), x(posX), y(posY) {}

    int id;
    std::string label;
    float x;            // fixed canvas coordinates; Section 6.3 forbids needing a layout pass
    float y;
};

class Edge {
public:
    Edge()
        : id(-1), from(-1), to(-1), weight(0), capacity(0), directed(false) {}
    Edge(int edgeId, int fromVertex, int toVertex, long long edgeWeight,
         long long edgeCapacity, bool isDirected)
        : id(edgeId), from(fromVertex), to(toVertex), weight(edgeWeight),
          capacity(edgeCapacity), directed(isDirected) {}

    int id;
    int from;
    int to;
    long long weight;     // travel cost; used by the weighted path and spanning-tree missions
    long long capacity;   // used only by the maximum-flow mission
    bool directed;        // a one-way street
};

class Graph {
public:
    Graph();

    // A distance that stands for "not reached yet". Deliberately far below the top of the
    // 64-bit range so that infinity + weight cannot overflow during a Bellman-Ford
    // relaxation test. Exposed as a static function rather than a global constant, because
    // this project does not use global variables.
    static long long infinity() { return 1000000000000000LL; }

    // Returned by matrixAt() for a pair of districts with no street between them.
    static long long noEdge() { return infinity(); }

    void clear();

    int addVertex(const std::string& label, float x, float y);
    int addEdge(int from, int to, long long weight, long long capacity, bool directed);
    int addUndirectedEdge(int from, int to, long long weight);
    int addDirectedEdge(int from, int to, long long weight);
    int addCapacityEdge(int from, int to, long long capacity);

    int vertexCount() const { return vertices.size(); }
    int edgeCount() const { return edges.size(); }

    const Vertex& vertex(int id) const { return vertices.at(id); }
    const Edge& edge(int id) const { return edges.at(id); }

    // Edge ids usable when leaving v: every incident edge of an undirected street, and only
    // the outgoing direction of a one-way street.
    const IntArray& outgoing(int v) const { return adjacency.at(v); }

    // Edge ids arriving at v. Kahn's algorithm counts these to get an in-degree, and the
    // residual search in Edmonds-Karp needs them to push flow back along a reverse edge.
    const IntArray& incoming(int v) const { return reverseAdjacency.at(v); }

    // The endpoint of the edge that is not v.
    int other(int edgeId, int v) const;

    int degree(int v) const;      // incident streets, counting a self-loop twice
    int outDegree(int v) const { return adjacency.at(v).size(); }
    int inDegree(int v) const { return reverseAdjacency.at(v).size(); }

    bool hasDirectedEdge() const;
    bool hasNegativeWeight() const;
    bool hasSelfLoop() const;

    // Smallest weight of a street between i and j, or noEdge(). Taking the smallest matters
    // when a pair of districts is joined by more than one street: the cheaper one is the one
    // a shortest-path answer would use.
    long long matrixAt(int i, int j) const;

    // The three representations Mission 1.1 asks the player to compare.
    std::string adjacencyListText() const;
    std::string adjacencyMatrixText() const;
    std::string edgeListText() const;

    std::string labelOf(int v) const;

private:
    DynArray<Vertex> vertices;
    DynArray<Edge> edges;
    DynArray<IntArray> adjacency;         // adjacency.at(v) = edge ids leaving v
    DynArray<IntArray> reverseAdjacency;  // reverseAdjacency.at(v) = edge ids entering v
};

} // namespace vh

#endif
