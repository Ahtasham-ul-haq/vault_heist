#include "vault/GraphAlgorithms.hpp"

#include <cstdio>
#include <cstring>
#include <new>

namespace vault {

Trace::~Trace() noexcept {
    delete[] steps;
    steps = nullptr;
    count = 0;
    capacity_ = 0;
}

Trace::Trace(const Trace& other) : count(other.count), truncated(other.truncated), capacity_(other.count) {
    if (capacity_ > 0 && other.steps) {
        steps = new (std::nothrow) AlgorithmStep[capacity_];
        if (steps) {
            for (int i = 0; i < count; ++i) steps[i] = other.steps[i];
        } else {
            count = 0;
            capacity_ = 0;
        }
    }
}

Trace& Trace::operator=(const Trace& other) {
    if (this == &other) return *this;
    delete[] steps;
    steps = nullptr;
    count = 0;
    capacity_ = 0;
    truncated = other.truncated;
    if (other.count > 0 && other.steps) {
        steps = new (std::nothrow) AlgorithmStep[other.count];
        if (steps) {
            capacity_ = other.count;
            count = other.count;
            for (int i = 0; i < count; ++i) steps[i] = other.steps[i];
        }
    }
    return *this;
}

Trace::Trace(Trace&& other) noexcept
    : count(other.count), truncated(other.truncated), steps(other.steps), capacity_(other.capacity_) {
    other.steps = nullptr;
    other.count = 0;
    other.capacity_ = 0;
    other.truncated = false;
}

Trace& Trace::operator=(Trace&& other) noexcept {
    if (this == &other) return *this;
    delete[] steps;
    steps = other.steps;
    count = other.count;
    capacity_ = other.capacity_;
    truncated = other.truncated;
    other.steps = nullptr;
    other.count = 0;
    other.capacity_ = 0;
    other.truncated = false;
    return *this;
}

void Trace::clear() noexcept {
    count = 0;
    truncated = false;
}

bool Trace::ensureCapacity(int minCap) noexcept {
    if (capacity_ >= minCap) return true;
    int newCap = capacity_ == 0 ? 64 : capacity_ * 2;
    while (newCap < minCap) newCap *= 2;
    if (newCap > 4096) newCap = 4096;
    if (minCap > 4096) return false;
    AlgorithmStep* next = new (std::nothrow) AlgorithmStep[newCap];
    if (!next) return false;
    for (int i = 0; i < count; ++i) next[i] = steps[i];
    delete[] steps;
    steps = next;
    capacity_ = newCap;
    return true;
}

bool Trace::push(const AlgorithmStep& step) noexcept {
    if (count >= 4096 || !ensureCapacity(count + 1)) {
        truncated = true;
        return false;
    }
    steps[count++] = step;
    return true;
}

namespace {

struct HeapItem {
    int key;
    int vertex;
};

class MinHeap {
    HeapItem items_[MaxAdjacency * 2]{};
    int count_ = 0;

public:
    bool empty() const noexcept { return count_ == 0; }
    int size() const noexcept { return count_; }
    const HeapItem* data() const noexcept { return items_; }

    bool push(HeapItem x) noexcept {
        if (count_ >= MaxAdjacency * 2) return false;
        int i = count_++;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (items_[p].key < x.key || (items_[p].key == x.key && items_[p].vertex <= x.vertex)) break;
            items_[i] = items_[p];
            i = p;
        }
        items_[i] = x;
        return true;
    }

