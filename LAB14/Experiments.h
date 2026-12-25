// Experiments.h
// Three experiment drivers used by main.cpp:
//   runCorrectnessTests()  - evidence that both versions return a minimum spanning tree
//   runSensitivity()       - how the recommended campus links depend on cost assumptions
//   runBenchmark()         - fair timing comparison of Version A vs Version B
#pragma once
#include <vector>
#include <string>
#include <set>
#include <unordered_set>
#include <algorithm>
#include <numeric>
#include <random>
#include <chrono>
#include <cstdio>
#include "Graph.h"
#include "PrimArray.h"
#include "PrimHeap.h"
#include "Verify.h"
#include "CampusModel.h"

// ===========================================================================
// Random graph generator (reproducible: same seed -> same graph)
// ===========================================================================
// Builds a random spanning tree first (so the graph is always connected), then
// adds distinct random edges until it has m edges. If m is the maximum, it
// returns the complete graph.
inline std::vector<Edge> randomConnectedGraph(int n, long long m, unsigned seed, Weight maxW) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> wd(1, maxW);
    long long maxE = (long long)n * (n - 1) / 2;
    if (m > maxE) m = maxE;
    if (m < n - 1) m = n - 1;
    std::vector<Edge> edges;
    edges.reserve((size_t)m);

    if (m == maxE) {
        for (int u = 0; u < n; ++u)
            for (int v = u + 1; v < n; ++v) edges.push_back(Edge(u, v, wd(rng)));
        return edges;
    }
    std::unordered_set<long long> used;
    used.reserve((size_t)m * 2);
    std::vector<int> perm(n);
    std::iota(perm.begin(), perm.end(), 0);
    std::shuffle(perm.begin(), perm.end(), rng);
    for (int i = 1; i < n; ++i) {
        int j = std::uniform_int_distribution<int>(0, i - 1)(rng);
        used.insert(pairKey(perm[i], perm[j]));
        edges.push_back(Edge(perm[i], perm[j], wd(rng)));
    }
    std::uniform_int_distribution<int> vd(0, n - 1);
    while ((long long)edges.size() < m) {
        int u = vd(rng), v = vd(rng);
        if (u == v) continue;
        if (used.insert(pairKey(u, v)).second) edges.push_back(Edge(u, v, wd(rng)));
    }
    return edges;
}

// Adversarial complete graph for Version B: w(i,j) = (n-i)*n + j for i<j.
// Prim from vertex 0 adds vertices in order 0,1,2,... and EVERY edge to a
// vertex outside the tree is cheaper than that vertex's current key, so all
// ~V^2/2 relaxations succeed and each one calls decreaseKey. Random weights
// cause only about V*ln(V) successful relaxations, which hides this cost.
inline std::vector<Edge> adversarialComplete(int n) {
    std::vector<Edge> edges;
    edges.reserve((size_t)n * (n - 1) / 2);
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) edges.push_back(Edge(i, j, (Weight)((n - i) * n + j)));
    return edges;
}

// ===========================================================================
// 1. Correctness
// ===========================================================================
struct TestTally {
    int passed, failed;
    TestTally() : passed(0), failed(0) {}
    void check(bool ok, const std::string& name, const std::string& detail = "") {
        if (ok) ++passed;
        else { ++failed; std::printf("    FAIL: %s %s\n", name.c_str(), detail.c_str()); }
    }
};

// Runs both versions on one graph and checks them against every oracle.
inline void checkBoth(int n, const std::vector<Edge>& edges, TestTally& t, const std::string& name,
                      bool bruteForce = false) {
    AdjMatrixGraph gm(n, edges);
    AdjListGraph gl(n, edges);
    MSTResult a = primArray(gm), b = primHeap(gl);
    VerifyReport ra = verifyMST(n, edges, a), rb = verifyMST(n, edges, b);
    t.check(ra.ok(), name + " [array]", ra.message);
    t.check(rb.ok(), name + " [heap]", rb.message);
    t.check(a.totalCost == b.totalCost, name + " [array==heap]");
    if (bruteForce) {
        bool found = false;
        long long bf = bruteForceMSTCost(n, edges, &found);
        t.check(found && bf == a.totalCost && bf == b.totalCost, name + " [brute force]",
                "bf=" + std::to_string(bf) + " array=" + std::to_string(a.totalCost) +
                " heap=" + std::to_string(b.totalCost));
    }
}

