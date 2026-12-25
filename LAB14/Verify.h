// Verify.h
// Independent checks that a result is (1) a spanning tree and (2) of minimum
// cost. These checks do not reuse any Prim code.
//
//  1. Spanning check   : exactly V-1 edges, every edge exists in the input,
//                        no cycle (union-find), and everything ends up in one
//                        component.
//  2. Optimality proof : cycle property certificate. A spanning tree T is
//                        minimum iff for every graph edge (u,v,w),
//                        w >= max weight on the T-path from u to v.
//                        Checked in O(E * V), which is fine for test sizes.
//  3. Cross-check      : total cost equals Kruskal's (a different algorithm).
//  4. Brute force      : for tiny graphs, try every (V-1)-edge subset.
#pragma once
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <string>
#include "Graph.h"

class DisjointSet {
public:
    explicit DisjointSet(int n) : parent_(n), rank_(n, 0), sets_(n) {
        for (int i = 0; i < n; ++i) parent_[i] = i;
    }
    int find(int x) {
        while (parent_[x] != x) { parent_[x] = parent_[parent_[x]]; x = parent_[x]; }
        return x;
    }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (rank_[a] < rank_[b]) std::swap(a, b);
        parent_[b] = a;
        if (rank_[a] == rank_[b]) ++rank_[a];
        --sets_;
        return true;
    }
    int sets() const { return sets_; }
private:
    std::vector<int> parent_, rank_;
    int sets_;
};

inline long long pairKey(int u, int v) {
    if (u > v) std::swap(u, v);
    return ((long long)u << 32) | (unsigned int)v;
}

// Kruskal's algorithm, used only as an independent oracle.
inline long long kruskalCost(int n, std::vector<Edge> edges, bool* connected = 0) {
    std::sort(edges.begin(), edges.end(),
              [](const Edge& a, const Edge& b) { return a.w < b.w; });
    DisjointSet ds(n);
    long long cost = 0;
    for (size_t i = 0; i < edges.size(); ++i)
        if (ds.unite(edges[i].u, edges[i].v)) cost += edges[i].w;
    if (connected) *connected = (n == 0 || ds.sets() == 1);
    return cost;
}

struct VerifyReport {
    bool spanning;
    bool certificateOk;
    bool matchesKruskal;
    std::string message;
    VerifyReport() : spanning(false), certificateOk(false), matchesKruskal(false) {}
    bool ok() const { return spanning && certificateOk && matchesKruskal; }
};

inline VerifyReport verifyMST(int n, const std::vector<Edge>& graphEdges, const MSTResult& res) {
    VerifyReport rep;
    std::vector<Edge> tree = res.treeEdges();

    // --- 1. spanning check ---------------------------------------------------
    std::unordered_map<long long, Weight> cheapest;   // cheapest weight per pair
    for (size_t i = 0; i < graphEdges.size(); ++i) {
        const Edge& e = graphEdges[i];
        long long k = pairKey(e.u, e.v);
        std::unordered_map<long long, Weight>::iterator it = cheapest.find(k);
        if (it == cheapest.end() || e.w < it->second) cheapest[k] = e.w;
    }
    if (n > 0 && (int)tree.size() != n - 1) {
        rep.message = "tree has " + std::to_string(tree.size()) + " edges, expected " + std::to_string(n - 1);
        return rep;
    }
    DisjointSet ds(n);
    long long sum = 0;
    for (size_t i = 0; i < tree.size(); ++i) {
        const Edge& e = tree[i];
        std::unordered_map<long long, Weight>::iterator it = cheapest.find(pairKey(e.u, e.v));
        if (it == cheapest.end() || it->second != e.w) { rep.message = "tree edge not in graph"; return rep; }
        if (!ds.unite(e.u, e.v)) { rep.message = "tree contains a cycle"; return rep; }
        sum += e.w;
    }
    if (n > 0 && ds.sets() != 1) { rep.message = "tree does not reach every vertex"; return rep; }
    if (sum != res.totalCost) { rep.message = "reported cost != sum of tree edges"; return rep; }
    rep.spanning = true;

    // --- 2. cycle-property certificate --------------------------------------
    // Root the tree at 0 and record depth and the weight of the edge to parent.
    std::vector<std::vector<std::pair<int, Weight> > > tadj(n);
    for (size_t i = 0; i < tree.size(); ++i) {
        tadj[tree[i].u].push_back(std::make_pair(tree[i].v, tree[i].w));
        tadj[tree[i].v].push_back(std::make_pair(tree[i].u, tree[i].w));
    }
    std::vector<int> par(n, -1), depth(n, 0);
    std::vector<Weight> upW(n, 0);
    std::vector<int> stack(1, 0);
    std::vector<char> seen(n, 0);
    if (n > 0) seen[0] = 1;
    while (!stack.empty()) {
        int u = stack.back(); stack.pop_back();
        for (size_t i = 0; i < tadj[u].size(); ++i) {
            int v = tadj[u][i].first;
            if (seen[v]) continue;
            seen[v] = 1; par[v] = u; depth[v] = depth[u] + 1; upW[v] = tadj[u][i].second;
            stack.push_back(v);
        }
    }
    rep.certificateOk = true;
    for (size_t i = 0; i < graphEdges.size() && rep.certificateOk; ++i) {
        int a = graphEdges[i].u, b = graphEdges[i].v;
        if (a == b) continue;
        Weight maxOnPath = 0;
        while (a != b) {                       // climb to the common ancestor
            if (depth[a] < depth[b]) std::swap(a, b);
            maxOnPath = std::max(maxOnPath, upW[a]);
            a = par[a];
        }
        if (graphEdges[i].w < maxOnPath) {
            rep.certificateOk = false;
            rep.message = "edge (" + std::to_string(graphEdges[i].u) + "," + std::to_string(graphEdges[i].v) +
                          ") is cheaper than a tree edge on its cycle";
        }
    }

    // --- 3. Kruskal cross-check --------------------------------------------
    rep.matchesKruskal = (kruskalCost(n, graphEdges) == res.totalCost);
    if (!rep.matchesKruskal && rep.message.empty()) rep.message = "cost differs from Kruskal";
    if (rep.ok()) rep.message = "OK";
    return rep;
}

// Exhaustive minimum over all (V-1)-edge subsets. Only for E <= ~16.
inline long long bruteForceMSTCost(int n, const std::vector<Edge>& edges, bool* found) {
    const int m = (int)edges.size(), k = n - 1;
    long long best = -1;
    if (k <= 0) { if (found) *found = true; return 0; }
    std::vector<int> idx(k);
    for (int i = 0; i < k; ++i) idx[i] = i;
    while (k <= m) {
        DisjointSet ds(n);
        long long c = 0;
        bool acyclic = true;
        for (int i = 0; i < k && acyclic; ++i) {
            acyclic = ds.unite(edges[idx[i]].u, edges[idx[i]].v);
            c += edges[idx[i]].w;
        }
        if (acyclic && (best < 0 || c < best)) best = c;
        // next combination
        int i = k - 1;
        while (i >= 0 && idx[i] == m - k + i) --i;
        if (i < 0) break;
        ++idx[i];
        for (int j = i + 1; j < k; ++j) idx[j] = idx[j - 1] + 1;
    }
    if (found) *found = (best >= 0);
    return best;
}