    HeapItem pop() noexcept {
        HeapItem out = items_[0];
        HeapItem last = items_[--count_];
        if (count_ > 0) {
            int i = 0;
            while (true) {
                int l = i * 2 + 1;
                int r = l + 1;
                if (l >= count_) break;
                int c = (r < count_ && (items_[r].key < items_[l].key ||
                                        (items_[r].key == items_[l].key && items_[r].vertex < items_[l].vertex)))
                            ? r
                            : l;
                if (items_[c].key > last.key || (items_[c].key == last.key && items_[c].vertex >= last.vertex)) break;
                items_[i] = items_[c];
                i = c;
            }
            items_[i] = last;
        }
        return out;
    }
};

void setNote(AlgorithmStep& s, const char* msg) noexcept {
    if (!msg) {
        s.note[0] = '\0';
        return;
    }
    std::strncpy(s.note, msg, sizeof(s.note) - 1);
    s.note[sizeof(s.note) - 1] = '\0';
}

void emitSnap(Trace* t, StepKind k, int u, int v, int e, int val, const char* msg, const StepSnapshot& snap) noexcept {
    if (!t) return;
    AlgorithmStep s{};
    s.kind = k;
    s.from = u;
    s.to = v;
    s.edgeId = e;
    s.value = val;
    setNote(s, msg);
    s.snapshot = snap;
    t->push(s);
}

int findRoot(int* parent, int x) noexcept {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

bool unite(int* parent, int* size, int a, int b) noexcept {
    a = findRoot(parent, a);
    b = findRoot(parent, b);
    if (a == b) return false;
    if (size[a] < size[b]) {
        int q = a;
        a = b;
        b = q;
    }
    parent[b] = a;
    size[a] += size[b];
    return true;
}

void mergeSortEdges(const Graph& g, int* ids, int* scratch, int left, int right) noexcept {
    if (right - left < 2) return;
    int middle = left + (right - left) / 2;
    mergeSortEdges(g, ids, scratch, left, middle);
    mergeSortEdges(g, ids, scratch, middle, right);
    int i = left, j = middle, k = left;
    while (i < middle && j < right) {
        if (g.edge(ids[i])->weight <= g.edge(ids[j])->weight)
            scratch[k++] = ids[i++];
        else
            scratch[k++] = ids[j++];
    }
    while (i < middle) scratch[k++] = ids[i++];
    while (j < right) scratch[k++] = ids[j++];
    for (int n = left; n < right; ++n) ids[n] = scratch[n];
}

void dfsWalk(const Graph& g, int u, int parent, bool* seen, TraversalResult& r, Trace* t, bool cycleCheck,
             StepSnapshot& snap, int* stack, int& stackTop) noexcept {
    seen[u] = true;
    r.order[r.count++] = u;
    r.parent[u] = parent;
    stack[stackTop++] = u;

    snap.vertexState[u] = VisState::Current;
    snap.secondary[u] = parent;
    snap.primary[u] = r.count;
    snap.containerCount = stackTop;
    for (int i = 0; i < stackTop; ++i) snap.container[i] = stack[i];
    snap.metricA = r.components;
    snap.metricB = r.hasCycle ? 1 : 0;

    char msg[96];
    std::snprintf(msg, sizeof(msg), "DFS visit %s (order #%d)", g.vertex(u)->label, r.count);
    emitSnap(t, StepKind::VisitVertex, u, parent, -1, r.count, msg, snap);

    for (int a = g.firstArc(u); a != -1;) {
        const Arc* arc = g.arc(a);
        const int v = arc->to;
        if (!seen[v]) {
            snap.edgeState[arc->edgeId] = VisState::Accepted;
            snap.vertexState[u] = VisState::Visited;
            dfsWalk(g, v, u, seen, r, t, cycleCheck, snap, stack, stackTop);
            snap.vertexState[u] = VisState::Current;
            snap.containerCount = stackTop;
            for (int i = 0; i < stackTop; ++i) snap.container[i] = stack[i];
            std::snprintf(msg, sizeof(msg), "DFS backtrack to %s", g.vertex(u)->label);
            emitSnap(t, StepKind::VisitVertex, u, v, arc->edgeId, r.count, msg, snap);
        } else if (cycleCheck && v != parent) {
            r.hasCycle = true;
            snap.metricB = 1;
            snap.edgeState[arc->edgeId] = VisState::Rejected;
            std::snprintf(msg, sizeof(msg), "Back-edge %s-%s detects cycle!", g.vertex(u)->label, g.vertex(v)->label);
            emitSnap(t, StepKind::ExamineEdge, u, v, arc->edgeId, 1, msg, snap);
        }
        a = arc->next;
    }
    --stackTop;
    snap.vertexState[u] = VisState::Visited;
    snap.containerCount = stackTop;
    for (int i = 0; i < stackTop; ++i) snap.container[i] = stack[i];
}

void criticalDfs(const Graph& g, int u, int parentEdge, int& timer, CriticalResult& r, int* childCount, Trace* t,
                 StepSnapshot& snap) noexcept {
    r.discovery[u] = r.low[u] = ++timer;
    snap.vertexState[u] = VisState::Current;
    snap.primary[u] = r.discovery[u];
    snap.secondary[u] = r.low[u];
    char msg[96];
    std::snprintf(msg, sizeof(msg), "Discover %s: disc=%d, low=%d", g.vertex(u)->label, r.discovery[u], r.low[u]);
    emitSnap(t, StepKind::VisitVertex, u, -1, parentEdge, r.discovery[u], msg, snap);

    for (int a = g.firstArc(u); a != -1;) {
        const Arc* arc = g.arc(a);
        const int v = arc->to;
        if (arc->edgeId == parentEdge) {
            a = arc->next;
            continue;
        }
        if (!r.discovery[v]) {
            ++childCount[u];
            snap.edgeState[arc->edgeId] = VisState::Accepted;
            snap.vertexState[u] = VisState::Visited;
            criticalDfs(g, v, arc->edgeId, timer, r, childCount, t, snap);
            snap.vertexState[u] = VisState::Current;
            if (r.low[v] < r.low[u]) r.low[u] = r.low[v];
            snap.secondary[u] = r.low[u];
            if (r.low[v] > r.discovery[u]) {
                r.bridge[arc->edgeId] = true;
                snap.edgeState[arc->edgeId] = VisState::Rejected; // highlighted as critical bridge
                std::snprintf(msg, sizeof(msg), "BRIDGE: %s-%s (low[%s]=%d > disc[%s]=%d)",
                              g.vertex(u)->label, g.vertex(v)->label, g.vertex(v)->label, r.low[v],
                              g.vertex(u)->label, r.discovery[u]);
                emitSnap(t, StepKind::RelaxEdge, u, v, arc->edgeId, r.low[v], msg, snap);
            }
            if (parentEdge != -1 && r.low[v] >= r.discovery[u]) {
                r.articulation[u] = true;
                snap.vertexState[u] = VisState::Rejected;
                std::snprintf(msg, sizeof(msg), "ARTICULATION: %s (low[%s]=%d >= disc=%d)",
                              g.vertex(u)->label, g.vertex(v)->label, r.low[v], r.discovery[u]);
                emitSnap(t, StepKind::RelaxEdge, u, v, arc->edgeId, r.low[u], msg, snap);
            }
        } else if (r.discovery[v] < r.low[u]) {
            r.low[u] = r.discovery[v];
            snap.secondary[u] = r.low[u];
            std::snprintf(msg, sizeof(msg), "Back-edge %s-%s updates low[%s]=%d",
                          g.vertex(u)->label, g.vertex(v)->label, g.vertex(u)->label, r.low[u]);
            emitSnap(t, StepKind::ExamineEdge, u, v, arc->edgeId, r.low[u], msg, snap);
        }
        a = arc->next;
    }
    if (!r.articulation[u]) snap.vertexState[u] = VisState::Visited;
}

} // namespace

TraversalResult breadthFirst(const Graph& g, int start, Trace* t) noexcept {
    TraversalResult r{};
    bool seen[MaxVertices]{};
    for (int i = 0; i < MaxVertices; ++i) r.parent[i] = -1;
    if (start < 0 || start >= g.vertexCount()) return r;

    StepSnapshot snap{};
    for (int i = 0; i < g.vertexCount(); ++i) snap.secondary[i] = -1;

    int q[MaxVertices], head = 0, tail = 0;
    q[tail++] = start;
    seen[start] = true;
    r.parent[start] = -1;
    r.components = 1;

    snap.vertexState[start] = VisState::Frontier;
    snap.containerCount = tail - head;
    for (int i = head; i < tail; ++i) snap.container[i - head] = q[i];

    char msg[96];
    std::snprintf(msg, sizeof(msg), "BFS start at %s", g.vertex(start)->label);
    emitSnap(t, StepKind::Started, start, -1, -1, 0, msg, snap);

    while (head < tail) {
        int u = q[head++];
        r.order[r.count++] = u;
        snap.vertexState[u] = VisState::Current;
        snap.primary[u] = r.count;
        snap.containerCount = tail - head;
        for (int i = head; i < tail; ++i) snap.container[i - head] = q[i];

        std::snprintf(msg, sizeof(msg), "Dequeue & visit %s (order #%d)", g.vertex(u)->label, r.count);
        emitSnap(t, StepKind::VisitVertex, u, r.parent[u], -1, r.count, msg, snap);

        for (int a = g.firstArc(u); a != -1;) {
            const Arc* x = g.arc(a);
            if (!seen[x->to]) {
                seen[x->to] = true;
                r.parent[x->to] = u;
                q[tail++] = x->to;
                snap.vertexState[x->to] = VisState::Frontier;
                snap.edgeState[x->edgeId] = VisState::Accepted;
                snap.secondary[x->to] = u;
                snap.containerCount = tail - head;
                for (int i = head; i < tail; ++i) snap.container[i - head] = q[i];
                std::snprintf(msg, sizeof(msg), "Enqueue %s (parent: %s)", g.vertex(x->to)->label, g.vertex(u)->label);
                emitSnap(t, StepKind::ExamineEdge, u, x->to, x->edgeId, 0, msg, snap);
            }
            a = x->next;
        }
        snap.vertexState[u] = VisState::Visited;
    }

    std::snprintf(msg, sizeof(msg), "BFS complete: visited %d vertices", r.count);
    emitSnap(t, StepKind::Finish, start, -1, -1, r.count, msg, snap);
    return r;
}

TraversalResult depthFirst(const Graph& g, int start, Trace* t) noexcept {
    TraversalResult r{};
    bool seen[MaxVertices]{};
    for (int i = 0; i < MaxVertices; ++i) r.parent[i] = -1;
    if (start < 0 || start >= g.vertexCount()) return r;

    StepSnapshot snap{};
    for (int i = 0; i < g.vertexCount(); ++i) snap.secondary[i] = -1;
    int stack[MaxVertices], stackTop = 0;
    r.components = 1;
    dfsWalk(g, start, -1, seen, r, t, false, snap, stack, stackTop);
    char msg[96];
    std::snprintf(msg, sizeof(msg), "DFS complete: visited %d vertices", r.count);
    emitSnap(t, StepKind::Finish, start, -1, -1, r.count, msg, snap);
    return r;
}

TraversalResult componentsAndCycles(const Graph& g, Trace* t) noexcept {
    TraversalResult r{};
    bool seen[MaxVertices]{};
    for (int i = 0; i < MaxVertices; ++i) r.parent[i] = -1;
    StepSnapshot snap{};
    for (int i = 0; i < g.vertexCount(); ++i) snap.secondary[i] = -1;
    int stack[MaxVertices], stackTop = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (!seen[v]) {
            ++r.components;
            int before = r.count;
            dfsWalk(g, v, -1, seen, r, t, true, snap, stack, stackTop);
            if (r.count == before) break;
        }
    }
    return r;
}

