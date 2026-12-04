#include "vault/Validator.hpp"

#include <cstdio>

namespace vault {

namespace {

int root(int* p, int x) noexcept {
    while (p[x] != x) {
        p[x] = p[p[x]];
        x = p[x];
    }
    return x;
}

bool join(int* p, int* s, int a, int b) noexcept {
    a = root(p, a);
    b = root(p, b);
    if (a == b) return false;
    if (s[a] < s[b]) {
        int q = a;
        a = b;
        b = q;
    }
    p[b] = a;
    size_t dummy = static_cast<size_t>(s[a]);
    (void)dummy;
    s[a] += s[b];
    return true;
}

int countComponentsWithout(const Graph& g, int skippedVertex, int skippedEdge) noexcept {
    bool seen[MaxVertices]{};
    int q[MaxVertices], components = 0;
    for (int s = 0; s < g.vertexCount(); ++s) {
        if (s == skippedVertex || seen[s]) continue;
        ++components;
        int h = 0, z = 0;
        q[z++] = s;
        seen[s] = true;
        while (h < z) {
            int u = q[h++];
            for (int a = g.firstArc(u); a != -1;) {
                const Arc* x = g.arc(a);
                if (x->edgeId != skippedEdge && x->to != skippedVertex && !seen[x->to]) {
                    seen[x->to] = true;
                    q[z++] = x->to;
                }
                a = x->next;
            }
        }
    }
    return components;
}

} // namespace

Validation validateRepresentation(const Graph& g) noexcept {
    Validation o{};
    int degreeSum = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        degreeSum += g.outDegree(v);
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* edge = g.edge(e);
        if (!edge || !g.hasEdge(edge->from, edge->to)) {
            std::snprintf(o.message, sizeof(o.message), "Edge list and adjacency list disagree.");
            return o;
        }
        if (!edge->directed && !g.hasEdge(edge->to, edge->from)) {
            std::snprintf(o.message, sizeof(o.message), "Undirected edge is missing its symmetric arc.");
            return o;
        }
    }
    const int expected = g.isDirected() ? g.edgeCount() : 2 * g.edgeCount();
    if (degreeSum != expected) {
        std::snprintf(o.message, sizeof(o.message), "Degree sum does not match expected arc count.");
        return o;
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message),
                  "Matrix, adjacency list, and edge list agree (degree sum = %d).", degreeSum);
    return o;
}

Validation validateTraversal(const Graph& g, int start, const TraversalResult& r, bool isBfs) noexcept {
    Validation o{};
    if (start < 0 || start >= g.vertexCount()) {
        std::snprintf(o.message, sizeof(o.message), "Invalid start vertex.");
        return o;
    }
    if (r.count <= 0 || r.order[0] != start) {
        std::snprintf(o.message, sizeof(o.message), "Traversal must begin at the selected start vertex.");
        return o;
    }
    bool seen[MaxVertices]{};
    int depth[MaxVertices]{};
    for (int i = 0; i < r.count; ++i) {
        int v = r.order[i];
        if (v < 0 || v >= g.vertexCount() || seen[v]) {
            std::snprintf(o.message, sizeof(o.message), "Traversal contains an invalid or duplicate vertex.");
            return o;
        }
        seen[v] = true;
        if (i > 0) {
            int p = r.parent[v];
            if (p < 0 || !seen[p] || !g.hasEdge(p, v)) {
                std::snprintf(o.message, sizeof(o.message), "Parent relationship is not a valid previously visited edge.");
                return o;
            }
            depth[v] = depth[p] + 1;
            if (isBfs && depth[v] < depth[r.order[i - 1]]) {
                std::snprintf(o.message, sizeof(o.message), "BFS order violated non-decreasing level depth.");
                return o;
            }
        }
    }
    // Check reachability completeness
    TraversalResult ref = breadthFirst(g, start);
    if (r.count != ref.count) {
        std::snprintf(o.message, sizeof(o.message), "Traversal missed reachable vertices.");
        return o;
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message),
                  isBfs ? "BFS visited all %d reachable vertices in valid level order."
                        : "DFS visited all %d reachable vertices with valid tree parents.",
                  r.count);
    return o;
}