inline bool runCorrectnessTests() {
    std::printf("\n==================== CORRECTNESS TESTS ====================\n");
    TestTally t;

    // (a) Campus model under baseline assumptions.
    {
        CampusModel cm;
        std::vector<Edge> e = cm.buildEdges(CostParams::baseline());
        checkBoth(cm.numBuildings(), e, t, "campus baseline", true);   // C(20,10) subsets: fast
    }

    // (b) Hand-made edge cases.
    {
        std::vector<Edge> none;
        AdjMatrixGraph m1(1, none); AdjListGraph l1(1, none);
        MSTResult a = primArray(m1), b = primHeap(l1);
        t.check(a.connected && b.connected && a.totalCost == 0 && b.totalCost == 0, "single vertex");

        std::vector<Edge> one(1, Edge(0, 1, 7));
        checkBoth(2, one, t, "two vertices", true);

        std::vector<Edge> par;                          // parallel edges: cheaper one must win
        par.push_back(Edge(0, 1, 5)); par.push_back(Edge(0, 1, 2)); par.push_back(Edge(1, 2, 3));
        checkBoth(3, par, t, "parallel edges", true);
        t.check(primHeap(AdjListGraph(3, par)).totalCost == 5, "parallel edges cost == 5");

        std::vector<Edge> eq;                           // all ties: K5 with weight 1
        for (int u = 0; u < 5; ++u) for (int v = u + 1; v < 5; ++v) eq.push_back(Edge(u, v, 1));
        checkBoth(5, eq, t, "all equal weights", true);

        std::vector<Edge> disc;                         // two components
        disc.push_back(Edge(0, 1, 1)); disc.push_back(Edge(2, 3, 1));
        MSTResult da = primArray(AdjMatrixGraph(4, disc)), db = primHeap(AdjListGraph(4, disc));
        t.check(!da.connected && !db.connected, "disconnected graph detected");
    }

    // (c) 500 tiny random graphs with many ties, checked against brute force.
    {
        std::mt19937 rng(2026);
        for (int i = 0; i < 500; ++i) {
            int n = std::uniform_int_distribution<int>(2, 7)(rng);
            long long maxE = (long long)n * (n - 1) / 2;
            long long m = std::uniform_int_distribution<long long>(n - 1, std::min<long long>(maxE, 14))(rng);
            std::vector<Edge> e = randomConnectedGraph(n, m, 1000 + i, 4);
            checkBoth(n, e, t, "tiny#" + std::to_string(i), true);
        }
    }

    // (d) Medium random graphs of varied density, checked by certificate + Kruskal.
    {
        const int sizes[] = { 50, 120, 300 };
        const double dens[] = { 0.02, 0.2, 1.0 };
        for (int si = 0; si < 3; ++si)
            for (int di = 0; di < 3; ++di)
                for (int rep = 0; rep < 3; ++rep) {
                    int n = sizes[si];
                    long long m = (long long)(dens[di] * n * (n - 1) / 2);
                    std::vector<Edge> e = randomConnectedGraph(n, m, 77 + 31 * si + 7 * di + rep, 1000);
                    checkBoth(n, e, t, "medium n=" + std::to_string(n) + " d=" + std::to_string(dens[di]));
                }
    }

    checkBoth(200, adversarialComplete(200), t, "adversarial complete n=200");

    // (e) Root independence: the cost of the MST must not depend on the start vertex.
    {
        std::vector<Edge> e = randomConnectedGraph(60, 400, 99, 50);
        AdjMatrixGraph gm(60, e); AdjListGraph gl(60, e);
        long long ref = primArray(gm, 0).totalCost;
        bool same = true;
        for (int r = 0; r < 60; ++r)
            same = same && primArray(gm, r).totalCost == ref && primHeap(gl, r).totalCost == ref;
        t.check(same, "root independence");
    }

    std::printf("  Passed: %d   Failed: %d\n", t.passed, t.failed);
    return t.failed == 0;
}

// ===========================================================================
// 2. Campus MST and sensitivity analysis
// ===========================================================================
// A link set is a sorted list of strings like "Library-Admin(duct)".
inline std::vector<std::string> linkSet(const CampusModel& cm, const MSTResult& r,
                                        const std::vector<LinkChoice>& ch) {
    std::vector<std::string> s;
    std::vector<Edge> te = r.treeEdges();
    for (size_t i = 0; i < te.size(); ++i) {
        int a = std::min(te[i].u, te[i].v), b = std::max(te[i].u, te[i].v);
        const LinkChoice* c = CampusModel::findChoice(ch, a, b);
        s.push_back(cm.name(a) + "-" + cm.name(b) + (c->option == OPT_DUCT ? "(duct)" : "(trench)"));
    }
    std::sort(s.begin(), s.end());
    return s;
}