ShortestPathResult dijkstra(const Graph& g, int start, Trace* t) noexcept {
    ShortestPathResult r{};
    bool done[MaxVertices]{};
    for (int i = 0; i < MaxVertices; ++i) {
        r.distance[i] = Infinity;
        r.predecessor[i] = -1;
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        if (g.edge(e)->weight < 0) r.validInput = false;
    }
    if (!r.validInput || start < 0 || start >= g.vertexCount()) return r;

    StepSnapshot snap{};
    for (int i = 0; i < g.vertexCount(); ++i) {
        snap.primary[i] = Infinity;
        snap.secondary[i] = -1;
    }

    r.distance[start] = 0;
    snap.primary[start] = 0;
    snap.vertexState[start] = VisState::Frontier;

    char msg[96];
    std::snprintf(msg, sizeof(msg), "Initialize %s dist=0, others=INF", g.vertex(start)->label);
    emitSnap(t, StepKind::Started, start, -1, -1, 0, msg, snap);

    MinHeap heap;
    heap.push({0, start});
    while (!heap.empty()) {
        HeapItem item = heap.pop();
        int u = item.vertex;
        if (done[u] || item.key != r.distance[u]) continue;
        done[u] = true;
        r.settledOrder[r.settledCount++] = u;

        snap.vertexState[u] = VisState::Current;
        snap.containerCount = r.settledCount;
        for (int i = 0; i < r.settledCount; ++i) snap.container[i] = r.settledOrder[i];
        std::snprintf(msg, sizeof(msg), "Settle min vertex %s (d=%d)", g.vertex(u)->label, r.distance[u]);
        emitSnap(t, StepKind::VisitVertex, u, -1, -1, r.distance[u], msg, snap);

        for (int a = g.firstArc(u); a != -1;) {
            const Arc* x = g.arc(a);
            const Edge* e = g.edge(x->edgeId);
            if (r.distance[u] <= Infinity - e->weight && r.distance[u] + e->weight < r.distance[x->to]) {
                r.distance[x->to] = r.distance[u] + e->weight;
                r.predecessor[x->to] = u;
                heap.push({r.distance[x->to], x->to});
                snap.primary[x->to] = r.distance[x->to];
                snap.secondary[x->to] = u;
                snap.vertexState[x->to] = VisState::Frontier;
                snap.edgeState[x->edgeId] = VisState::Accepted;
                std::snprintf(msg, sizeof(msg), "Relax %s->%s: new d=%d", g.vertex(u)->label, g.vertex(x->to)->label,
                              r.distance[x->to]);
                emitSnap(t, StepKind::RelaxEdge, u, x->to, x->edgeId, r.distance[x->to], msg, snap);
            } else {
                std::snprintf(msg, sizeof(msg), "Check %s->%s: no improvement", g.vertex(u)->label,
                              g.vertex(x->to)->label);
                emitSnap(t, StepKind::ExamineEdge, u, x->to, x->edgeId, r.distance[x->to], msg, snap);
            }
            a = x->next;
        }
        snap.vertexState[u] = VisState::Visited;
    }

    // Highlight shortest path tree / path to last vertex
    int dest = g.vertexCount() - 1;
    if (r.distance[dest] < Infinity) {
        int cur = dest;
        while (cur != start && cur >= 0) {
            int p = r.predecessor[cur];
            int eid = g.undirectedEdgeBetween(p, cur);
            if (eid >= 0) snap.edgeState[eid] = VisState::Accepted;
            snap.vertexState[cur] = VisState::Accepted;
            cur = p;
        }
        snap.vertexState[start] = VisState::Accepted;
        snap.metricA = r.distance[dest];
    }
    std::snprintf(msg, sizeof(msg), "Dijkstra complete (Airfield cost=%d)", r.distance[dest]);
    emitSnap(t, StepKind::Finish, start, dest, -1, r.distance[dest], msg, snap);
    return r;
}

