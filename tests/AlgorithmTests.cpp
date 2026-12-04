#include "vault/GraphAlgorithms.hpp"
#include "vault/LevelManager.hpp"
#include "vault/MissionController.hpp"
#include "vault/SaveManager.hpp"
#include "vault/ScoreManager.hpp"
#include "vault/Validator.hpp"

#include <cstdio>
#include <fstream>

using namespace vault;

namespace {
int failures = 0;

void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}
} // namespace

int main() {
    // 1. General graph & BFS/DFS/Components/Cycles
    Graph g(false);
    for (int i = 0; i < 5; ++i) g.addVertex("district");
    g.addEdge(0, 1, 4);
    g.addEdge(0, 2, 2);
    g.addEdge(2, 1, 1);
    g.addEdge(1, 3, 5);
    g.addEdge(2, 3, 8);
    g.addEdge(3, 4, 2);

    Trace trace{};
    auto bfs = breadthFirst(g, 0, &trace);
    check(bfs.count == 5 && bfs.parent[1] == 0, "BFS order and parent");
    check(trace.count > 0, "BFS execution trace");
    check(validateTraversal(g, 0, bfs, true).valid, "Independent BFS traversal validation");
    check(validateRepresentation(g).valid, "Representation consistency check");

    auto dfs = depthFirst(g, 0);
    check(dfs.count == 5 && validateTraversal(g, 0, dfs, false).valid, "DFS visits connected graph");

    auto cc = componentsAndCycles(g);
    check(cc.components == 1 && cc.hasCycle, "Components and undirected cycle detection");

    // Disconnected multi-component graph
    Graph disc(false);
    for (int i = 0; i < 4; ++i) disc.addVertex("d");
    disc.addEdge(0, 1, 1);
    disc.addEdge(2, 3, 1);
    auto ccDisc = componentsAndCycles(disc);
    check(ccDisc.components == 2 && !ccDisc.hasCycle, "Disconnected components without cycle");

    // 2. Dijkstra
    auto dij = dijkstra(g, 0);
    check(dij.distance[4] == 10, "Dijkstra weighted shortest path");
    check(validateShortestPath(g, 0, 4, dij).valid, "Dijkstra independent path validation");

    Graph zero(false);
    for (int i = 0; i < 4; ++i) zero.addVertex("z");
    zero.addEdge(0, 1, 0);
    zero.addEdge(1, 2, 2);
    zero.addEdge(0, 2, 9);
    auto dz = dijkstra(zero, 0);
    check(dz.distance[2] == 2 && dz.distance[3] == Infinity && validateShortestPath(zero, 0, 3, dz).valid,
          "Dijkstra zero-weight and unreachable cases");

    // 3. Bellman-Ford
    Graph neg(true);
    for (int i = 0; i < 4; ++i) neg.addVertex("x");
    neg.addEdge(0, 1, 4, 0, true);
    neg.addEdge(1, 2, -2, 0, true);
    neg.addEdge(0, 2, 5, 0, true);
    neg.addEdge(3, 3, -1, 0, true); // unreachable negative cycle
    auto bf = bellmanFord(neg, 0);
    check(!bf.negativeCycle && bf.distance[2] == 2, "Bellman-Ford ignores unreachable negative cycle");
    check(validateBellmanFord(neg, 0, bf).valid, "Independent Bellman-Ford distance validation");

    neg.addEdge(2, 1, -3, 0, true); // reachable negative cycle
    bf = bellmanFord(neg, 0);
    check(bf.negativeCycle, "Bellman-Ford detects reachable negative cycle");
    check(validateBellmanFord(neg, 0, bf).valid, "Independent reachable-cycle validation");
    check(!dijkstra(neg, 0).validInput, "Dijkstra rejects negative weights");

    // 4. MST (Kruskal & Prim)
    auto k = kruskal(g);
    auto p = prim(g, 0);
    check(k.connected && k.count == 4 && validateMst(g, k).valid, "Kruskal spanning tree validation");
    check(p.connected && validateMst(g, p).valid && p.totalWeight == k.totalWeight, "Prim agrees with Kruskal");

    Graph equal(false);
    for (int i = 0; i < 4; ++i) equal.addVertex("q");
    equal.addEdge(0, 1, 1);
    equal.addEdge(1, 2, 1);
    equal.addEdge(2, 3, 1);
    equal.addEdge(3, 0, 1);
    equal.addEdge(0, 2, 1);
    check(validateMst(equal, kruskal(equal)).valid && validateMst(equal, prim(equal, 0)).valid,
          "Equal-weight MST alternatives");

    // 5. Topological Sort
    Graph dag(true);
    for (int i = 0; i < 4; ++i) dag.addVertex("d");
    dag.addEdge(0, 2, 1, 0, true);
    dag.addEdge(1, 2, 1, 0, true);
    dag.addEdge(2, 3, 1, 0, true);
    auto topo = topologicalSort(dag);
    check(validateTopological(dag, topo).valid, "Topological ordering of DAG");
    dag.addEdge(3, 0, 1, 0, true);
    check(!topologicalSort(dag).acyclic, "Topological cycle rejection");

    // 6. Bipartite
    Graph even(false);
    for (int i = 0; i < 4; ++i) even.addVertex("e");
    even.addEdge(0, 1);
    even.addEdge(1, 2);
    even.addEdge(2, 3);
    even.addEdge(3, 0);
    check(testBipartite(even).bipartite && validateBipartite(even, testBipartite(even)).valid,
          "Even cycle is bipartite");
    even.addEdge(0, 2);
    check(!testBipartite(even).bipartite, "Odd cycle is not bipartite");

    // 7. Bridges & Articulation Points
    Graph path(false);
    for (int i = 0; i < 4; ++i) path.addVertex("p");
    path.addEdge(0, 1);
    path.addEdge(1, 2);
    path.addEdge(2, 3);
    auto critical = findCritical(path);
    check(critical.bridge[0] && critical.bridge[1] && critical.bridge[2] && critical.articulation[1] &&
              critical.articulation[2] && !critical.articulation[0],
          "Bridge and root articulation rules");
    check(validateCritical(path, critical).valid, "Independent bridge and cut-vertex removal checks");

    Graph cycle(false);
    for (int i = 0; i < 4; ++i) cycle.addVertex("c");
    cycle.addEdge(0, 1);
    cycle.addEdge(1, 2);
    cycle.addEdge(2, 3);
    cycle.addEdge(3, 0);
    auto noCuts = findCritical(cycle);
    check(validateCritical(cycle, noCuts).valid, "Cycle has no bridges or articulation points");

    // 8. Edmonds-Karp Max-Flow / Min-Cut
    Graph flow(true);
    for (int i = 0; i < 4; ++i) flow.addVertex("f");
    flow.addEdge(0, 1, 1, 3, true);
    flow.addEdge(0, 2, 1, 2, true);
    flow.addEdge(1, 2, 1, 1, true);
    flow.addEdge(1, 3, 1, 2, true);
    flow.addEdge(2, 3, 1, 3, true);
    auto mf = edmondsKarp(flow, 0, 3);
    check(mf.totalFlow == 5 && validateFlow(flow, 0, 3, mf).valid, "Edmonds-Karp and max-flow min-cut");

    Graph reverse(true);
    for (int i = 0; i < 6; ++i) reverse.addVertex("r");
    reverse.addEdge(0, 1, 1, 1, true);
    reverse.addEdge(0, 2, 1, 1, true);
    reverse.addEdge(1, 3, 1, 1, true);
    reverse.addEdge(1, 4, 1, 1, true);
    reverse.addEdge(2, 3, 1, 1, true);
    reverse.addEdge(3, 5, 1, 1, true);
    reverse.addEdge(4, 5, 1, 1, true);
    auto rerouted = edmondsKarp(reverse, 0, 5);
    check(rerouted.totalFlow == 2 && validateFlow(reverse, 0, 5, rerouted).valid,
          "Residual reverse edge reroutes flow");

    // 9. Single vertex & Practice sizes
    Graph singleton(false);
    singleton.addVertex("only");
    check(breadthFirst(singleton, 0).count == 1 && kruskal(singleton).connected, "Single-vertex graph cases");
    auto campaign = LevelManager::createGraph(9);
    auto practice = LevelManager::createGraph(4, 12, 2);
    check(campaign.vertexCount() == 6 && practice.vertexCount() == 12, "Campaign and adjustable practice graph sizes");

    // 10. ScoreManager & SaveManager
    ScoreManager sm;
    sm.reset(true, 10);
    check(sm.heatCapacity() == 17, "Route heat capacity formula ceil(1.5*10)+2 = 17");
    check(sm.calculateStars(true, 10) == 3, "Optimal 0-mistake route earns 3 stars");
    sm.recordHintUsed(3);
    check(sm.calculateStars(true, 10) == 2, "Level-3 hint reduces max stars");

    Progress pSave{};
    pSave.unlocked[0] = true;
    pSave.completed[0] = true;
    pSave.stars[0] = 3;
    pSave.darkTheme = true;
    check(SaveManager::save("test_save.sav", pSave), "SaveManager write");
    Progress pLoad = SaveManager::load("test_save.sav");
    check(pLoad.completed[0] && pLoad.stars[0] == 3 && pLoad.unlocked[1] && pLoad.darkTheme,
          "SaveManager load roundtrip");
    {
        std::ofstream bad("test_corrupt.sav", std::ios::trunc);
        bad << "999 invalid data";
    }
    Progress pBad = SaveManager::load("test_corrupt.sav");
    check(pBad.unlocked[0] && !pBad.completed[0], "SaveManager corrupted file recovery");
    std::remove("test_save.sav");
    std::remove("test_corrupt.sav");

    // 11. MissionController Automated & Manual checks for all 10 missions
    bool allAutoOk = true;
    for (int m = 0; m < 10; ++m) {
        MissionController mc;
        mc.init(m, PlayMode::Automated, 8, 1, 0);
        while (mc.stepForward()) {
        }
        int stars = 0;
        Validation v = mc.finishAndValidate(stars);
        if (!v.valid || stars < 1) {
            std::printf("  Mission %d auto failed: %s\n", m, v.message);
            allAutoOk = false;
        }
    }
    check(allAutoOk, "All 10 missions pass Automated Mode + Validator");

    // Manual Mode smoke test on Mission 1.1 (tabs + quiz) and Mission 3.1 (Kruskal)
    MissionController m11;
    m11.init(0, PlayMode::Manual);
    m11.onAction(0);
    m11.onAction(1);
    m11.onAction(2);
    m11.onAction(3);
    m11.onAction(10); // Q1: A (2)
    m11.onAction(11); // Q2: B (O(V^2))
    m11.onAction(12); // Q3: C (Adj List)
    m11.onAction(11); // Q4: B (Kruskal)
    int m11Stars = 0;
    check(m11.canFinish() && m11.finishAndValidate(m11Stars).valid && m11Stars == 3,
          "Mission 1.1 Manual Workshop & Quiz completion");

    // Manual Mode test on Mission 1.2 (BFS then DFS to completion)
    MissionController m12;
    m12.init(1, PlayMode::Manual, 8, 1, 0);
    // BFS from 0: neighbors (0->1,2), (1->3), (2->4), (3->5), (4->6), (5->7)
    m12.onVertexClick(0);
    m12.onVertexClick(1);
    m12.onVertexClick(2);
    m12.onVertexClick(3);
    m12.onVertexClick(4);
    m12.onVertexClick(5);
    m12.onVertexClick(6);
    m12.onVertexClick(7);
    // Now in Phase 2 (DFS) from 0: walk 0->1->2->3->4->5->6->7
    m12.onVertexClick(0);
    m12.onVertexClick(1);
    m12.onVertexClick(2);
    m12.onVertexClick(3);
    m12.onVertexClick(4);
    m12.onVertexClick(5);
    m12.onVertexClick(6);
    m12.onVertexClick(7);
    int m12Stars = 0;
    check(m12.isManualComplete() && m12.finishAndValidate(m12Stars).valid && m12Stars == 3,
          "Mission 1.2 Manual BFS + DFS completion");

    std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