inline std::string diffSets(const std::vector<std::string>& from, const std::vector<std::string>& to) {
    std::string out;
    for (size_t i = 0; i < to.size(); ++i)
        if (!std::binary_search(from.begin(), from.end(), to[i])) out += " +" + to[i];
    for (size_t i = 0; i < from.size(); ++i)
        if (!std::binary_search(to.begin(), to.end(), from[i])) out += " -" + from[i];
    return out.empty() ? " (no change)" : out;
}

// Solves the campus problem with both versions; aborts loudly if they disagree.
inline MSTResult solveCampus(const CampusModel& cm, const CostParams& p, std::vector<LinkChoice>& ch,
                             int disabledDuct = -1, int disabledTrench = -1) {
    std::vector<Edge> e = cm.buildEdges(p, &ch, disabledDuct, disabledTrench);
    int n = cm.numBuildings();
    MSTResult a = primArray(AdjMatrixGraph(n, e));
    MSTResult b = primHeap(AdjListGraph(n, e));
    if (a.totalCost != b.totalCost || a.connected != b.connected)
        std::printf("  !! array and heap disagree (%lld vs %lld)\n", a.totalCost, b.totalCost);
    return b;
}

inline void writeDot(const CampusModel& cm, const std::vector<LinkChoice>& ch, const MSTResult& r,
                     const char* path) {
    FILE* f = std::fopen(path, "w");
    if (!f) return;
    std::fprintf(f, "graph campus {\n  node [shape=box];\n");
    for (size_t i = 0; i < ch.size(); ++i) {
        bool inTree = (r.parent[ch[i].a] == ch[i].b) || (r.parent[ch[i].b] == ch[i].a);
        long long c = ch[i].option == OPT_DUCT ? ch[i].ductCost : ch[i].trenchCost;
        std::fprintf(f, "  \"%s\" -- \"%s\" [label=\"%s %lldk\"%s];\n", cm.name(ch[i].a).c_str(),
                     cm.name(ch[i].b).c_str(), ch[i].option == OPT_DUCT ? "duct" : "trench", c / 1000,
                     inTree ? ", penwidth=3, color=blue" : ", style=dashed, color=gray");
    }
    std::fprintf(f, "}\n");
    std::fclose(f);
}

inline void runCampus() {
    std::printf("\n==================== CAMPUS MODEL (baseline estimates) ====================\n");
    CampusModel cm;
    CostParams p = CostParams::baseline();
    std::printf("  Unit costs (ESTIMATES): cable %.0f/m, duct pull %.0f/m, trench %.0f/m,"
                " road crossing %.0f, termination %.0f PKR\n\n",
                p.cablePerM, p.ductPullPerM, p.trenchPerM, p.roadCrossing, p.termination);
    cm.printCandidates(p);

    std::vector<LinkChoice> ch;
    std::vector<Edge> e = cm.buildEdges(p, &ch);
    int n = cm.numBuildings();
    MSTResult a = primArray(AdjMatrixGraph(n, e));
    MSTResult b = primHeap(AdjListGraph(n, e));

    const MSTResult* res[2] = { &a, &b };
    const char* label[2] = { "Version A (no heap, matrix)", "Version B (min-heap, list)" };
    for (int k = 0; k < 2; ++k) {
        VerifyReport rep = verifyMST(n, e, *res[k]);
        std::printf("\n  %s: total = %lld PKR   verification: %s\n", label[k], res[k]->totalCost,
                    rep.message.c_str());
        std::vector<std::string> s = linkSet(cm, *res[k], ch);
        for (size_t i = 0; i < s.size(); ++i) std::printf("      %s\n", s[i].c_str());
    }
    writeDot(cm, ch, b, "campus_mst.dot");
    std::printf("\n  Wrote campus_mst.dot (render with Graphviz: dot -Tpng campus_mst.dot -o campus_mst.png)\n");
}