ShortestPathResult bellmanFord(const Graph& g, int start, Trace* t) noexcept {
    ShortestPathResult r{};
    for (int i = 0; i < MaxVertices; ++i) {
        r.distance[i] = Infinity;
        r.predecessor[i] = -1;
    }
    if (start < 0 || start >= g.vertexCount()) return r;

    StepSnapshot snap{};
    for (int i = 0; i < g.vertexCount(); ++i) {
        snap.primary[i] = Infinity;
        snap.secondary[i] = -1;
    }

    r.distance[start] = 0;
    snap.primary[start] = 0;
    snap.vertexState[start] = VisState::Current;
    char msg[96];
    std::snprintf(msg, sizeof(msg), "Bellman-Ford start at %s (d=0)", g.vertex(start)->label);
    emitSnap(t, StepKind::Started, start, -1, -1, 0, msg, snap);

    for (int pass = 1; pass < g.vertexCount(); ++pass) {
        bool changed = false;
        snap.metricA = pass;
        for (int i = 0; i < g.edgeCount(); ++i) {
            const Edge* e = g.edge(i);
            if (r.distance[e->from] != Infinity && r.distance[e->from] + e->weight < r.distance[e->to]) {
                r.distance[e->to] = r.distance[e->from] + e->weight;
                r.predecessor[e->to] = e->from;
                changed = true;
                snap.primary[e->to] = r.distance[e->to];
                snap.secondary[e->to] = e->from;
                snap.vertexState[e->to] = VisState::Frontier;
                snap.edgeState[i] = VisState::Accepted;
                std::snprintf(msg, sizeof(msg), "Pass %d: relax %s->%s (d=%d)", pass, g.vertex(e->from)->label,
                              g.vertex(e->to)->label, r.distance[e->to]);
                emitSnap(t, StepKind::RelaxEdge, e->from, e->to, i, r.distance[e->to], msg, snap);
            }
        }
        if (!changed) break;
    }

    for (int i = 0; i < g.edgeCount(); ++i) {
        const Edge* e = g.edge(i);
        if (r.distance[e->from] != Infinity && r.distance[e->from] + e->weight < r.distance[e->to]) {
            r.negativeCycle = true;
            snap.metricB = 1;
            snap.edgeState[i] = VisState::Rejected;
            snap.vertexState[e->to] = VisState::Rejected;
            std::snprintf(msg, sizeof(msg), "Negative cycle reachable via %s->%s!", g.vertex(e->from)->label,
                          g.vertex(e->to)->label);
            emitSnap(t, StepKind::NegativeCycle, e->from, e->to, i, 0, msg, snap);
            break;
        }
    }

    if (!r.negativeCycle) {
        std::snprintf(msg, sizeof(msg), "No reachable negative cycle found.");
        emitSnap(t, StepKind::Finish, start, g.vertexCount() - 1, -1, r.distance[g.vertexCount() - 1], msg, snap);
    }
    return r;
}

