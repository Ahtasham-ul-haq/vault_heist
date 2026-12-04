# Algorithm Test Report

**Suite:** `vault_tests` (`tests/AlgorithmTests.cpp`)  
**Build Configuration:** Release & Debug (`x64`, MSVC C++17)  
**Result:** 37 / 37 assertions passed (`0 failure(s)`).

## Covered Cases

- **General Graph Cases:** Connected graph, disconnected 2-component graph, single-vertex graph, multi-path graph, representation degree-sum consistency (`2E`).
- **BFS & DFS:** Traversal order, parent-edge validity, execution trace generation, connected component counting, undirected cycle detection.
- **Dijkstra:** Multiple routes, zero-weight edges, unreachable destination (`Infinity`), negative-weight input rejection (`validInput == false`).
- **Bellman-Ford:** Negative edges without negative cycle, reachable negative-cycle detection, ignoring unreachable negative self-loops/cycles.
- **Kruskal & Prim MST:** Connected weighted graph, `V - 1` edge count, cycle prevention via Union-Find, equal-weight alternative MSTs, Prim/Kruskal total weight agreement.
- **Kahn's Topological Sort:** Valid DAG ordering, directed cycle rejection.
- **Bipartite BFS:** Even cycle (bipartite), odd cycle conflict detection (non-bipartite).
- **Bridges & Articulation Points:** Simple path (bridges + non-root cut vertices + root non-cut rule), simple cycle (no bridges or articulation points).
- **Edmonds-Karp Max-Flow:** Multiple augmenting paths, capacity constraints, flow conservation, reverse residual edge rerouting, Max-Flow = Min-Cut equality.
- **Game Systems:** `ScoreManager` heat capacity (`ceil(1.5 * optimal) + 2`) & hint star reduction, `SaveManager` roundtrip & corrupted file recovery, `MissionController` automated completion across all 10 missions, and Mission 1.1 Manual Workshop & Quiz completion.
