// Task 3: Graph connectivity and connected components (undirected graph)
//
// Methodology: Breadth-First Search (BFS)
//   A BFS started at a vertex visits every vertex reachable from it, which in an
//   undirected graph is exactly one connected component. The program scans all
//   vertices and starts a new BFS at each one that is still unvisited, so the
//   number of searches equals the number of components. An isolated vertex has no
//   neighbors, so its BFS visits only itself and it forms its own component.
//
// Justification:
//   BFS finds the components in linear time, and its explicit queue avoids the
//   deep recursion that a recursive DFS could need on a large graph. An adjacency
//   list uses O(V + E) space, while an adjacency matrix would need O(V^2).
//
// Complexity:
//   Time:  O(V + E). Each vertex is enqueued once and each edge is examined twice.
//   Space: O(V) for the visited array, queue and components, plus O(V + E) for
//          the adjacency list.

#include <iostream>
#include <queue>
#include <vector>

class UndirectedGraph {
private:
    int vertexCount;                        // Number of vertices (V)
    std::vector<std::vector<int>> adjList;  // adjList[u] holds the neighbors of u

    // Returns all vertices reachable from 'start' and marks them as visited
    std::vector<int> bfs(int start, std::vector<bool>& visited) const {
        std::vector<int> component;
        std::queue<int> toVisit;

        visited[start] = true;
        toVisit.push(start);

        while (!toVisit.empty()) {
            int u = toVisit.front();
            toVisit.pop();
            component.push_back(u);

            for (int v : adjList[u]) {
                if (!visited[v]) {
                    visited[v] = true;  // Mark when enqueued so v is added only once
                    toVisit.push(v);
                }
            }
        }
        return component;
    }

public:
    // Creates a graph with no edges, labelled 0 to vertices - 1
    explicit UndirectedGraph(int vertices)
        : vertexCount(vertices), adjList(vertices) {}

    // Adds an edge between u and v. Returns false if either label is invalid.
    bool addEdge(int u, int v) {
        if (u < 0 || u >= vertexCount || v < 0 || v >= vertexCount) {
            return false;
        }

        // An undirected edge is stored in both directions
        adjList[u].push_back(v);
        adjList[v].push_back(u);
        return true;
    }

    // Returns the connected components, each as a list of its vertices
    std::vector<std::vector<int>> findComponents() const {
        std::vector<std::vector<int>> components;
        std::vector<bool> visited(vertexCount, false);

        for (int u = 0; u < vertexCount; u++) {
            // An unvisited vertex belongs to a component not found yet
            if (!visited[u]) {
                components.push_back(bfs(u, visited));
            }
        }
        return components;
    }
};

int main() {
    int V, E;

    std::cout << "Enter the number of vertices and edges: ";
    if (!(std::cin >> V >> E) || V <= 0 || E < 0) {
        std::cout << "Invalid input: V must be positive and E cannot be negative.\n";
        return 1;
    }

    UndirectedGraph graph(V);

    // Read E undirected edges
    std::cout << "Enter " << E << " edges (u v):\n";
    for (int i = 0; i < E; i++) {
        int u, v;
        if (!(std::cin >> u >> v)) {
            std::cout << "Invalid input: each edge needs two integers.\n";
            return 1;
        }
        if (!graph.addEdge(u, v)) {
            std::cout << "Invalid edge. Vertices must be from 0 to " << V - 1
                      << ". Enter it again:\n";
            i--;  // Do not count the rejected edge
        }
    }

    std::vector<std::vector<int>> components = graph.findComponents();

    // A graph is connected when it has exactly one component
    if (components.size() == 1) {
        std::cout << "The graph is connected.\n";
    } else {
        std::cout << "The graph is not connected.\n";
        std::cout << "Number of connected components: " << components.size() << "\n";
    }

    // Display the vertices of each component
    for (size_t i = 0; i < components.size(); i++) {
        std::cout << "Component " << i + 1 << ": ";
        for (int vertex : components[i]) {
            std::cout << vertex << " ";
        }
        std::cout << "\n";
    }

    return 0;
}