MstResult kruskal(const Graph& g, Trace* t) noexcept {
    MstResult r{};
    int order[MaxEdges], scratch[MaxEdges], parent[MaxVertices], size[MaxVertices];
    for (int i = 0; i < g.edgeCount(); ++i) order[i] = i;
    for (int v = 0; v < g.vertexCount(); ++v) {
        parent[v] = v;
        size[v] = 1;
    }
    mergeSortEdges(g, order, scratch, 0, g.edgeCount());

    StepSnapshot snap{};
    for (int v = 0; v < g.vertexCount(); ++v) snap.primary[v] = v;
    char msg[96];
    std::snprintf(msg, sizeof(msg), "Sorted %d edges by weight", g.edgeCount());
    emitSnap(t, StepKind::Started, -1, -1, -1, g.edgeCount(), msg, snap);

    for (int i = 0; i < g.edgeCount() && r.count < g.vertexCount() - 1; ++i) {
        const Edge* e = g.edge(order[i]);
        if (unite(parent, size, e->from, e->to)) {
            r.edgeIds[r.count++] = e->id;
            r.totalWeight += e->weight;
            snap.edgeState[e->id] = VisState::Accepted;
            snap.vertexState[e->from] = VisState::Accepted;
            snap.vertexState[e->to] = VisState::Accepted;
            snap.metricA = r.totalWeight;
            snap.metricB = r.count;
            for (int v = 0; v < g.vertexCount(); ++v) snap.primary[v] = findRoot(parent, v);
            std::snprintf(msg, sizeof(msg), "Accept %s-%s (w=%d), MST=%d", g.vertex(e->from)->label,
                          g.vertex(e->to)->label, e->weight, r.totalWeight);
            emitSnap(t, StepKind::RelaxEdge, e->from, e->to, e->id, e->weight, msg, snap);
        } else {
            snap.edgeState[e->id] = VisState::Rejected;
            std::snprintf(msg, sizeof(msg), "Reject %s-%s (w=%d): forms cycle", g.vertex(e->from)->label,
                          g.vertex(e->to)->label, e->weight);
            emitSnap(t, StepKind::RejectEdge, e->from, e->to, e->id, e->weight, msg, snap);
        }
    }
    r.connected = g.vertexCount() == 0 || r.count == g.vertexCount() - 1;
    std::snprintf(msg, sizeof(msg), "Kruskal complete: %d edges, weight=%d", r.count, r.totalWeight);
    emitSnap(t, StepKind::Finish, -1, -1, -1, r.totalWeight, msg, snap);
    return r;
}

