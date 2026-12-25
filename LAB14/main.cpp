// main.cpp
// CS-250 Lab 14 (Open Ended Lab): NUST campus fibre network planning with
// two implementations of Prim's minimum spanning tree algorithm.
//
//   Version A : PrimArray.h  - no heap, adjacency matrix, O(V^2)
//   Version B : PrimHeap.h   - indexed binary min-heap, adjacency list, O(E log V)
//
// Usage (command-line arguments are optional; with none, everything runs):
//   Lab14.exe            campus model + tests + sensitivity + full benchmark
//   Lab14.exe campus     campus MST only
//   Lab14.exe test       correctness tests only
//   Lab14.exe sens       sensitivity analysis only
//   Lab14.exe bench      full benchmark only
//   Lab14.exe quick      everything, with a smaller benchmark
//
// Sources: Prim's algorithm and the binary heap follow the course lecture
// slides and Cormen et al., "Introduction to Algorithms", 3rd ed., Ch. 6
// (heaps) and Ch. 23 (MST). No third-party code is used.
#include <cstdio>
#include <cstring>
#include "Experiments.h"

int main(int argc, char** argv) {
    const char* mode = argc > 1 ? argv[1] : "all";
    bool all = std::strcmp(mode, "all") == 0, quick = std::strcmp(mode, "quick") == 0;

    std::printf("CS-250 Lab 14 - Campus fibre network planning with Prim's MST\n");
    std::printf("NOTE: campus lengths and unit costs are ESTIMATES; benchmark times are MEASUREMENTS.\n");

    bool testsOk = true;
    if (all || quick || !std::strcmp(mode, "campus")) runCampus();
    if (all || quick || !std::strcmp(mode, "test"))   testsOk = runCorrectnessTests();
    if (all || quick || !std::strcmp(mode, "sens"))   runSensitivity();
    if (all || quick || !std::strcmp(mode, "bench"))  runBenchmark(quick);

    if (!testsOk) std::printf("\nSOME CORRECTNESS TESTS FAILED - see above.\n");
    return testsOk ? 0 : 1;
}
