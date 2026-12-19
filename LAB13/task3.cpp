// CS-250 Lab 13 - Task 3
// Bellman-Ford Algorithm: detects a negative-weight cycle reachable from
// vertex 0 and prints every edge relaxation so the work can be followed.
//
// Graph from the lab manual:
//   0 -> 1 (1), 1 -> 2 (1), 2 -> 3 (3), 3 -> 4 (-3), 4 -> 0 (-3)

#include <iostream>
#include <vector>
#include <climits>
#include <string>
using namespace std;

// A directed edge u -> v with (possibly negative) weight w
struct Edge {
    int u, v, w;
};

// Graph stored as an edge list, which is what Bellman-Ford iterates over
class BellmanFordGraph {
private:
    int numNodes;
    vector<Edge> edges;
    vector<long long> dist;   // current distance estimates
    vector<int> parent;       // predecessor of each vertex

    static constexpr long long INF = LLONG_MAX;

    // Formats a distance value, printing INF for unreachable vertices
    static string show(long long d) {
        return d == INF ? "INF" : to_string(d);
    }

    // Prints the current distance array on one line
    void printDistances() const {
        cout << "    dist = [ ";
        for (int i = 0; i < numNodes; i++)
            cout << i << ":" << show(dist[i]) << "  ";
        cout << "]\n";
    }

public:
    BellmanFordGraph(int n) : numNodes(n) {}

    void addEdge(int u, int v, int w) { edges.push_back({u, v, w}); }

    // Runs Bellman-Ford from 'source'. Returns true if a negative cycle
    // reachable from the source exists.
    bool run(int source) {
        dist.assign(numNodes, INF);
        parent.assign(numNodes, -1);
        dist[source] = 0;

        cout << "Initial:\n";
        printDistances();

        // Relax every edge (n - 1) times
        for (int pass = 1; pass <= numNodes - 1; pass++) {
            cout << "\nPass " << pass << ":\n";
            for (const Edge& e : edges) {
                cout << "  Edge " << e.u << "->" << e.v << " (w=" << e.w << "): ";
                if (dist[e.u] == INF) {             // start vertex not reached yet
                    cout << "d[" << e.u << "]=INF, skip\n";
                    continue;
                }
                long long candidate = dist[e.u] + e.w;
                cout << "d[" << e.u << "]+w = " << dist[e.u] << "+(" << e.w << ") = "
                     << candidate << " vs d[" << e.v << "]=" << show(dist[e.v]);
                if (candidate < dist[e.v]) {        // relaxation succeeds
                    dist[e.v] = candidate;
                    parent[e.v] = e.u;
                    cout << "  -> update d[" << e.v << "]=" << candidate << "\n";
                } else {
                    cout << "  -> no change\n";
                }
            }
            printDistances();
        }

        // One extra check: if any edge can still be relaxed, a negative cycle exists
        cout << "\nNegative-cycle check (pass " << numNodes << "):\n";
        bool negativeCycle = false;
        for (const Edge& e : edges) {
            if (dist[e.u] != INF && dist[e.u] + e.w < dist[e.v]) {
                cout << "  Edge " << e.u << "->" << e.v << " can still be relaxed: "
                     << dist[e.u] << "+(" << e.w << ") = " << dist[e.u] + e.w
                     << " < " << dist[e.v] << "\n";
                negativeCycle = true;
            }
        }
        return negativeCycle;
    }
};

int main() {
    // Build the graph given in Task 3
    BellmanFordGraph g(5);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 3);
    g.addEdge(3, 4, -3);
    g.addEdge(4, 0, -3);

    bool hasCycle = g.run(0);

    cout << "\nResult: ";
    if (hasCycle)
        cout << "A NEGATIVE-WEIGHT CYCLE reachable from vertex 0 EXISTS.\n"
             << "Cycle 0->1->2->3->4->0 has total weight 1+1+3-3-3 = -1, "
             << "so shortest paths are not defined.\n";
    else
        cout << "No negative-weight cycle is reachable from vertex 0.\n";
    return 0;
}