inline void runSensitivity() {
    std::printf("\n==================== SENSITIVITY ANALYSIS ====================\n");
    CampusModel cm;
    std::vector<LinkChoice> ch;
    CostParams base = CostParams::baseline();
    MSTResult b0 = solveCampus(cm, base, ch);
    std::vector<std::string> baseSet = linkSet(cm, b0, ch);

    // (a) Excavation cost multiplier: the main uncertainty (ground conditions,
    //     permits, road reinstatement rules).
    std::printf("\n  (a) Sweep excavation multiplier digMult (duct costs fixed). Printed only when the tree changes.\n");
    std::printf("      %-8s %14s  %s\n", "digMult", "MST PKR", "change vs previous tree");
    std::vector<std::string> prev;
    for (int i = 5; i <= 80; ++i) {          // 0.05 .. 4.00
        CostParams p = base; p.digMult = i * 0.05;
        MSTResult r = solveCampus(cm, p, ch);
        std::vector<std::string> s = linkSet(cm, r, ch);
        if (s != prev || i == 20)
            std::printf("      %-8.2f %14lld %s\n", p.digMult, r.totalCost,
                        prev.empty() ? " (first)" : diffSets(prev, s).c_str());
        prev = s;
    }

    // (b) Duct condition multiplier: old ducts may need more remediation than assumed.
    std::printf("\n  (b) Sweep duct-pulling multiplier ductMult (excavation fixed).\n");
    std::printf("      %-8s %14s  %s\n", "ductMult", "MST PKR", "change vs previous tree");
    prev.clear();
    for (int i = 10; i <= 80; ++i) {         // 0.25 .. 2.00 in steps of 0.025
        CostParams p = base; p.ductMult = i * 0.025;
        MSTResult r = solveCampus(cm, p, ch);
        std::vector<std::string> s = linkSet(cm, r, ch);
        if (s != prev || i == 40)
            std::printf("      %-8.3f %14lld %s\n", p.ductMult, r.totalCost,
                        prev.empty() ? " (first)" : diffSets(prev, s).c_str());
        prev = s;
    }

    // (c) Link criticality: what if the chosen option of one recommended link
    //     turns out to be impossible (duct collapsed / dig permit refused)?
    std::printf("\n  (c) Remove the chosen option of each recommended link, one at a time.\n");
    std::printf("      %-32s %14s %10s  %s\n", "Unavailable option", "New MST PKR", "Increase", "replacement");
    std::vector<LinkChoice> baseCh;
    cm.buildEdges(base, &baseCh);
    std::vector<Edge> te = b0.treeEdges();
    for (size_t i = 0; i < te.size(); ++i) {
        const LinkChoice* c = CampusModel::findChoice(baseCh, te[i].u, te[i].v);
        int idx = -1;
        for (size_t j = 0; j < cm.links().size(); ++j)
            if (cm.links()[j].a == c->a && cm.links()[j].b == c->b) idx = (int)j;
        bool duct = (c->option == OPT_DUCT);
        std::vector<LinkChoice> ch2;
        MSTResult r = solveCampus(cm, base, ch2, duct ? idx : -1, duct ? -1 : idx);
        std::string label = cm.name(c->a) + "-" + cm.name(c->b) + (duct ? " duct" : " trench");
        if (!r.connected) { std::printf("      %-32s %14s\n", label.c_str(), "DISCONNECTED"); continue; }
        std::printf("      %-32s %14lld %9.1f%% %s\n", label.c_str(), r.totalCost,
                    100.0 * (r.totalCost - b0.totalCost) / b0.totalCost,
                    diffSets(baseSet, linkSet(cm, r, ch2)).c_str());
    }
}

// ===========================================================================
// 3. Benchmark
// ===========================================================================
// Fairness rules:
//  * Both versions get the SAME graph (same edge list, same seed). Building the
//    matrix/list is not timed: only the MST computation is.
//  * Same root (0), same weight distribution (uniform 1..1e6).
//  * One untimed warm-up run each, then R timed runs alternating A,B / B,A to
//    cancel ordering/cache effects. The median is reported, and all raw times
//    are kept in benchmark_raw.csv.
//  * Operation counts are reported alongside times because they do not depend
//    on the machine.
//  * Build in RELEASE (x64, /O2). Debug-build timings are not meaningful.
typedef std::chrono::steady_clock Clock;

template <class F>
inline double timeMs(F f) {
    Clock::time_point t0 = Clock::now();
    f();
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

inline double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    size_t k = v.size() / 2;
    return v.size() % 2 ? v[k] : 0.5 * (v[k - 1] + v[k]);
}

