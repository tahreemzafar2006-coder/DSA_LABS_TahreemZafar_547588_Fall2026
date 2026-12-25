// PrimArray.h
// VERSION A - Prim's algorithm WITHOUT a heap.
//
// Graph storage : adjacency matrix (see Graph.h for the reasoning).
// Next vertex   : linear scan of key[] over all vertices not yet in the tree.
//
// Complexity
//   selection : V iterations x O(V) scan  = O(V^2)
//   relaxation: V iterations x O(V) row   = O(V^2)
//   total     : Theta(V^2) time whatever the number of edges, O(V^2) memory.
// So it does the same work on a sparse graph as on a complete one: its weak
// spot is large sparse networks.
#pragma once
#include <vector>
#include "Graph.h"

inline MSTResult primArray(const AdjMatrixGraph& g, int root = 0, OpCounter* ops = 0) {
    const int n = g.size();
    MSTResult r;
    r.parent.assign(n, -1);
    r.parentWeight.assign(n, 0);
    if (n == 0) return r;

    std::vector<Weight> key(n, INF_W);   // cheapest known edge into the tree
    std::vector<char> inTree(n, 0);
    key[root] = 0;
    long long cmp = 0, upd = 0;

    for (int iter = 0; iter < n; ++iter) {
        // 1) Select the cheapest vertex not yet in the tree: O(V).
        int u = -1;
        for (int v = 0; v < n; ++v) {
            if (inTree[v]) continue;
            ++cmp;
            if (u == -1 || key[v] < key[u]) u = v;
        }
        if (key[u] == INF_W) { r.connected = false; break; }   // rest unreachable

        inTree[u] = 1;
        r.totalCost += key[u];

        // 2) Relax every entry of u's matrix row: O(V).
        //    INF_W (no edge) never beats key[v], so it needs no special case.
        const Weight* row = g.row(u);
        for (int v = 0; v < n; ++v) {
            ++cmp;
            if (!inTree[v] && row[v] < key[v]) {
                key[v] = row[v];
                r.parent[v] = u;
                r.parentWeight[v] = row[v];
                ++upd;
            }
        }
    }
    if (ops) { ops->comparisons += cmp; ops->keyUpdates += upd; }
    return r;
}