MstResult prim(const Graph& g, int start, Trace* t) noexcept {
    MstResult r{};
    bool in[MaxVertices]{};
    int key[MaxVertices], parentEdge[MaxVertices];
    for (int v = 0; v < g.vertexCount(); ++v) {
        key[v] = Infinity;
        parentEdge[v] = -1;
    }
    if (start < 0 || start >= g.vertexCount()) return r;

    StepSnapshot snap{};
    for (int v = 0; v < g.vertexCount(); ++v) {
        snap.primary[v] = Infinity;
        snap.secondary[v] = -1;
    }
    key[start] = 0;
    snap.primary[start] = 0;
    snap.vertexState[start] = VisState::Frontier;

    char msg[96];
    std::snprintf(msg, sizeof(msg), "Prim start at %s", g.vertex(start)->label);
    emitSnap(t, StepKind::Started, start, -1, -1, 0, msg, snap);

    MinHeap heap;
    heap.push({0, start});
    while (!heap.empty()) {
        HeapItem item = heap.pop();
        int u = item.vertex;
        if (in[u] || item.key != key[u]) continue;
        in[u] = true;
        snap.vertexState[u] = VisState::Accepted;
        if (parentEdge[u] >= 0) {
            r.edgeIds[r.count++] = parentEdge[u];
            r.totalWeight += g.edge(parentEdge[u])->weight;
            snap.edgeState[parentEdge[u]] = VisState::Accepted;
            snap.metricA = r.totalWeight;
            snap.metricB = r.count;
            std::snprintf(msg, sizeof(msg), "Add %s via min edge (w=%d), MST=%d", g.vertex(u)->label, key[u],
                          r.totalWeight);
        } else {
            std::snprintf(msg, sizeof(msg), "Select root %s", g.vertex(u)->label);
        }
        emitSnap(t, StepKind::VisitVertex, u, -1, parentEdge[u], key[u], msg, snap);

        for (int a = g.firstArc(u); a != -1;) {
            const Arc* x = g.arc(a);
            int w = g.edge(x->edgeId)->weight;
            if (!in[x->to] && w < key[x->to]) {
                key[x->to] = w;
                parentEdge[x->to] = x->edgeId;
                heap.push({w, x->to});
                snap.primary[x->to] = w;
                snap.secondary[x->to] = u;
                snap.vertexState[x->to] = VisState::Frontier;
                std::snprintf(msg, sizeof(msg), "Candidate %s-%s (w=%d)", g.vertex(u)->label, g.vertex(x->to)->label,
                              w);
                emitSnap(t, StepKind::ExamineEdge, u, x->to, x->edgeId, w, msg, snap);
            }
            a = x->next;
        }
    }
    r.connected = r.count == g.vertexCount() - 1;
    std::snprintf(msg, sizeof(msg), "Prim complete: %d edges, weight=%d", r.count, r.totalWeight);
    emitSnap(t, StepKind::Finish, start, -1, -1, r.totalWeight, msg, snap);
    return r;
}

TopologicalResult topologicalSort(const Graph& g, Trace* t) noexcept {
    TopologicalResult r{};
    int indegree[MaxVertices]{}, q[MaxVertices], h = 0, z = 0;
    for (int e = 0; e < g.edgeCount(); ++e) ++indegree[g.edge(e)->to];

    StepSnapshot snap{};
    for (int v = 0; v < g.vertexCount(); ++v) {
        snap.primary[v] = indegree[v];
        if (indegree[v] == 0) {
            q[z++] = v;
            snap.vertexState[v] = VisState::Frontier;
        }
    }
    snap.containerCount = z - h;
    for (int i = h; i < z; ++i) snap.container[i - h] = q[i];

    char msg[96];
    std::snprintf(msg, sizeof(msg), "Kahn init: %d vertices with indegree 0", z);
    emitSnap(t, StepKind::Started, -1, -1, -1, z, msg, snap);

    while (h < z) {
        int u = q[h++];
        r.order[r.count++] = u;
        snap.vertexState[u] = VisState::Accepted;
        snap.containerCount = z - h;
        for (int i = h; i < z; ++i) snap.container[i - h] = q[i];
        snap.metricA = r.count;

        std::snprintf(msg, sizeof(msg), "Schedule %s (#%d)", g.vertex(u)->label, r.count);
        emitSnap(t, StepKind::VisitVertex, u, -1, -1, r.count, msg, snap);

        for (int a = g.firstArc(u); a != -1;) {
            const Arc* x = g.arc(a);
            --indegree[x->to];
            snap.primary[x->to] = indegree[x->to];
            snap.edgeState[x->edgeId] = VisState::Accepted;
            if (indegree[x->to] == 0) {
                q[z++] = x->to;
                snap.vertexState[x->to] = VisState::Frontier;
                snap.containerCount = z - h;
                for (int i = h; i < z; ++i) snap.container[i - h] = q[i];
            }
            std::snprintf(msg, sizeof(msg), "Decrement indegree[%s] -> %d", g.vertex(x->to)->label,
                          indegree[x->to]);
            emitSnap(t, StepKind::ExamineEdge, u, x->to, x->edgeId, indegree[x->to], msg, snap);
            a = x->next;
        }
    }
    r.acyclic = r.count == g.vertexCount();
    std::snprintf(msg, sizeof(msg),
                  r.acyclic ? "Topological order complete!" : "Cycle detected: remaining vertices have indegree > 0!");
    emitSnap(t, r.acyclic ? StepKind::Finish : StepKind::NegativeCycle, -1, -1, -1, r.count, msg, snap);
    return r;
}

