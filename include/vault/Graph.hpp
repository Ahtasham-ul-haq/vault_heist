#pragma once

#include <cstddef>

namespace vault {

constexpr int MaxVertices = 64;
constexpr int MaxEdges = 256;
constexpr int MaxAdjacency = MaxEdges * 2;
constexpr int MaxCampaignVertices = 20;

struct Vertex {
    int id = -1;
    char label[24]{};
    float x = 0.0f;
    float y = 0.0f;
};

struct Edge {
    int id = -1;
    int from = -1;
    int to = -1;
    int weight = 0;
    int capacity = 0;
    bool directed = false;
};

struct Arc {
    int edgeId = -1;
    int to = -1;
    int next = -1;
};

class Graph {
public:
    explicit Graph(bool directed = false) noexcept;

    void clear(bool directed = false) noexcept;
    bool addVertex(const char* label, float x = 0.0f, float y = 0.0f) noexcept;
    bool addEdge(int from, int to, int weight = 1, int capacity = 0, bool directed = false) noexcept;

    int vertexCount() const noexcept { return vertexCount_; }
    int edgeCount() const noexcept { return edgeCount_; }
    bool isDirected() const noexcept { return directed_; }

    const Vertex* vertex(int id) const noexcept;
    const Edge* edge(int id) const noexcept;
    int firstArc(int vertexId) const noexcept;
    const Arc* arc(int arcId) const noexcept;

    int outDegree(int vertexId) const noexcept;
    int inDegree(int vertexId) const noexcept;
    int degree(int vertexId) const noexcept;

    bool hasEdge(int from, int to) const noexcept;
    int edgeBetween(int from, int to) const noexcept;
    int undirectedEdgeBetween(int u, int v) const noexcept;
    int edgeWeightBetween(int from, int to) const noexcept;

private:
    Vertex vertices_[MaxVertices]{};
    Edge edges_[MaxEdges]{};
    Arc arcs_[MaxAdjacency]{};
    int heads_[MaxVertices]{};
    int vertexCount_ = 0;
    int edgeCount_ = 0;
    int arcCount_ = 0;
    bool directed_ = false;
};

} // namespace vault