inline void runBenchmark(bool quick) {
    std::printf("\n==================== BENCHMARK (Version A vs Version B) ====================\n");
#ifdef _DEBUG
    std::printf("  WARNING: this is a Debug build. Switch to Release for meaningful timings.\n");
#endif
    struct Case { const char* density; int n; long long m; bool adversarial; };
    std::vector<Case> cases;
    const int sparseN[] = { 500, 1000, 2000, 3000, 5000 };   // matrix at 5000 = 100 MB
    const int medN[]    = { 500, 1000, 2000, 4000 };
    const int denseN[]  = { 250, 500, 1000, 2000, 3000 };
    int ns = quick ? 3 : 5, nm = quick ? 2 : 4, nd = quick ? 3 : 5;
    for (int i = 0; i < ns; ++i) { Case c = { "sparse(deg8)", sparseN[i], 4LL * sparseN[i], false }; cases.push_back(c); }
    for (int i = 0; i < nm; ++i) { long long n = medN[i];  Case c = { "medium(10%)", medN[i], n * (n - 1) / 20, false }; cases.push_back(c); }
    for (int i = 0; i < nd; ++i) { long long n = denseN[i]; Case c = { "complete", denseN[i], n * (n - 1) / 2, false }; cases.push_back(c); }
    for (int i = 0; i < nd; ++i) { long long n = denseN[i]; Case c = { "complete-adv", denseN[i], n * (n - 1) / 2, true }; cases.push_back(c); }
    const int R = quick ? 3 : 7;

    FILE* csv = std::fopen("benchmark_results.csv", "w");
    FILE* raw = std::fopen("benchmark_raw.csv", "w");
    if (csv) std::fprintf(csv, "density,V,E,array_median_ms,heap_median_ms,array_comparisons,heap_comparisons,"
                               "heap_key_updates,array_over_heap,costs_match\n");
    if (raw) std::fprintf(raw, "density,V,E,version,run,ms\n");

    std::printf("  R = %d timed runs per case (median shown), weights uniform 1..1e6, root 0\n\n", R);
    std::printf("  %-13s %6s %9s %11s %11s %8s %13s %13s %11s %s\n", "density", "V", "E", "A ms", "B ms",
                "A/B", "A compares", "B compares", "B updates", "ok");

    for (size_t ci = 0; ci < cases.size(); ++ci) {
        const Case& c = cases[ci];
        std::vector<Edge> edges = c.adversarial ? adversarialComplete(c.n)
                                                : randomConnectedGraph(c.n, c.m, 12345u + (unsigned)c.n, 1000000);
        AdjMatrixGraph gm(c.n, edges);
        AdjListGraph gl(c.n, edges);

        OpCounter opsA, opsB;
        MSTResult ra = primArray(gm, 0, &opsA);   // warm-up + operation counts
        MSTResult rb = primHeap(gl, 0, &opsB);
        bool match = (ra.totalCost == rb.totalCost) && ra.connected && rb.connected;

        std::vector<double> tA, tB;
        volatile long long sink = 0;
        for (int r = 0; r < R; ++r) {
            double a, b;
            if (r % 2 == 0) {
                a = timeMs([&]() { sink += primArray(gm).totalCost; });
                b = timeMs([&]() { sink += primHeap(gl).totalCost; });
            } else {
                b = timeMs([&]() { sink += primHeap(gl).totalCost; });
                a = timeMs([&]() { sink += primArray(gm).totalCost; });
            }
            tA.push_back(a); tB.push_back(b);
            if (raw) {
                std::fprintf(raw, "%s,%d,%zu,array,%d,%.4f\n", c.density, c.n, edges.size(), r, a);
                std::fprintf(raw, "%s,%d,%zu,heap,%d,%.4f\n", c.density, c.n, edges.size(), r, b);
            }
        }
        double mA = median(tA), mB = median(tB);
        std::printf("  %-13s %6d %9zu %11.3f %11.3f %8.2f %13lld %13lld %11lld %s\n", c.density, c.n, edges.size(),
                    mA, mB, mA / mB, opsA.comparisons, opsB.comparisons, opsB.keyUpdates, match ? "yes" : "NO");
        if (csv) std::fprintf(csv, "%s,%d,%zu,%.4f,%.4f,%lld,%lld,%lld,%.4f,%d\n", c.density, c.n, edges.size(),
                              mA, mB, opsA.comparisons, opsB.comparisons, opsB.keyUpdates, mA / mB, match ? 1 : 0);
    }
    if (csv) std::fclose(csv);
    if (raw) std::fclose(raw);
    std::printf("\n  A/B > 1 means the heap version was faster.\n");
    std::printf("  Wrote benchmark_results.csv (medians) and benchmark_raw.csv (every run).\n");
}
