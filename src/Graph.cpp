#include "vault/Graph.hpp"

#include <cstring>

namespace vault {

Graph::Graph(bool directed) noexcept : directed_(directed) {
    for (int& head : heads_) head = -1;
}

void Graph::clear(bool directed) noexcept {
    vertexCount_ = 0;
    edgeCount_ = 0;
    arcCount_ = 0;
    directed_ = directed;
    for (int& head : heads_) head = -1;
}

bool Graph::addVertex(const char* label, float x, float y) noexcept {
    if (vertexCount_ >= MaxVertices) return false;
    Vertex& v = vertices_[vertexCount_];
    v.id = vertexCount_;
    v.label[0] = '\0';
    if (label) {
        std::strncpy(v.label, label, sizeof(v.label) - 1);
        v.label[sizeof(v.label) - 1] = '\0';
    }
    v.x = x;
    v.y = y;
    ++vertexCount_;
    return true;
}

bool Graph::addEdge(int from, int to, int weight, int capacity, bool directed) noexcept {
    if (from < 0 || to < 0 || from >= vertexCount_ || to >= vertexCount_ || edgeCount_ >= MaxEdges) return false;
    const bool oneWay = directed || directed_;
    const int arcsNeeded = oneWay ? 1 : 2;
    if (arcCount_ + arcsNeeded > MaxAdjacency) return false;
    Edge& e = edges_[edgeCount_];
    e = {edgeCount_, from, to, weight, capacity, oneWay};
    arcs_[arcCount_] = {edgeCount_, to, heads_[from]};
    heads_[from] = arcCount_++;
    if (!oneWay) {
        arcs_[arcCount_] = {edgeCount_, from, heads_[to]};
        heads_[to] = arcCount_++;
    }
    ++edgeCount_;
    return true;
}

const Vertex* Graph::vertex(int id) const noexcept { return id >= 0 && id < vertexCount_ ? &vertices_[id] : nullptr; }
const Edge* Graph::edge(int id) const noexcept { return id >= 0 && id < edgeCount_ ? &edges_[id] : nullptr; }
int Graph::firstArc(int id) const noexcept { return id >= 0 && id < vertexCount_ ? heads_[id] : -1; }
const Arc* Graph::arc(int id) const noexcept { return id >= 0 && id < arcCount_ ? &arcs_[id] : nullptr; }

int Graph::outDegree(int id) const noexcept {
    if (id < 0 || id >= vertexCount_) return 0;
    int count = 0;
    for (int a = heads_[id]; a != -1; a = arcs_[a].next) ++count;
    return count;
}

int Graph::inDegree(int id) const noexcept {
    if (id < 0 || id >= vertexCount_) return 0;
    if (!directed_) return outDegree(id);
    int count = 0;
    for (int i = 0; i < edgeCount_; ++i) {
        if (edges_[i].to == id) ++count;
    }
    return count;
}

int Graph::degree(int id) const noexcept {
    if (id < 0 || id >= vertexCount_) return 0;
    int count = outDegree(id);
    if (directed_) {
        count += inDegree(id);
    }
    return count;
}

int Graph::edgeBetween(int from, int to) const noexcept {
    if (from < 0 || from >= vertexCount_ || to < 0 || to >= vertexCount_) return -1;
    for (int a = heads_[from]; a != -1; a = arcs_[a].next) {
        if (arcs_[a].to == to) return arcs_[a].edgeId;
    }
    return -1;
}

int Graph::undirectedEdgeBetween(int u, int v) const noexcept {
    int id = edgeBetween(u, v);
    if (id >= 0) return id;
    return edgeBetween(v, u);
}

bool Graph::hasEdge(int from, int to) const noexcept { return edgeBetween(from, to) >= 0; }

int Graph::edgeWeightBetween(int from, int to) const noexcept {
    const int id = edgeBetween(from, to);
    return id < 0 ? 0 : edges_[id].weight;
}

} // namespace vault
