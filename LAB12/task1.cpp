// Task 1: Topological Sort on a predefined directed acyclic graph

#include <iostream>
#include <utility>
#include <vector>
#include "DirectedGraph.h"

int main() {
    // Build the graph given in the manual, with vertices labelled 1 to 8
    DirectedGraph graph(8, 1);

    const std::vector<std::pair<int, int>> edges = {
        {1, 2}, {1, 5}, {2, 6}, {6, 3}, {3, 4},
        {3, 7}, {6, 7}, {7, 4}, {7, 8}, {4, 8}
    };

    for (const auto& edge : edges) {
        graph.addEdge(edge.first, edge.second);
    }

    graph.displayDegrees();

    // Sort the graph and display the result
    std::vector<int> order;
    if (graph.topologicalSort(order)) {
        std::cout << "\nTopological ordering: ";
        for (int vertex : order) {
            std::cout << vertex << " ";
        }
        std::cout << "\n";
    } else {
        std::cout << "\nThe graph contains a cycle. Topological Sort is not possible.\n";
    }

    return 0;
}
