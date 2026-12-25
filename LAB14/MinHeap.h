// MinHeap.h
// Indexed binary min-heap written for this lab (no std::priority_queue), so
// that the heap operations and their costs are fully visible.
//
// Stores vertex ids ordered by key. pos_[v] records where v sits in the heap
// array, which makes decreaseKey O(log V) instead of requiring a search.
//
//   push        O(log V)
//   popMin      O(log V)
//   decreaseKey O(log V)
//   contains    O(1)
#pragma once
#include <vector>
#include <cassert>
#include "Graph.h"

class IndexedMinHeap {
public:
    explicit IndexedMinHeap(int capacity)
        : pos_(capacity, -1), key_(capacity, INF_W), comparisons_(0) {
        heap_.reserve(capacity);
    }

    bool empty() const { return heap_.empty(); }
    int size() const { return (int)heap_.size(); }
    bool contains(int v) const { return pos_[v] >= 0; }
    long long comparisons() const { return comparisons_; }

    void push(int v, Weight k) {
        assert(!contains(v));
        key_[v] = k;
        heap_.push_back(v);
        pos_[v] = (int)heap_.size() - 1;
        siftUp(pos_[v]);
    }

    // Lowers v's key and restores heap order by moving v toward the root.
    void decreaseKey(int v, Weight k) {
        assert(contains(v) && k <= key_[v]);
        key_[v] = k;
        siftUp(pos_[v]);
    }

    // Removes and returns the vertex with the smallest key.
    int popMin() {
        assert(!empty());
        int top = heap_[0];
        swapNodes(0, (int)heap_.size() - 1);
        heap_.pop_back();
        pos_[top] = -1;
        if (!heap_.empty()) siftDown(0);
        return top;
    }

private:
    std::vector<int> heap_;     // heap_[i] = vertex id
    std::vector<int> pos_;      // pos_[v]  = index in heap_, or -1
    std::vector<Weight> key_;   // key_[v]  = priority of v
    long long comparisons_;

    bool less(int i, int j) { ++comparisons_; return key_[heap_[i]] < key_[heap_[j]]; }

    void swapNodes(int i, int j) {
        int vi = heap_[i], vj = heap_[j];
        heap_[i] = vj; heap_[j] = vi;
        pos_[vj] = i;  pos_[vi] = j;
    }

    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!less(i, p)) break;
            swapNodes(i, p);
            i = p;
        }
    }

    void siftDown(int i) {
        int n = (int)heap_.size();
        for (;;) {
            int l = 2 * i + 1, r = l + 1, smallest = i;
            if (l < n && less(l, smallest)) smallest = l;
            if (r < n && less(r, smallest)) smallest = r;
            if (smallest == i) break;
            swapNodes(i, smallest);
            i = smallest;
        }
    }
};
