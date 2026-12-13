// DirectedGraph.h
// Directed graph class shared by Task 1 and Task 2.

#ifndef DIRECTED_GRAPH_H
#define DIRECTED_GRAPH_H

#include <iostream>
#include <queue>
#include <vector>

class DirectedGraph {
private:
    int vertexCount;                        // Number of vertices (V)
    int firstLabel;                         // Label of the first vertex (1 in Task 1, 0 in Task 2)
    std::vector<std::vector<int>> adjList;  // adjList[u] holds every v with an edge u -> v

public:
    // Creates a graph with no edges, labelled firstLabel to firstLabel + vertices - 1
    DirectedGraph(int vertices, int firstLabel)
        : vertexCount(vertices), firstLabel(firstLabel), adjList(vertices) {}

    // Adds the directed edge u -> v. Returns false if either label is invalid.
    bool addEdge(int u, int v) {
        // Convert labels to array indices
        int from = u - firstLabel;
        int to = v - firstLabel;

        if (from < 0 || from >= vertexCount || to < 0 || to >= vertexCount) {
            return false;
        }

        adjList[from].push_back(to);
        return true;
    }

    // Counts the incoming edges of every vertex. Time: O(V + E)
    std::vector<int> calculateInDegrees() const {
        std::vector<int> inDegree(vertexCount, 0);

        for (int u = 0; u < vertexCount; u++) {
            for (int v : adjList[u]) {
                inDegree[v]++;  // Edge u -> v enters v
            }
        }
        return inDegree;
    }

    // Displays the in-degree and out-degree of every vertex
    void displayDegrees() const {
        std::vector<int> inDegree = calculateInDegrees();

        std::cout << "Vertex\tIn-degree\tOut-degree\n";
        for (int u = 0; u < vertexCount; u++) {
            // The out-degree is the length of the vertex's adjacency list
            std::cout << u + firstLabel << "\t" << inDegree[u] << "\t\t"
                      << adjList[u].size() << "\n";
        }
    }

    // Queue-based Topological Sort (Kahn's algorithm).
    // Stores the vertex labels in 'order' and returns true if all vertices were
    // processed. Returns false if a cycle prevents a complete ordering.
    // Time: O(V + E), auxiliary space: O(V)
    bool topologicalSort(std::vector<int>& order) const {
        order.clear();
        std::vector<int> inDegree = calculateInDegrees();
        std::queue<int> ready;  // Vertices with no unprocessed incoming edges

        // Step 1: enqueue all vertices with in-degree zero
        for (int u = 0; u < vertexCount; u++) {
            if (inDegree[u] == 0) {
                ready.push(u);
            }
        }

        // Steps 2 and 3: process vertices until the queue is empty
        while (!ready.empty()) {
            int u = ready.front();
            ready.pop();
            order.push_back(u + firstLabel);

            // Remove the outgoing edges of u by reducing its neighbors' in-degrees
            for (int v : adjList[u]) {
                inDegree[v]--;
                if (inDegree[v] == 0) {
                    ready.push(v);
                }
            }
        }

        // Vertices on a cycle never reach in-degree zero, so they are never processed
        return static_cast<int>(order.size()) == vertexCount;
    }
};

#endif
