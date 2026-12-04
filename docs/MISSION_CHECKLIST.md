# Mission Checklist (All 10 Missions)

| Mission | Act | Manual Mode | Automated Mode | Validator | State Panel | Status |
|---|---|---|---|---|---|---|
| 1.1 Map the City | Act 1 | Matrix/AdjList/EdgeList tabs + 4-question Quiz | Components & cycle trace | `validateRepresentation` | Vertex degrees & V/E | Complete |
| 1.2 Scout the Districts | Act 1 | Phase 1 BFS + Phase 2 DFS + Backtrack | BFS & DFS step snapshots | `validateTraversal` | Active Queue/Stack & Parents | Complete |
| 2.1 Fastest Escape | Act 2 | Pick min vertex + relax neighbor edges | Dijkstra min-heap trace | `validateShortestPath` | `d[v]`, `p[v]`, Route Heat | Complete |
| 2.2 Toll Trap | Act 2 | Individual edge relax OR Run Pass + Neg-Cycle check | Bellman-Ford pass trace | `validateBellmanFord` | Pass #, `d[v]`, `p[v]` | Complete |
| 3.1 Build the Tunnel | Act 3 | Sorted edge Accept / Reject with Union-Find | Kruskal step trace | `validateMst` | MST weight, edges, UF roots | Complete |
| 3.2 Power the District | Act 3 | Pick start + click min crossing edge | Prim min-heap trace | `validateMst` | MST weight, edges, IN/OUT | Complete |
| 4.1 Schedule the Heist | Act 4 | Click indegree-0 vertices + Report Cycle | Kahn's topological trace | `validateTopological` | Indegree array & Order | Complete |
| 4.2 Crew Assignment | Act 4 | Group A/B toggle + assign + Report Odd Cycle | Bipartite BFS trace | `validateBipartite` | Group A / B assignments | Complete |
| 5.1 Find the Weak Point | Act 5 | Mark bridges & articulation points + Verify | Low-link DFS trace | `validateCritical` | `disc[v]` and `low[v]` | Complete |
| 5.2 Escape Capacity | Act 5 | Build augmenting path + Augment + Confirm Max-Flow | Edmonds-Karp + Min-Cut | `validateFlow` | Path, Bottleneck, Flow/Cut | Complete |
