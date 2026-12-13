// Task 2: Topological Sort on a user-defined directed graph
// Reuses the DirectedGraph class from Task 1.

#include <iostream>
#include <vector>
#include "DirectedGraph.h"

int main() {
    int V, E;

    std::cout << "Enter the number of vertices and edges: ";
    if (!(std::cin >> V >> E) || V <= 0 || E < 0) {
        std::cout << "Invalid input: V must be positive and E cannot be negative.\n";
        return 1;
    }

    DirectedGraph graph(V, 0);  // Vertices are labelled 0 to V - 1

    // Read E directed edges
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

    // The sort succeeds only if all V vertices are processed
    std::vector<int> order;
    if (graph.topologicalSort(order)) {
        std::cout << "Topological Ordering: ";
        for (int vertex : order) {
            std::cout << vertex << " ";
        }
        std::cout << "\n";
    } else {
        std::cout << "The graph contains a cycle. Topological Sort is not possible.\n";
    }

    return 0;
}