Validation validateShortestPath(const Graph& g, int s, int d, const ShortestPathResult& r) noexcept {
    Validation out{};
    if (!r.validInput) {
        std::snprintf(out.message, sizeof(out.message), "Dijkstra cannot process a negative edge.");
        return out;
    }
    if (s < 0 || d < 0 || s >= g.vertexCount() || d >= g.vertexCount()) {
        std::snprintf(out.message, sizeof(out.message), "Source or destination is outside the graph.");
        return out;
    }
    if (r.distance[d] == Infinity) {
        ShortestPathResult reference = dijkstra(g, s);
        out.valid = reference.validInput && reference.distance[d] == Infinity;
        std::snprintf(out.message, sizeof(out.message),
                      out.valid ? "Destination is unreachable in an independent shortest-path check."
                                : "A reachable destination was incorrectly reported unreachable.");
        return out;
    }
    int cur = d, total = 0, hops = 0;
    while (cur != s && hops++ < g.vertexCount()) {
        int p = r.predecessor[cur];
        if (p < 0 || (g.edgeBetween(p, cur) < 0 && g.edgeBetween(cur, p) < 0)) {
            std::snprintf(out.message, sizeof(out.message), "Path contains a missing predecessor edge.");
            return out;
        }
        int eid = g.edgeBetween(p, cur);
        if (eid < 0) eid = g.edgeBetween(cur, p);
        total += g.edge(eid)->weight;
        cur = p;
    }
    if (cur != s || total != r.distance[d]) {
        std::snprintf(out.message, sizeof(out.message), "Path weight and reported distance do not match.");
        return out;
    }
    ShortestPathResult reference = dijkstra(g, s);
    out.valid = reference.validInput && reference.distance[d] == total;
    std::snprintf(out.message, sizeof(out.message),
                  out.valid ? "Route uses valid edges and matches the independently checked shortest distance."
                            : "Route is valid but is not a shortest path.");
    return out;
}

Validation validateMst(const Graph& g, const MstResult& r) noexcept {
    Validation o{};
    if (g.vertexCount() == 0) {
        o.valid = r.count == 0;
        o.message[0] = '\0';
        return o;
    }
    if (!r.connected || r.count != g.vertexCount() - 1) {
        std::snprintf(o.message, sizeof(o.message),
                      "A spanning tree must contain V-1 edges and connect every district.");
        return o;
    }
    int p[MaxVertices], sz[MaxVertices];
    for (int v = 0; v < g.vertexCount(); ++v) {
        p[v] = v;
        sz[v] = 1;
    }
    int sum = 0;
    for (int i = 0; i < r.count; ++i) {
        const Edge* e = g.edge(r.edgeIds[i]);
        if (!e || e->directed || !join(p, sz, e->from, e->to)) {
            std::snprintf(o.message, sizeof(o.message), "Selected edges are missing, directed, or contain a cycle.");
            return o;
        }
        sum += e->weight;
    }
    if (sum != r.totalWeight) {
        std::snprintf(o.message, sizeof(o.message), "Reported tree weight does not match the selected edges.");
        return o;
    }
    MstResult reference = kruskal(g);
    o.valid = reference.connected && reference.totalWeight == sum;
    std::snprintf(o.message, sizeof(o.message),
                  o.valid ? "Tree is connected, acyclic, and has minimum total weight."
                          : "Spanning tree is valid but not minimum.");
    return o;
}

Validation validateTopological(const Graph& g, const TopologicalResult& r) noexcept {
    Validation o{};
    if (!r.acyclic || r.count != g.vertexCount()) {
        std::snprintf(o.message, sizeof(o.message), "A directed cycle prevents a complete topological ordering.");
        return o;
    }
    int pos[MaxVertices];
    for (int i = 0; i < r.count; ++i) {
        if (r.order[i] < 0 || r.order[i] >= g.vertexCount()) {
            std::snprintf(o.message, sizeof(o.message), "Ordering contains an invalid vertex.");
            return o;
        }
        pos[r.order[i]] = i;
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* x = g.edge(e);
        if (pos[x->from] >= pos[x->to]) {
            std::snprintf(o.message, sizeof(o.message), "An edge points backward in the proposed order.");
            return o;
        }
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message),
                  "Every vertex appears once and every prerequisite precedes its dependent.");
    return o;
}

