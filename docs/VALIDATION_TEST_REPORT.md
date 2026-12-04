# Validation Test Report

**Component:** `Validator` (`include/vault/Validator.hpp`, `src/Validator.cpp`)

The `Validator` runs independently of the algorithm execution engine and `MissionController` before awarding stars or unlocking subsequent campaign missions.

| Validator Function | Independent Checks Performed |
|---|---|
| `validateRepresentation` | Verifies edge list matches adjacency list, symmetric arcs for undirected graphs, and degree sum equals `2E` (undirected) or `E` (directed). |
| `validateTraversal` | Verifies start vertex, no duplicate visits, every parent edge exists in `Graph`, BFS non-decreasing level depth, and reachability completeness. |
| `validateShortestPath` | Rejects negative weights, verifies predecessor path edges sum to reported distance, and compares against an independent shortest-path reference. |
| `validateBellmanFord` | Runs independent `V-1` relaxation + `V`-th pass check; verifies reachable negative-cycle flag and all vertex distances. |
| `validateMst` | Verifies `V-1` edges, no directed edges, acyclicity via independent Union-Find, weight sum, and minimum weight against reference. |
| `validateTopological` | Verifies all `V` vertices appear once and every directed edge `(u, v)` satisfies `pos[u] < pos[v]`. |
| `validateBipartite` | Verifies all vertices are colored and no edge connects same-colored endpoints (or confirms odd-cycle conflict). |
| `validateCritical` | Independently removes each edge/vertex and recounts connected components to verify every reported bridge and articulation point. |
| `validateFlow` | Verifies `0 <= flow <= capacity`, flow conservation at intermediate vertices, and `totalFlow == cutCapacity == -net[source]`. |
