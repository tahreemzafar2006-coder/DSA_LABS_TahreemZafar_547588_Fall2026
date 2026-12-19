// CS-250 Lab 13 - Task 1
// Dijkstra's Algorithm: shortest distance from a source node to every other
// node in a directed graph with non-negative edge weights.

#include <iostream>
#include <vector>
#include <queue>
#include <climits>
#include <utility>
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

public:
    static constexpr long long INF = LLONG_MAX;   // marks an unreachable node

    // Constructor: creates a graph with n nodes and no edges
    Graph(int n) : numNodes(n), adjList(n) {}

    // Adds a directed edge u -> v with weight w
    void addEdge(int u, int v, int w) {
        adjList[u].push_back({v, w});
    }

    // Runs Dijkstra's algorithm from 'source' and returns the distance array
    vector<long long> dijkstra(int source) const {
        vector<long long> dist(numNodes, INF);   // shortest distance found so far
        vector<bool> finalized(numNodes, false); // set S: distances that are final

        // Min priority queue of (distance, node); smallest distance on top
        priority_queue<pair<long long, int>,
                       vector<pair<long long, int>>,
                       greater<pair<long long, int>>> pq;

        dist[source] = 0;
        pq.push({0, source});

        while (!pq.empty()) {
            int v = pq.top().second;   // node with the smallest distance
            pq.pop();

            if (finalized[v]) continue;   // skip outdated queue entries
            finalized[v] = true;          // distance of v is now final

            // Relax every edge leaving v
            for (const Edge& e : adjList[v]) {
                int u = e.to;
                if (!finalized[u] && dist[v] + e.weight < dist[u]) {
                    dist[u] = dist[v] + e.weight;   // shorter path found via v
                    pq.push({dist[u], u});          // "update" priority in Q
                }
            }
        }
        return dist;
    }

    int size() const { return numNodes; }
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

    int source;
    cout << "Enter source node: ";
    cin >> source;
    if (source < 0 || source >= n) {
        cout << "Invalid source node.\n";
        return 1;
    }

    vector<long long> dist = g.dijkstra(source);

    // Print the shortest distance to every node ("INF" if unreachable)
    cout << "\nShortest distances from node " << source << ":\n";
    for (int i = 0; i < n; i++) {
        cout << "Node " << i << " : ";
        if (dist[i] == Graph::INF) cout << "INF";
        else cout << dist[i];
        cout << "\n";
    }
    return 0;
}
