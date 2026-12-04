# University Report Outline (4–6 Pages) & Evidence Checklist

## Report Outline

1. **Introduction & Objectives (0.5–1 page)**
   - Motivation for *Vault Heist: The Escape Network* as an interactive DAA learning tool.
   - Problem statement: visualizing graph representations and ten core algorithms with manual decision-making and automated step-by-step tracing.
   - Technology constraints (C++17, SFML 3.0, CMake, zero STL containers/algorithms).

2. **System Architecture (1 page)**
   - Separation of `vault_core` (SFML-independent graph/algorithm/validation/scoring/save engine) from the SFML 3.0 presentation layer (`Renderer`, `StatePanel`, `AudioManager`, `Game`).
   - Hybrid memory model: fixed-capacity arrays (`MaxVertices = 64`, `MaxEdges = 256`) and explicit `new[]`/`delete[]` ownership in `Trace` and `AudioManager`.

3. **Graph Representation (0.75 page)**
   - Adjacency List (`Arc` array + `heads_[]`), Edge List (`edges_[]`), and Adjacency Matrix derivation (Mission 1.1).
   - Space/time trade-offs: `O(V + E)` vs `O(V^2)` vs `O(E)`.

4. **Algorithm Implementation (1.5 pages)**
   - State-snapshot execution model (`Trace` + `StepSnapshot`) powering both Automated Mode and Manual Mode.
   - Summary of all 10 missions: BFS/DFS, Dijkstra (custom binary min-heap), Bellman-Ford (reachable negative cycles), Kruskal (merge sort + Union-Find), Prim (min-heap), Kahn's Topological Sort, Bipartite BFS, Low-Link Bridges/Articulation Points, Edmonds-Karp Max-Flow/Min-Cut.

5. **Complexity Analysis (0.5 page)**
   - Table of time and space complexities matching the actual C++17 implementations.

6. **Testing & Correctness Validation (0.75 page)**
   - Independent `Validator` design (e.g., component-removal verification for bridges/cut vertices, flow conservation + min-cut check).
   - Summary of the 37 automated test cases in `AlgorithmTests.cpp`.

7. **Limitations & Conclusion (0.5 page)**
   - Bounded graph size for visual clarity, synthesized audio, and educational takeaways.

---

## Screenshot / Evidence Checklist (For Demonstration)

For each of the 10 missions, capture:
1. **Initial Graph & Parameters:** Graph layout, weights/capacities, initial `StatePanel` values.
2. **Intermediate Execution State:** Active frontier/current vertex, updated `d[v]` / `indegree` / `disc/low` / `Union-Find` / `residual` values.
3. **Final Output:** Highlighted shortest path, MST, topological order, 2-coloring, bridges/cut vertices, or max-flow/min-cut.
4. **Validation Result Screen:** `Mission Result` screen showing star rating (`0–3`), mistakes, hints used, and `Validator` confirmation message.
