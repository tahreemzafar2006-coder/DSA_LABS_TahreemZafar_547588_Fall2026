// CS-250 Lab 13 - Task 2
// Extends Task 1: Dijkstra's Algorithm with shortest path reconstruction.
// Prints the shortest distance and the sequence of nodes from source to target.

#include <iostream>
#include <vector>
#include <queue>
#include <climits>
#include <utility>
#include <algorithm>
using namespace std;

// Represents a directed, weighted edge to a neighbouring node
struct Edge {
    int to;      // destination node
    int weight;  // non-negative cost of the edge
};

// Directed weighted graph stored as an adjacency list
class Graph {
private:
    int numNodes;                    // number of vertices (0 .. numNodes-1)
    vector<vector<Edge>> adjList;    // adjList[u] = all edges leaving u
    vector<long long> dist;          // result of the last dijkstra() call
    vector<int> parent;              // parent[v] = predecessor of v on shortest path

public:
    static constexpr long long INF = LLONG_MAX;   // marks an unreachable node

    // Constructor: creates a graph with n nodes and no edges
    Graph(int n) : numNodes(n), adjList(n) {}

    // Adds a directed edge u -> v with weight w
    void addEdge(int u, int v, int w) {
        adjList[u].push_back({v, w});
    }

    // Runs Dijkstra's algorithm from 'source', filling dist[] and parent[]
    void dijkstra(int source) {
        dist.assign(numNodes, INF);
        parent.assign(numNodes, -1);              // -1 means "no predecessor"
        vector<bool> finalized(numNodes, false);  // set S of finalized nodes

        // Min priority queue of (distance, node)
        priority_queue<pair<long long, int>,
                       vector<pair<long long, int>>,
                       greater<pair<long long, int>>> pq;

        dist[source] = 0;
        pq.push({0, source});

        while (!pq.empty()) {
            int v = pq.top().second;
            pq.pop();

            if (finalized[v]) continue;   // ignore stale entries
            finalized[v] = true;

            // Relax all outgoing edges of v
            for (const Edge& e : adjList[v]) {
                int u = e.to;
                if (!finalized[u] && dist[v] + e.weight < dist[u]) {
                    dist[u] = dist[v] + e.weight;
                    parent[u] = v;              // remember how we reached u
                    pq.push({dist[u], u});
                }
            }
        }
    }

    // Returns the distance to 'target' computed by the last dijkstra() call
    long long distanceTo(int target) const { return dist[target]; }

    // Rebuilds the path to 'target' by following parent[] back to the source
    vector<int> pathTo(int target) const {
        vector<int> path;
        if (dist[target] == INF) return path;   // unreachable: empty path
        for (int v = target; v != -1; v = parent[v])
            path.push_back(v);
        reverse(path.begin(), path.end());      // source ... target order
        return path;
    }
};

int main() {
    int n, m;
    cout << "Enter number of nodes: ";
    cin >> n;
    cout << "Enter number of edges: ";
    cin >> m;

    Graph g(n);
    cout << "Enter edges (source destination weight), nodes numbered 0 to " << n - 1 << ":\n";
    for (int i = 0; i < m; i++) {
        int u, v, w;
        cin >> u >> v >> w;
        // Validate input: nodes must exist and weights must be non-negative
        if (u < 0 || u >= n || v < 0 || v >= n || w < 0) {
            cout << "Invalid edge skipped: " << u << " " << v << " " << w << "\n";
            continue;
        }
        g.addEdge(u, v, w);
    }

    int source, target;
    cout << "Enter source node: ";
    cin >> source;
    cout << "Enter target node: ";
    cin >> target;
    if (source < 0 || source >= n || target < 0 || target >= n) {
        cout << "Invalid source or target node.\n";
        return 1;
    }

    g.dijkstra(source);

    // Output the distance and the path from source to target
    cout << "\nShortest distance from " << source << " to " << target << ": ";
    if (g.distanceTo(target) == Graph::INF) {
        cout << "INF\nNo path exists from " << source << " to " << target << ".\n";
        return 0;
    }
    cout << g.distanceTo(target) << "\n";

    vector<int> path = g.pathTo(target);
    cout << "Shortest path: ";
    for (size_t i = 0; i < path.size(); i++) {
        cout << path[i];
        if (i + 1 < path.size()) cout << " -> ";
    }
    cout << "\n";
    return 0;
}
