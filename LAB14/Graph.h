// Graph.h
// Core types shared by both Prim implementations.
//
// Design decisions
//  * Weight is a 32-bit int holding a cost in PKR. Integer costs avoid
//    floating-point ties/rounding when comparing totals of the two versions.
//    Totals are accumulated in long long so they cannot overflow.
//  * Two graph representations are built from the SAME edge list so that the
//    two algorithms are always compared on identical input:
//      - AdjMatrixGraph  -> used by Prim without a heap  (Version A)
//      - AdjListGraph    -> used by Prim with a min-heap (Version B)
#pragma once
#include <vector>
#include <climits>
#include <cstddef>

typedef int Weight;
const Weight INF_W = INT_MAX;   // "no edge" / "not yet reachable"

struct Edge {
    int u, v;
    Weight w;
    Edge() : u(0), v(0), w(0) {}
    Edge(int a, int b, Weight c) : u(a), v(b), w(c) {}
};

// Machine-independent operation counts, reported next to wall-clock times so
// the complexity argument does not depend only on noisy timings.
struct OpCounter {
    long long comparisons;   // key comparisons (vertex selection + relaxation + heap)
    long long keyUpdates;    // successful relaxations (key decreased)
    OpCounter() : comparisons(0), keyUpdates(0) {}
    void reset() { comparisons = 0; keyUpdates = 0; }
};

// Output of either Prim version: a parent array describing the tree.
struct MSTResult {
    bool connected;                  // false if some vertex was unreachable
    long long totalCost;             // sum of tree edge weights
    std::vector<int> parent;         // parent[v] in the tree, -1 for the root
    std::vector<Weight> parentWeight;// weight of edge (parent[v], v)

    MSTResult() : connected(true), totalCost(0) {}

    std::vector<Edge> treeEdges() const {
        std::vector<Edge> out;
        for (size_t v = 0; v < parent.size(); ++v)
            if (parent[v] >= 0) out.push_back(Edge(parent[v], (int)v, parentWeight[v]));
        return out;
    }
};

// ---------------------------------------------------------------------------
// Adjacency matrix: n*n contiguous array, INF_W where there is no edge.
// Chosen for Version A because that algorithm scans all n vertices for every
// vertex added anyway (O(V^2)); scanning a contiguous matrix row costs the same
// O(V) and is cache friendly. Parallel edges keep only the cheapest one.
// Memory is O(V^2), which limits it to a few thousand vertices.
// ---------------------------------------------------------------------------
class AdjMatrixGraph {
public:
    AdjMatrixGraph(int n, const std::vector<Edge>& edges)
        : n_(n), w_((size_t)n * (size_t)n, INF_W) {
        for (size_t i = 0; i < edges.size(); ++i) {
            const Edge& e = edges[i];
            if (e.u == e.v) continue;                       // ignore self-loops
            size_t a = (size_t)e.u * n_ + e.v, b = (size_t)e.v * n_ + e.u;
            if (e.w < w_[a]) { w_[a] = e.w; w_[b] = e.w; }
        }
    }
    int size() const { return n_; }
    Weight at(int u, int v) const { return w_[(size_t)u * n_ + v]; }
    const Weight* row(int u) const { return &w_[(size_t)u * n_]; }
private:
    int n_;
    std::vector<Weight> w_;
};

// ---------------------------------------------------------------------------
// Adjacency list: vector of neighbour vectors, O(V + E) memory.
// Chosen for Version B so each vertex's relaxation step touches only its real
// neighbours (deg(u)), giving O(E log V) overall with the heap.
// ---------------------------------------------------------------------------
class AdjListGraph {
public:
    struct Neighbour { int to; Weight w; };

    AdjListGraph(int n, const std::vector<Edge>& edges) : adj_(n) {
        for (size_t i = 0; i < edges.size(); ++i) {
            const Edge& e = edges[i];
            if (e.u == e.v) continue;
            Neighbour a = { e.v, e.w }, b = { e.u, e.w };
            adj_[e.u].push_back(a);
            adj_[e.v].push_back(b);
        }
    }
    int size() const { return (int)adj_.size(); }
    const std::vector<Neighbour>& neighbours(int u) const { return adj_[u]; }
private:
    std::vector<std::vector<Neighbour> > adj_;
};
