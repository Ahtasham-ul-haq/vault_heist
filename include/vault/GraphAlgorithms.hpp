#pragma once

#include "vault/Graph.hpp"

namespace vault {

constexpr int Infinity = 0x3fffffff;

enum class StepKind {
    Started,
    VisitVertex,
    ExamineEdge,
    RelaxEdge,
    RejectEdge,
    Finish,
    NegativeCycle
};

enum class VisState : unsigned char {
    Unvisited = 0,
    Frontier = 1,
    Current = 2,
    Visited = 3,
    Accepted = 4,
    Rejected = 5
};

struct StepSnapshot {
    VisState vertexState[MaxVertices]{};
    VisState edgeState[MaxEdges]{};
    int primary[MaxVertices]{};   // distance / indegree / color / discovery / BFS order
    int secondary[MaxVertices]{}; // predecessor / low-link / parent
    int container[MaxVertices]{}; // queue / stack / settled order / topo order
    int containerCount = 0;
    int metricA = 0; // totalWeight / totalFlow / pass / components / steps
    int metricB = 0; // cutCapacity / edgeCount / cycleFlag
};

struct AlgorithmStep {
    StepKind kind{};
    int from = -1;
    int to = -1;
    int edgeId = -1;
    int value = 0;
    char note[96]{};
    StepSnapshot snapshot{};
};

class Trace {
public:
    Trace() noexcept = default;
    ~Trace() noexcept;
    Trace(const Trace& other);
    Trace& operator=(const Trace& other);
    Trace(Trace&& other) noexcept;
    Trace& operator=(Trace&& other) noexcept;

    void clear() noexcept;
    bool push(const AlgorithmStep& step) noexcept;

    int count = 0;
    bool truncated = false;
    AlgorithmStep* steps = nullptr;

private:
    int capacity_ = 0;
    bool ensureCapacity(int minCap) noexcept;
};

struct TraversalResult {
    int order[MaxVertices]{};
    int parent[MaxVertices]{};
    int count = 0;
    int components = 0;
    bool hasCycle = false;
};

struct ShortestPathResult {
    int distance[MaxVertices]{};
    int predecessor[MaxVertices]{};
    int settledOrder[MaxVertices]{};
    int settledCount = 0;
    bool negativeCycle = false;
    bool validInput = true;
};

struct MstResult {
    int edgeIds[MaxVertices]{};
    int count = 0;
    int totalWeight = 0;
    bool connected = false;
};

struct TopologicalResult {
    int order[MaxVertices]{};
    int count = 0;
    bool acyclic = false;
};

struct BipartiteResult {
    int color[MaxVertices]{};
    bool bipartite = true;
    int conflictFrom = -1;
    int conflictTo = -1;
};

struct CriticalResult {
    bool bridge[MaxEdges]{};
    bool articulation[MaxVertices]{};
    int discovery[MaxVertices]{};
    int low[MaxVertices]{};
};

struct FlowResult {
    int flow[MaxEdges]{};
    int residual[MaxVertices][MaxVertices]{};
    bool sourceSide[MaxVertices]{};
    int totalFlow = 0;
    int cutCapacity = 0;
};

TraversalResult breadthFirst(const Graph&, int start, Trace* = nullptr) noexcept;
TraversalResult depthFirst(const Graph&, int start, Trace* = nullptr) noexcept;
TraversalResult componentsAndCycles(const Graph&, Trace* = nullptr) noexcept;
ShortestPathResult dijkstra(const Graph&, int start, Trace* = nullptr) noexcept;
ShortestPathResult bellmanFord(const Graph&, int start, Trace* = nullptr) noexcept;
MstResult kruskal(const Graph&, Trace* = nullptr) noexcept;
MstResult prim(const Graph&, int start, Trace* = nullptr) noexcept;
TopologicalResult topologicalSort(const Graph&, Trace* = nullptr) noexcept;
BipartiteResult testBipartite(const Graph&, Trace* = nullptr) noexcept;
CriticalResult findCritical(const Graph&, Trace* = nullptr) noexcept;
FlowResult edmondsKarp(const Graph&, int source, int sink, Trace* = nullptr) noexcept;

} // namespace vault
