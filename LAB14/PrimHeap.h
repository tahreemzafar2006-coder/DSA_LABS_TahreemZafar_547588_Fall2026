// PrimHeap.h
// VERSION B - Prim's algorithm WITH a binary min-heap.
//
// Graph storage : adjacency list (see Graph.h for the reasoning).
// Next vertex   : popMin() on an indexed binary min-heap (MinHeap.h) that holds
//                 only "frontier" vertices (reached but not yet in the tree).
//                 A cheaper edge found later uses decreaseKey, so each vertex
//                 is in the heap at most once (heap size <= V).
//
// Complexity
//   V x popMin                 = O(V log V)
//   up to E x decreaseKey/push = O(E log V)
//   total                      = O((V + E) log V) time, O(V + E) memory.
// On a complete graph E ~ V^2/2, so it becomes O(V^2 log V), asymptotically
// worse than Version A. Dense networks are its weak spot.
#pragma once
#include <vector>
#include "Graph.h"
#include "MinHeap.h"

inline MSTResult primHeap(const AdjListGraph& g, int root = 0, OpCounter* ops = 0) {
    const int n = g.size();
    MSTResult r;
    r.parent.assign(n, -1);
    r.parentWeight.assign(n, 0);
    if (n == 0) return r;

    std::vector<Weight> key(n, INF_W);
    std::vector<char> inTree(n, 0);
    IndexedMinHeap heap(n);
    long long cmp = 0, upd = 0;
    int added = 0;

    key[root] = 0;
    heap.push(root, 0);

    while (!heap.empty()) {
        int u = heap.popMin();          // cheapest frontier vertex: O(log V)
        inTree[u] = 1;
        ++added;
        r.totalCost += key[u];

        const std::vector<AdjListGraph::Neighbour>& nbrs = g.neighbours(u);
        for (size_t i = 0; i < nbrs.size(); ++i) {   // only real neighbours
            int v = nbrs[i].to;
            Weight w = nbrs[i].w;
            ++cmp;
            if (inTree[v] || w >= key[v]) continue;
            key[v] = w;
            r.parent[v] = u;
            r.parentWeight[v] = w;
            ++upd;
            if (heap.contains(v)) heap.decreaseKey(v, w);
            else                  heap.push(v, w);
        }
    }
    r.connected = (added == n);
    if (ops) { ops->comparisons += cmp + heap.comparisons(); ops->keyUpdates += upd; }
    return r;
}