BipartiteResult testBipartite(const Graph& g, Trace* t) noexcept {
    BipartiteResult r{};
    for (int i = 0; i < MaxVertices; ++i) r.color[i] = -1;
    StepSnapshot snap{};
    for (int i = 0; i < MaxVertices; ++i) snap.primary[i] = -1;

    int q[MaxVertices];
    char msg[96];
    for (int s = 0; s < g.vertexCount(); ++s) {
        if (r.color[s] >= 0) continue;
        int h = 0, z = 0;
        q[z++] = s;
        r.color[s] = 0;
        snap.primary[s] = 0;
        snap.vertexState[s] = VisState::Frontier;
        snap.containerCount = 1;
        snap.container[0] = s;
        std::snprintf(msg, sizeof(msg), "Assign %s -> Group A", g.vertex(s)->label);
        emitSnap(t, StepKind::Started, s, -1, -1, 0, msg, snap);

        while (h < z) {
            int u = q[h++];
            snap.vertexState[u] = r.color[u] == 0 ? VisState::Frontier : VisState::Current;
            snap.containerCount = z - h;
            for (int i = h; i < z; ++i) snap.container[i - h] = q[i];

            for (int a = g.firstArc(u); a != -1;) {
                const Arc* x = g.arc(a);
                if (r.color[x->to] < 0) {
                    r.color[x->to] = 1 - r.color[u];
                    q[z++] = x->to;
                    snap.primary[x->to] = r.color[x->to];
                    snap.vertexState[x->to] = r.color[x->to] == 0 ? VisState::Frontier : VisState::Current;
                    snap.edgeState[x->edgeId] = VisState::Accepted;
                    snap.containerCount = z - h;
                    for (int i = h; i < z; ++i) snap.container[i - h] = q[i];
                    std::snprintf(msg, sizeof(msg), "Color %s -> Group %c", g.vertex(x->to)->label,
                                  r.color[x->to] == 0 ? 'A' : 'B');
                    emitSnap(t, StepKind::ExamineEdge, u, x->to, x->edgeId, r.color[x->to], msg, snap);
                } else if (r.color[x->to] == r.color[u]) {
                    if (r.bipartite) {
                        r.bipartite = false;
                        r.conflictFrom = u;
                        r.conflictTo = x->to;
                    }
                    snap.edgeState[x->edgeId] = VisState::Rejected;
                    snap.vertexState[u] = VisState::Rejected;
                    snap.vertexState[x->to] = VisState::Rejected;
                    snap.metricB = 1;
                    std::snprintf(msg, sizeof(msg), "CONFLICT: %s and %s share Group %c!", g.vertex(u)->label,
                                  g.vertex(x->to)->label, r.color[u] == 0 ? 'A' : 'B');
                    emitSnap(t, StepKind::RejectEdge, u, x->to, x->edgeId, r.color[u], msg, snap);
                }
                a = x->next;
            }
        }
    }
    std::snprintf(msg, sizeof(msg), r.bipartite ? "Valid 2-coloring found (Bipartite)" : "Odd cycle conflict detected!");
    emitSnap(t, StepKind::Finish, -1, -1, -1, r.bipartite ? 1 : 0, msg, snap);
    return r;
}

