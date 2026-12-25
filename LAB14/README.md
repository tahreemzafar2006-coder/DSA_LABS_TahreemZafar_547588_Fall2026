# CS-250 Lab 14: Campus fibre network planning with Prim's MST

## Files
| File | Purpose |
|---|---|
| `Graph.h` | `Edge`, `MSTResult`, `OpCounter`, `AdjMatrixGraph`, `AdjListGraph` |
| `MinHeap.h` | `IndexedMinHeap`: binary min-heap with `decreaseKey` (written from scratch) |
| `PrimArray.h` | **Version A**: Prim without a heap. Adjacency matrix with a linear scan, Θ(V²) |
| `PrimHeap.h` | **Version B**: Prim with a binary min-heap. Adjacency list, O((V+E) log V) |
| `Verify.h` | Spanning-tree check, cycle-property optimality certificate, Kruskal oracle, brute force |
| `CampusModel.h` | Buildings, candidate duct/trench links and the cost model (**all estimates**) |
| `Experiments.h` | Correctness tests, sensitivity analysis, benchmark |
| `main.cpp` | Entry point |

## Build in Visual Studio
1. Create a new **Empty Project (C++)**.
2. Add `main.cpp` under *Source Files* and the `.h` files under *Header Files*.
3. Set the configuration to **Release | x64**. Debug timings are not meaningful.
4. Press Ctrl+F5. To run only one part, set an argument under *Project → Properties → Debugging → Command Arguments*:
   `campus`, `test`, `sens`, `bench` or `quick`.

From a Developer Command Prompt: `cl /O2 /EHsc /std:c++14 main.cpp /Fe:Lab14.exe`

Output files are written to the working directory:
- `campus_mst.dot`: network sketch. Render it with `dot -Tpng campus_mst.dot -o campus_mst.png`.
- `benchmark_results.csv`: median time for each case.
- `benchmark_raw.csv`: every run, kept as the original results.

## Reproducibility
- Random graphs use fixed seeds (`12345 + V` in the benchmark, fixed seeds in the tests), so every run uses the same graphs.
- Both versions receive the same edge list. Only the MST computation is timed, not building the graph.
- Each case gets one warm-up run and then 7 timed runs. The run order alternates between A,B and B,A, and the median is reported.
- Machine-independent operation counts are reported alongside the times.
- Record your CPU, RAM, compiler version and build configuration in the report.

## Regenerating the Word report
`report/make_report.js` builds `CS250_Lab14_OEL_Report.docx` (needs Node.js):
```
cd report
npm install
node make_report.js
```
**Warning:** this overwrites the existing report, including any screenshots pasted into it. To keep your edited copy, pass a different output file: `node make_report.js .. new_report.docx`.

## Estimates vs measurements
- **Estimates:** every length, unit cost and road-crossing count in `CampusModel.h`.
- **Measurements:** benchmark times and operation counts produced by the program on your machine.