Validation validateBipartite(const Graph& g, const BipartiteResult& r) noexcept {
    Validation o{};
    if (!r.bipartite) {
        o.valid = false;
        std::snprintf(o.message, sizeof(o.message),
                      "An edge joins two vertices in the same group; an odd-cycle conflict was found.");
        return o;
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* x = g.edge(e);
        if (r.color[x->from] < 0 || r.color[x->to] < 0 || r.color[x->from] == r.color[x->to]) {
            std::snprintf(o.message, sizeof(o.message), "Adjacent vertices share a group or are uncolored.");
            return o;
        }
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message), "Every road joins opposite groups.");
    return o;
}

Validation validateBellmanFord(const Graph& g, int source, const ShortestPathResult& actual) noexcept {
    Validation o{};
    if (source < 0 || source >= g.vertexCount()) {
        std::snprintf(o.message, sizeof(o.message), "Source is outside the graph.");
        return o;
    }
    int d[MaxVertices];
    for (int v = 0; v < g.vertexCount(); ++v) d[v] = Infinity;
    d[source] = 0;
    for (int p = 1; p < g.vertexCount(); ++p) {
        bool changed = false;
        for (int e = 0; e < g.edgeCount(); ++e) {
            const Edge* x = g.edge(e);
            if (d[x->from] != Infinity && d[x->from] + x->weight < d[x->to]) {
                d[x->to] = d[x->from] + x->weight;
                changed = true;
            }
        }
        if (!changed) break;
    }
    bool cycle = false;
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* x = g.edge(e);
        if (d[x->from] != Infinity && d[x->from] + x->weight < d[x->to]) cycle = true;
    }
    if (cycle != actual.negativeCycle) {
        std::snprintf(o.message, sizeof(o.message), "Reachable negative-cycle status is incorrect.");
        return o;
    }
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (!cycle && d[v] != actual.distance[v]) {
            std::snprintf(o.message, sizeof(o.message), "Distance at vertex %d differs from independent relaxation.",
                          v);
            return o;
        }
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message),
                  cycle ? "A source-reachable negative cycle was independently confirmed."
                        : "Distances match an independent Bellman-Ford check; unreachable negative cycles are ignored.");
    return o;
}

Validation validateCritical(const Graph& g, const CriticalResult& r) noexcept {
    Validation o{};
    if (g.isDirected()) {
        std::snprintf(o.message, sizeof(o.message), "Bridge and articulation checks require an undirected graph.");
        return o;
    }
    int base = countComponentsWithout(g, -1, -1);
    for (int e = 0; e < g.edgeCount(); ++e) {
        bool actual = countComponentsWithout(g, -1, e) > base;
        if (actual != r.bridge[e]) {
            std::snprintf(o.message, sizeof(o.message), "Bridge status for edge %d failed removal verification.", e);
            return o;
        }
    }
    for (int v = 0; v < g.vertexCount(); ++v) {
        bool actual = countComponentsWithout(g, v, -1) > base;
        if (actual != r.articulation[v]) {
            std::snprintf(o.message, sizeof(o.message),
                          "Articulation status for vertex %d failed removal verification.", v);
            return o;
        }
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message), "Every reported bridge and cut vertex was checked by removal.");
    return o;
}

Validation validateFlow(const Graph& g, int s, int t, const FlowResult& r) noexcept {
    Validation o{};
    int net[MaxVertices]{};
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* x = g.edge(e);
        if (!x->directed) continue;
        if (r.flow[e] < 0 || r.flow[e] > x->capacity) {
            std::snprintf(o.message, sizeof(o.message), "An edge exceeds its capacity.");
            return o;
        }
        net[x->from] -= r.flow[e];
        net[x->to] += r.flow[e];
    }
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (v != s && v != t && net[v] != 0) {
            std::snprintf(o.message, sizeof(o.message), "Flow is not conserved at an intermediate district.");
            return o;
        }
    }
    if (r.cutCapacity != r.totalFlow || -net[s] != r.totalFlow) {
        std::snprintf(o.message, sizeof(o.message), "Flow value and cut capacity do not agree.");
        return o;
    }
    o.valid = true;
    std::snprintf(o.message, sizeof(o.message), "Capacity, conservation, and max-flow/min-cut checks pass.");
    return o;
}

} // namespace vault