CriticalResult findCritical(const Graph& g, Trace* t) noexcept {
    CriticalResult r{};
    int children[MaxVertices]{}, timer = 0;
    StepSnapshot snap{};
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (!r.discovery[v]) {
            criticalDfs(g, v, -1, timer, r, children, t, snap);
            if (children[v] > 1) {
                r.articulation[v] = true;
                snap.vertexState[v] = VisState::Rejected;
                char msg[96];
                std::snprintf(msg, sizeof(msg), "ROOT ARTICULATION: %s (%d DFS children)", g.vertex(v)->label,
                              children[v]);
                emitSnap(t, StepKind::RelaxEdge, v, -1, -1, children[v], msg, snap);
            }
        }
    }
    char msg[96];
    std::snprintf(msg, sizeof(msg), "Low-link analysis complete");
    emitSnap(t, StepKind::Finish, -1, -1, -1, 0, msg, snap);
    return r;
}

FlowResult edmondsKarp(const Graph& g, int source, int sink, Trace* t) noexcept {
    FlowResult r{};
    if (source < 0 || sink < 0 || source >= g.vertexCount() || sink >= g.vertexCount() || source == sink) return r;

    for (int i = 0; i < g.edgeCount(); ++i) {
        const Edge* e = g.edge(i);
        if (e->directed && e->capacity > 0) r.residual[e->from][e->to] += e->capacity;
    }

    StepSnapshot snap{};
    snap.vertexState[source] = VisState::Accepted;
    snap.vertexState[sink] = VisState::Current;
    char msg[96];
    std::snprintf(msg, sizeof(msg), "Edmonds-Karp: Source=%s, Sink=%s", g.vertex(source)->label,
                  g.vertex(sink)->label);
    emitSnap(t, StepKind::Started, source, sink, -1, 0, msg, snap);

    int parent[MaxVertices], q[MaxVertices];
    while (true) {
        for (int v = 0; v < g.vertexCount(); ++v) parent[v] = -1;
        int h = 0, z = 0;
        q[z++] = source;
        parent[source] = source;
        while (h < z && parent[sink] < 0) {
            int u = q[h++];
            for (int v = 0; v < g.vertexCount(); ++v) {
                if (parent[v] < 0 && r.residual[u][v] > 0) {
                    parent[v] = u;
                    q[z++] = v;
                }
            }
        }
        if (parent[sink] < 0) break;

        int bottleneck = Infinity;
        for (int v = sink; v != source; v = parent[v]) {
            if (r.residual[parent[v]][v] < bottleneck) bottleneck = r.residual[parent[v]][v];
        }
        for (int e = 0; e < g.edgeCount(); ++e) snap.edgeState[e] = VisState::Unvisited;

        for (int v = sink; v != source; v = parent[v]) {
            int u = parent[v];
            r.residual[u][v] -= bottleneck;
            r.residual[v][u] += bottleneck;
            int eid = g.edgeBetween(u, v);
            if (eid >= 0) snap.edgeState[eid] = VisState::Accepted;
        }
        r.totalFlow += bottleneck;
        snap.metricA = r.totalFlow;
        std::snprintf(msg, sizeof(msg), "Augment path with bottleneck +%d (Total=%d)", bottleneck, r.totalFlow);
        emitSnap(t, StepKind::RelaxEdge, source, sink, -1, bottleneck, msg, snap);
    }

    // Min-cut reachability in final residual graph
    for (int v = 0; v < g.vertexCount(); ++v) r.sourceSide[v] = false;
    int h = 0, z = 0;
    q[z++] = source;
    r.sourceSide[source] = true;
    while (h < z) {
        int u = q[h++];
        for (int v = 0; v < g.vertexCount(); ++v) {
            if (!r.sourceSide[v] && r.residual[u][v] > 0) {
                r.sourceSide[v] = true;
                q[z++] = v;
            }
        }
    }

    // Reconstruct per-edge flows accurately (handling forward & possible opposite edges)
    int usedResidual[MaxVertices][MaxVertices]{};
    for (int u = 0; u < g.vertexCount(); ++u)
        for (int v = 0; v < g.vertexCount(); ++v) usedResidual[u][v] = r.residual[u][v];

    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* x = g.edge(e);
        if (x->directed && x->capacity > 0) {
            int capLeft = usedResidual[x->from][x->to];
            if (capLeft >= x->capacity) {
                r.flow[e] = 0;
                usedResidual[x->from][x->to] -= x->capacity;
            } else {
                r.flow[e] = x->capacity - capLeft;
                usedResidual[x->from][x->to] = 0;
            }
            if (r.sourceSide[x->from] && !r.sourceSide[x->to]) {
                r.cutCapacity += x->capacity;
                snap.edgeState[e] = VisState::Rejected;
            }
        }
    }

    for (int v = 0; v < g.vertexCount(); ++v) {
        snap.vertexState[v] = r.sourceSide[v] ? VisState::Accepted : VisState::Current;
    }
    snap.metricA = r.totalFlow;
    snap.metricB = r.cutCapacity;
    std::snprintf(msg, sizeof(msg), "Max-Flow = %d, Min-Cut = %d", r.totalFlow, r.cutCapacity);
    emitSnap(t, StepKind::Finish, source, sink, -1, r.totalFlow, msg, snap);
    return r;
}

} // namespace vault
