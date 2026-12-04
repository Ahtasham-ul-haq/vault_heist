#include "vault/MissionController.hpp"

#include <cstdio>
#include <cstring>

namespace vault {
namespace {

int ufFind(int* p, int x) noexcept {
    while (p[x] != x) {
        p[x] = p[p[x]];
        x = p[x];
    }
    return x;
}

bool ufUnite(int* p, int* sz, int a, int b) noexcept {
    a = ufFind(p, a);
    b = ufFind(p, b);
    if (a == b) return false;
    if (sz[a] < sz[b]) {
        int q = a;
        a = b;
        b = q;
    }
    p[b] = a;
    sz[a] += sz[b];
    return true;
}

void sortEdgeIds(const Graph& g, int* ids, int count) noexcept {
    for (int i = 1; i < count; ++i) {
        int key = ids[i];
        int kw = g.edge(key)->weight;
        int j = i - 1;
        while (j >= 0 && g.edge(ids[j])->weight > kw) {
            ids[j + 1] = ids[j];
            --j;
        }
        ids[j + 1] = key;
    }
}

} // namespace

void MissionController::init(int missionIndex, PlayMode mode, int size, int weightScale, int variant) noexcept {
    mission_ = (missionIndex >= 0 && missionIndex < LevelManager::MissionCount) ? missionIndex : 0;
    mode_ = mode;
    size_ = size;
    weightScale_ = weightScale;
    variant_ = variant;
    graph_ = LevelManager::createGraph(mission_, size_, weightScale_, variant_);
    restart();
}

void MissionController::setMode(PlayMode mode) noexcept {
    if (mode_ == mode) return;
    mode_ = mode;
    restart();
}

void MissionController::restart() noexcept {
    autoStep_ = 0;
    hintLevel_ = 0;
    hintMsg_[0] = '\0';
    manualComplete_ = false;

    int optimalCost = 0;
    bool isRoute = (mission_ == 2); // Only Dijkstra uses non-negative route-weight heat
    if (isRoute) {
        referenceSp_ = dijkstra(graph_, 0);
        int dest = graph_.vertexCount() - 1;
        optimalCost = (dest >= 0 && referenceSp_.distance[dest] < Infinity) ? referenceSp_.distance[dest] : 10;
    }
    score_.reset(isRoute, optimalCost);

    buildAutomatedTrace();
    initManualState();
}

void MissionController::setStatus(const char* msg) noexcept {
    if (!msg) {
        statusMsg_[0] = '\0';
        return;
    }
    std::strncpy(statusMsg_, msg, sizeof(statusMsg_) - 1);
    statusMsg_[sizeof(statusMsg_) - 1] = '\0';
}

void MissionController::recordError(const char* msg) noexcept {
    score_.recordMistake(2);
    setStatus(msg);
}

void MissionController::buildAutomatedTrace() noexcept {
    trace_.clear();
    switch (mission_) {
        case 0: componentsAndCycles(graph_, &trace_); break;
        case 1:
            breadthFirst(graph_, 0, &trace_);
            depthFirst(graph_, 0, &trace_);
            break;
        case 2: dijkstra(graph_, 0, &trace_); break;
        case 3: bellmanFord(graph_, 0, &trace_); break;
        case 4: kruskal(graph_, &trace_); break;
        case 5: prim(graph_, 0, &trace_); break;
        case 6: topologicalSort(graph_, &trace_); break;
        case 7: testBipartite(graph_, &trace_); break;
        case 8: findCritical(graph_, &trace_); break;
        case 9: edmondsKarp(graph_, 0, graph_.vertexCount() - 1, &trace_); break;
        default: break;
    }
}

void MissionController::initManualState() noexcept {
    manualSnap_ = StepSnapshot{};
    currentVertex_ = -1;
    qHead_ = 0;
    qTail_ = 0;
    stackTop_ = 0;
    orderCount_ = 0;
    phase_ = 0;
    bfPass_ = 1;
    bfChanged_ = false;
    bfNegCycleReported_ = false;
    kruskalIdx_ = 0;
    mstCount_ = 0;
    mstWeight_ = 0;
    topoCycleReported_ = false;
    selectedColor_ = 0;
    bipConflictReported_ = false;
    conflictU_ = -1;
    conflictV_ = -1;
    pathLen_ = 0;
    pathBottleneck_ = 0;
    totalFlow_ = 0;
    flowDone_ = false;
    repTab_ = 0;
    tabVisited_[0] = true;
    tabVisited_[1] = false;
    tabVisited_[2] = false;
    quizIdx_ = 0;

    for (int i = 0; i < MaxVertices; ++i) {
        visited_[i] = false;
        parent_[i] = -1;
        dist_[i] = Infinity;
        ufParent_[i] = i;
        ufSize_[i] = 1;
        inMst_[i] = false;
        indegree_[i] = 0;
        color_[i] = -1;
        markedArtic_[i] = false;
        manualSnap_.secondary[i] = -1;
    }
    for (int e = 0; e < MaxEdges; ++e) {
        edgeChecked_[e] = false;
        markedBridge_[e] = false;
    }
    for (int u = 0; u < MaxVertices; ++u)
        for (int v = 0; v < MaxVertices; ++v) residual_[u][v] = 0;

    const int n = graph_.vertexCount();
    switch (mission_) {
        case 0:
            setStatus("Inspect Matrix, Adj List, Edge List, then complete the 4-question Quiz.");
            break;
        case 1:
            setStatus("Phase 1 (BFS): Click any district to begin scouting.");
            break;
        case 2:
            referenceSp_ = dijkstra(graph_, 0);
            dist_[0] = 0;
            setStatus("Click unsettled vertex with minimum distance (Vault, d=0).");
            break;
        case 3:
            dist_[0] = 0;
            setStatus("Pass 1: Click an edge to relax it, or click 'Run Pass'.");
            break;
        case 4:
            for (int e = 0; e < graph_.edgeCount(); ++e) sortedEdges_[e] = e;
            sortEdgeIds(graph_, sortedEdges_, graph_.edgeCount());
            setStatus("Inspect highlighted smallest edge. Choose Accept or Reject.");
            break;
        case 5:
            setStatus("Click any starting district (e.g., Vault) to begin Prim's MST.");
            break;
        case 6:
            for (int e = 0; e < graph_.edgeCount(); ++e) ++indegree_[graph_.edge(e)->to];
            for (int v = 0; v < n; ++v) {
                if (indegree_[v] == 0) queue_[qTail_++] = v;
            }
            setStatus("Click a district with Indegree 0 to schedule it next.");
            break;
        case 7:
            color_[0] = 0;
            queue_[qTail_++] = 0;
            visited_[0] = true;
            setStatus("Vault is Group A. Select Group A/B and click an uncolored neighbor.");
            break;
        case 8:
            criticalRef_ = findCritical(graph_);
            for (int v = 0; v < n; ++v) {
                manualSnap_.primary[v] = criticalRef_.discovery[v];
                manualSnap_.secondary[v] = criticalRef_.low[v];
            }
            setStatus("Click all Bridges (edges) and Articulation Points (vertices), then Verify.");
            break;
        case 9:
            for (int e = 0; e < graph_.edgeCount(); ++e) {
                const Edge* x = graph_.edge(e);
                if (x->directed && x->capacity > 0) residual_[x->from][x->to] += x->capacity;
            }
            path_[0] = 0;
            pathLen_ = 1;
            pathBottleneck_ = Infinity;
            setStatus("Build augmenting path from Vault (0) to Airfield by clicking next vertex.");
            break;
        default: break;
    }
    syncManualSnapshot();
}

void MissionController::syncManualSnapshot() noexcept {
    const int n = graph_.vertexCount();
    const int m = graph_.edgeCount();
    for (int v = 0; v < n; ++v) manualSnap_.vertexState[v] = VisState::Unvisited;
    for (int e = 0; e < m; ++e) manualSnap_.edgeState[e] = VisState::Unvisited;

    switch (mission_) {
        case 0:
            for (int v = 0; v < n; ++v) manualSnap_.primary[v] = graph_.degree(v);
            manualSnap_.metricA = n;
            manualSnap_.metricB = m;
            break;
        case 1:
            for (int v = 0; v < n; ++v) {
                manualSnap_.secondary[v] = parent_[v];
                if (visited_[v]) manualSnap_.vertexState[v] = VisState::Visited;
            }
            if (phase_ == 0) {
                for (int i = qHead_; i < qTail_; ++i) manualSnap_.vertexState[queue_[i]] = VisState::Frontier;
                manualSnap_.containerCount = qTail_ - qHead_;
                for (int i = qHead_; i < qTail_; ++i) manualSnap_.container[i - qHead_] = queue_[i];
            } else {
                for (int i = 0; i < stackTop_; ++i) manualSnap_.vertexState[stack_[i]] = VisState::Frontier;
                manualSnap_.containerCount = stackTop_;
                for (int i = 0; i < stackTop_; ++i) manualSnap_.container[i] = stack_[i];
            }
            if (currentVertex_ >= 0) manualSnap_.vertexState[currentVertex_] = VisState::Current;
            for (int i = 0; i < orderCount_; ++i) {
                int v = order_[i];
                manualSnap_.primary[v] = i + 1;
                if (parent_[v] >= 0) {
                    int eid = graph_.undirectedEdgeBetween(parent_[v], v);
                    if (eid >= 0) manualSnap_.edgeState[eid] = VisState::Accepted;
                }
            }
            manualSnap_.metricA = phase_;
            manualSnap_.metricB = orderCount_;
            break;
        case 2:
        case 3:
            for (int v = 0; v < n; ++v) {
                manualSnap_.primary[v] = dist_[v];
                manualSnap_.secondary[v] = parent_[v];
                if (visited_[v])
                    manualSnap_.vertexState[v] = VisState::Visited;
                else if (dist_[v] < Infinity)
                    manualSnap_.vertexState[v] = VisState::Frontier;
            }
            if (currentVertex_ >= 0) manualSnap_.vertexState[currentVertex_] = VisState::Current;
            if (manualComplete_) {
                int cur = n - 1;
                while (cur > 0 && parent_[cur] >= 0) {
                    int eid = graph_.undirectedEdgeBetween(parent_[cur], cur);
                    if (eid >= 0) manualSnap_.edgeState[eid] = VisState::Accepted;
                    manualSnap_.vertexState[cur] = VisState::Accepted;
                    cur = parent_[cur];
                }
                if (cur == 0) manualSnap_.vertexState[0] = VisState::Accepted;
            }
            manualSnap_.metricA = (mission_ == 3) ? bfPass_ : (dist_[n - 1] < Infinity ? dist_[n - 1] : 0);
            break;
        case 4:
            for (int v = 0; v < n; ++v) manualSnap_.primary[v] = ufFind(ufParent_, v);
            for (int i = 0; i < mstCount_; ++i) {
                int eid = mstEdges_[i];
                manualSnap_.edgeState[eid] = VisState::Accepted;
                const Edge* e = graph_.edge(eid);
                manualSnap_.vertexState[e->from] = VisState::Accepted;
                manualSnap_.vertexState[e->to] = VisState::Accepted;
            }
            if (!manualComplete_ && kruskalIdx_ < m) {
                manualSnap_.edgeState[sortedEdges_[kruskalIdx_]] = VisState::Current;
            }
            manualSnap_.metricA = mstWeight_;
            manualSnap_.metricB = mstCount_;
            break;
        case 5:
            for (int v = 0; v < n; ++v) {
                if (inMst_[v]) manualSnap_.vertexState[v] = VisState::Accepted;
            }
            for (int i = 0; i < mstCount_; ++i) manualSnap_.edgeState[mstEdges_[i]] = VisState::Accepted;
            for (int e = 0; e < m; ++e) {
                const Edge* x = graph_.edge(e);
                if (inMst_[x->from] != inMst_[x->to]) manualSnap_.edgeState[e] = VisState::Frontier;
            }
            manualSnap_.metricA = mstWeight_;
            manualSnap_.metricB = mstCount_;
            break;
        case 6:
            for (int v = 0; v < n; ++v) {
                manualSnap_.primary[v] = indegree_[v];
                if (visited_[v])
                    manualSnap_.vertexState[v] = VisState::Accepted;
                else if (indegree_[v] == 0)
                    manualSnap_.vertexState[v] = VisState::Frontier;
            }
            manualSnap_.containerCount = orderCount_;
            for (int i = 0; i < orderCount_; ++i) manualSnap_.container[i] = order_[i];
            manualSnap_.metricA = orderCount_;
            break;
        case 7:
            for (int v = 0; v < n; ++v) {
                manualSnap_.primary[v] = color_[v];
                if (color_[v] == 0)
                    manualSnap_.vertexState[v] = VisState::Frontier;
                else if (color_[v] == 1)
                    manualSnap_.vertexState[v] = VisState::Current;
            }
            if (bipConflictReported_ && conflictU_ >= 0 && conflictV_ >= 0) {
                manualSnap_.vertexState[conflictU_] = VisState::Rejected;
                manualSnap_.vertexState[conflictV_] = VisState::Rejected;
                int eid = graph_.undirectedEdgeBetween(conflictU_, conflictV_);
                if (eid >= 0) manualSnap_.edgeState[eid] = VisState::Rejected;
            }
            manualSnap_.metricA = selectedColor_;
            break;
        case 8:
            for (int v = 0; v < n; ++v) {
                manualSnap_.primary[v] = criticalRef_.discovery[v];
                manualSnap_.secondary[v] = criticalRef_.low[v];
                if (markedArtic_[v]) manualSnap_.vertexState[v] = VisState::Rejected;
            }
            for (int e = 0; e < m; ++e) {
                if (markedBridge_[e]) manualSnap_.edgeState[e] = VisState::Rejected;
            }
            break;
        case 9:
            manualSnap_.vertexState[0] = VisState::Accepted;
            manualSnap_.vertexState[n - 1] = VisState::Current;
            for (int i = 0; i < pathLen_; ++i) {
                manualSnap_.vertexState[path_[i]] = VisState::Frontier;
                if (i > 0) {
                    int eid = graph_.edgeBetween(path_[i - 1], path_[i]);
                    if (eid >= 0) manualSnap_.edgeState[eid] = VisState::Accepted;
                }
            }
            manualSnap_.metricA = totalFlow_;
            manualSnap_.metricB = pathLen_ > 1 ? pathBottleneck_ : 0;
            break;
        default: break;
    }
}

bool MissionController::stepForward() noexcept {
    if (autoStep_ >= trace_.count) return false;
    ++autoStep_;
    return true;
}

bool MissionController::stepBackward() noexcept {
    if (autoStep_ <= 0) return false;
    --autoStep_;
    return true;
}

const StepSnapshot& MissionController::currentSnapshot() const noexcept {
    if (mode_ == PlayMode::Automated) {
        if (autoStep_ > 0 && autoStep_ <= trace_.count && trace_.steps) {
            return trace_.steps[autoStep_ - 1].snapshot;
        }
        static StepSnapshot empty{};
        return empty;
    }
    return manualSnap_;
}

bool MissionController::onVertexClick(int v) noexcept {
    if (mode_ != PlayMode::Manual || manualComplete_ || v < 0 || v >= graph_.vertexCount()) return false;

    if (mission_ == 1) {
        // BFS (phase_ == 0) then DFS (phase_ == 1)
        if (phase_ == 0) {
            auto checkBfsDone = [&]() -> bool {
                for (int i = 0; i < orderCount_; ++i) {
                    for (int a = graph_.firstArc(order_[i]); a != -1; a = graph_.arc(a)->next) {
                        if (!visited_[graph_.arc(a)->to]) return false;
                    }
                }
                return qHead_ >= qTail_;
            };
            auto advanceQueueToActive = [&]() {
                while (qHead_ < qTail_) {
                    bool curHas = false;
                    for (int a = graph_.firstArc(currentVertex_); a != -1; a = graph_.arc(a)->next) {
                        if (!visited_[graph_.arc(a)->to]) curHas = true;
                    }
                    if (curHas) break;
                    currentVertex_ = queue_[qHead_++];
                    order_[orderCount_++] = currentVertex_;
                }
            };
            auto startDfsPhase = [&]() {
                phase_ = 1;
                for (int i = 0; i < MaxVertices; ++i) {
                    visited_[i] = false;
                    parent_[i] = -1;
                }
                orderCount_ = 0;
                stackTop_ = 0;
                currentVertex_ = -1;
                setStatus("BFS Complete! Phase 2 (DFS): Click a starting district.");
            };

            if (orderCount_ == 0 && qHead_ == qTail_) {
                visited_[v] = true;
                parent_[v] = -1;
                queue_[qTail_++] = v;
                currentVertex_ = v;
                order_[orderCount_++] = v;
                qHead_++;
                if (checkBfsDone()) {
                    startDfsPhase();
                } else {
                    setStatus("BFS started! Click an unvisited neighbor of the gold district.");
                }
                syncManualSnapshot();
                return true;
            }

            bool hasUnvisited = false;
            for (int a = graph_.firstArc(currentVertex_); a != -1; a = graph_.arc(a)->next) {
                if (!visited_[graph_.arc(a)->to]) hasUnvisited = true;
            }
            if (hasUnvisited) {
                if (graph_.hasEdge(currentVertex_, v) && !visited_[v]) {
                    visited_[v] = true;
                    parent_[v] = currentVertex_;
                    queue_[qTail_++] = v;
                    advanceQueueToActive();
                    if (checkBfsDone()) {
                        startDfsPhase();
                    } else {
                        setStatus("Enqueued neighbor! Click an unvisited neighbor of the gold district.");
                    }
                    syncManualSnapshot();
                    return true;
                }
                recordError("Pick an unvisited neighbor adjacent to the gold district.");
                return false;
            } else {
                if (qHead_ < qTail_ && v == queue_[qHead_]) {
                    currentVertex_ = queue_[qHead_++];
                    order_[orderCount_++] = currentVertex_;
                    advanceQueueToActive();
                    if (checkBfsDone()) {
                        startDfsPhase();
                    } else {
                        setStatus("Dequeued next district! Click its unvisited neighbors.");
                    }
                    syncManualSnapshot();
                    return true;
                }
                if (checkBfsDone()) {
                    startDfsPhase();
                    syncManualSnapshot();
                    return true;
                }
                recordError("Current vertex exhausted. Click the next queued (blue) vertex.");
                return false;
            }
        } else {
            // Phase 2: DFS
            if (currentVertex_ < 0) {
                visited_[v] = true;
                parent_[v] = -1;
                stack_[stackTop_++] = v;
                order_[orderCount_++] = v;
                currentVertex_ = v;
                TraversalResult ref = depthFirst(graph_, order_[0]);
                if (orderCount_ == ref.count) {
                    manualComplete_ = true;
                    setStatus("Both BFS and DFS phases complete!");
                } else {
                    setStatus("DFS started! Click an unvisited neighbor to go deeper.");
                }
                syncManualSnapshot();
                return true;
            }
            if (graph_.hasEdge(currentVertex_, v) && !visited_[v]) {
                visited_[v] = true;
                parent_[v] = currentVertex_;
                stack_[stackTop_++] = v;
                order_[orderCount_++] = v;
                currentVertex_ = v;
                TraversalResult ref = depthFirst(graph_, order_[0]);
                if (orderCount_ == ref.count) {
                    manualComplete_ = true;
                    setStatus("Both BFS and DFS phases complete!");
                } else {
                    bool curHas = false;
                    for (int a = graph_.firstArc(currentVertex_); a != -1; a = graph_.arc(a)->next) {
                        if (!visited_[graph_.arc(a)->to]) curHas = true;
                    }
                    setStatus(curHas ? "Explored deeper! Click an unvisited neighbor."
                                     : "Dead end! Click 'Backtrack' button below.");
                }
                syncManualSnapshot();
                return true;
            }
            recordError("Click an unvisited neighbor of the gold vertex, or click Backtrack.");
            return false;
        }
    }

    if (mission_ == 2) {
        // Dijkstra: phase_ == 0 -> pick min unsettled vertex; phase_ == 1 -> click neighbor to relax
        if (phase_ == 0) {
            if (visited_[v]) {
                recordError("That district is already settled.");
                return false;
            }
            int minD = Infinity;
            for (int i = 0; i < graph_.vertexCount(); ++i) {
                if (!visited_[i] && dist_[i] < minD) minD = dist_[i];
            }
            if (dist_[v] != minD || minD == Infinity) {
                recordError("Select the unsettled vertex with the SMALLEST tentative distance.");
                return false;
            }
            currentVertex_ = v;
            visited_[v] = true;
            score_.recordEdgeCost(0);
            if (v == graph_.vertexCount() - 1) {
                manualComplete_ = true;
                setStatus("Airfield settled with optimal distance! Click Finish.");
                syncManualSnapshot();
                return true;
            }
            // Check if any unvisited neighbor exists
            bool hasUnvisited = false;
            for (int a = graph_.firstArc(v); a != -1; a = graph_.arc(a)->next) {
                if (!visited_[graph_.arc(a)->to]) hasUnvisited = true;
            }
            if (hasUnvisited) {
                phase_ = 1;
                for (int e = 0; e < MaxEdges; ++e) edgeChecked_[e] = false;
                setStatus("Click each unvisited neighbor of gold vertex to relax edges.");
            } else {
                setStatus("No unvisited neighbors. Pick next min-distance vertex.");
            }
            syncManualSnapshot();
            return true;
        } else {
            int eid = graph_.edgeBetween(currentVertex_, v);
            if (eid < 0 || visited_[v]) {
                recordError("Click an unvisited neighbor of the gold vertex to relax.");
                return false;
            }
            const Edge* e = graph_.edge(eid);
            edgeChecked_[eid] = true;
            if (dist_[currentVertex_] + e->weight < dist_[v]) {
                dist_[v] = dist_[currentVertex_] + e->weight;
                parent_[v] = currentVertex_;
                score_.recordEdgeCost(e->weight);
                setStatus("Relaxed edge! Updated tentative distance.");
            } else {
                setStatus("Checked edge: no shorter path found.");
            }
            bool remaining = false;
            for (int a = graph_.firstArc(currentVertex_); a != -1; a = graph_.arc(a)->next) {
                const Arc* x = graph_.arc(a);
                if (!visited_[x->to] && !edgeChecked_[x->edgeId]) remaining = true;
            }
            if (!remaining) {
                phase_ = 0;
                currentVertex_ = -1;
                setStatus("All neighbors checked! Select next min-distance vertex.");
            }
            syncManualSnapshot();
            return true;
        }
    }

    if (mission_ == 5) {
        // Prim's MST
        if (mstCount_ == 0 && !inMst_[0]) {
            // Check if any vertex is in MST yet
            bool anyIn = false;
            for (int i = 0; i < graph_.vertexCount(); ++i)
                if (inMst_[i]) anyIn = true;
            if (!anyIn) {
                inMst_[v] = true;
                setStatus("Starting district added! Click the minimum crossing edge (blue).");
                syncManualSnapshot();
                return true;
            }
        }
        // Allow clicking an unvisited vertex if it connects via the minimum crossing edge
        int minW = Infinity;
        for (int e = 0; e < graph_.edgeCount(); ++e) {
            const Edge* x = graph_.edge(e);
            if (inMst_[x->from] != inMst_[x->to] && x->weight < minW) minW = x->weight;
        }
        if (!inMst_[v]) {
            int bestEdge = -1;
            for (int e = 0; e < graph_.edgeCount(); ++e) {
                const Edge* x = graph_.edge(e);
                if (((inMst_[x->from] && x->to == v) || (inMst_[x->to] && x->from == v)) && x->weight == minW) {
                    bestEdge = e;
                    break;
                }
            }
            if (bestEdge >= 0) {
                inMst_[v] = true;
                mstEdges_[mstCount_++] = bestEdge;
                mstWeight_ += graph_.edge(bestEdge)->weight;
                if (mstCount_ == graph_.vertexCount() - 1) {
                    manualComplete_ = true;
                    setStatus("Prim's MST complete! Click Finish to validate.");
                } else {
                    setStatus("Added minimum crossing edge! Pick next minimum crossing edge.");
                }
                syncManualSnapshot();
                return true;
            }
        }
        recordError("Select the minimum-weight crossing edge connecting MST to an unvisited district.");
        return false;
    }

    if (mission_ == 6) {
        // Kahn's Topological Sort
        if (visited_[v]) {
            recordError("District is already scheduled.");
            return false;
        }
        if (indegree_[v] != 0) {
            recordError("Cannot schedule: indegree is not 0 (prerequisites remain)!");
            return false;
        }
        visited_[v] = true;
        order_[orderCount_++] = v;
        for (int a = graph_.firstArc(v); a != -1; a = graph_.arc(a)->next) {
            --indegree_[graph_.arc(a)->to];
        }
        if (orderCount_ == graph_.vertexCount()) {
            manualComplete_ = true;
            setStatus("Topological ordering complete! Click Finish to validate.");
        } else {
            bool anyZero = false;
            for (int i = 0; i < graph_.vertexCount(); ++i) {
                if (!visited_[i] && indegree_[i] == 0) anyZero = true;
            }
            if (!anyZero) {
                setStatus("No zero-indegree districts remain! Click 'Report Cycle'.");
            } else {
                setStatus("Scheduled! Select next district with Indegree 0.");
            }
        }
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 7) {
        // Bipartite 2-coloring
        if (color_[v] >= 0) {
            recordError("District already assigned a group.");
            return false;
        }
        // Check adjacent colored neighbors
        bool hasColoredNeighbor = false;
        bool conflict = false;
        for (int a = graph_.firstArc(v); a != -1; a = graph_.arc(a)->next) {
            int nb = graph_.arc(a)->to;
            if (color_[nb] >= 0) {
                hasColoredNeighbor = true;
                if (color_[nb] == selectedColor_) {
                    conflict = true;
                    conflictU_ = v;
                    conflictV_ = nb;
                }
            }
        }
        if (!hasColoredNeighbor) {
            recordError("Assign a neighbor of an already-colored district.");
            return false;
        }
        if (conflict) {
            // Check if ANY valid color exists for v
            bool canA = true, canB = true;
            for (int a = graph_.firstArc(v); a != -1; a = graph_.arc(a)->next) {
                int nb = graph_.arc(a)->to;
                if (color_[nb] == 0) canA = false;
                if (color_[nb] == 1) canB = false;
            }
            if (!canA && !canB) {
                bipConflictReported_ = true;
                manualComplete_ = true;
                setStatus("Odd-cycle conflict detected! Graph is NOT bipartite. Click Finish.");
                syncManualSnapshot();
                return true;
            }
            recordError("Conflict! Adjacent vertex already has that group. Switch Group A/B.");
            return false;
        }
        color_[v] = selectedColor_;
        bool allColored = true;
        for (int i = 0; i < graph_.vertexCount(); ++i) {
            if (color_[i] < 0) allColored = false;
        }
        if (allColored) {
            // Check if any edge still has same color (e.g. if last vertex closed an odd cycle)
            for (int e = 0; e < graph_.edgeCount(); ++e) {
                const Edge* x = graph_.edge(e);
                if (color_[x->from] == color_[x->to]) {
                    bipConflictReported_ = true;
                    conflictU_ = x->from;
                    conflictV_ = x->to;
                    break;
                }
            }
            manualComplete_ = true;
            setStatus(bipConflictReported_ ? "Odd-cycle conflict found! Click Finish."
                                           : "Valid 2-coloring complete! Click Finish.");
        } else {
            setStatus("Assigned! Continue coloring adjacent districts.");
        }
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 8) {
        // Bridges & Articulation Points: toggle articulation point
        markedArtic_[v] = !markedArtic_[v];
        setStatus(markedArtic_[v] ? "Marked vertex as Articulation Point." : "Unmarked vertex.");
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 9) {
        // Edmonds-Karp augmenting path building
        int u = path_[pathLen_ - 1];
        if (u == graph_.vertexCount() - 1) {
            setStatus("Sink reached! Click 'Augment Flow' to push bottleneck.");
            return false;
        }
        if (residual_[u][v] <= 0) {
            recordError("No positive residual capacity on that edge!");
            return false;
        }
        for (int i = 0; i < pathLen_; ++i) {
            if (path_[i] == v) {
                recordError("Vertex already in current augmenting path.");
                return false;
            }
        }
        if (residual_[u][v] < pathBottleneck_) pathBottleneck_ = residual_[u][v];
        path_[pathLen_++] = v;
        if (v == graph_.vertexCount() - 1) {
            setStatus("Path reaches Airfield! Click 'Augment Flow' to push bottleneck.");
        } else {
            setStatus("Extended augmenting path. Continue toward Airfield.");
        }
        syncManualSnapshot();
        return true;
    }

    return false;
}

bool MissionController::onEdgeClick(int eid) noexcept {
    if (mode_ != PlayMode::Manual || manualComplete_ || eid < 0 || eid >= graph_.edgeCount()) return false;
    const Edge* e = graph_.edge(eid);

    if (mission_ == 2 && phase_ == 1) {
        if (e->from == currentVertex_) return onVertexClick(e->to);
        if (!e->directed && e->to == currentVertex_) return onVertexClick(e->from);
        recordError("Select an edge incident to the gold vertex.");
        return false;
    }

    if (mission_ == 3) {
        // Bellman-Ford individual edge relaxation
        if (bfPass_ >= graph_.vertexCount()) {
            // Negative cycle check phase
            if (dist_[e->from] != Infinity && dist_[e->from] + e->weight < dist_[e->to]) {
                bfNegCycleReported_ = true;
                manualComplete_ = true;
                setStatus("Reachable negative cycle confirmed! Click Finish.");
                syncManualSnapshot();
                return true;
            }
            recordError("This edge cannot be relaxed further.");
            return false;
        }
        if (dist_[e->from] != Infinity && dist_[e->from] + e->weight < dist_[e->to]) {
            dist_[e->to] = dist_[e->from] + e->weight;
            parent_[e->to] = e->from;
            bfChanged_ = true;
            setStatus("Edge relaxed! Continue relaxing edges or click 'Next Pass'.");
            syncManualSnapshot();
            return true;
        }
        setStatus("No improvement on this edge (d[u] + w >= d[v]).");
        return true;
    }

    if (mission_ == 5) {
        // Prim's MST edge click
        if (inMst_[e->from] == inMst_[e->to]) {
            recordError("Choose a crossing edge (one endpoint in MST, one outside).");
            return false;
        }
        int target = inMst_[e->from] ? e->to : e->from;
        return onVertexClick(target);
    }

    if (mission_ == 8) {
        markedBridge_[eid] = !markedBridge_[eid];
        setStatus(markedBridge_[eid] ? "Marked edge as Bridge." : "Unmarked edge.");
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 9) {
        int u = path_[pathLen_ - 1];
        if (e->from == u && residual_[u][e->to] > 0) return onVertexClick(e->to);
        if (e->to == u && residual_[u][e->from] > 0) return onVertexClick(e->from);
        recordError("Click an edge with positive residual capacity from the path tip.");
        return false;
    }

    return false;
}

bool MissionController::onAction(int actionId) noexcept {
    if (mode_ != PlayMode::Manual) return false;

    if (mission_ == 0) {
        if (actionId >= 0 && actionId <= 3) {
            repTab_ = actionId;
            if (actionId < 3) tabVisited_[actionId] = true;
            setStatus(actionId < 3 ? "Inspecting representation. Visit all 3 tabs and complete the Quiz."
                                   : "Answer the quiz questions using the representation data.");
            return true;
        }
        if (repTab_ == 3 && actionId >= 10 && actionId <= 13 && quizIdx_ < 4) {
            int chosen = actionId - 10;
            const int correctAns[4] = {0, 1, 2, 1};
            if (chosen == correctAns[quizIdx_]) {
                ++quizIdx_;
                if (quizIdx_ >= 4) {
                    manualComplete_ = true;
                    setStatus("Quiz complete! Validating mission...");
                } else {
                    setStatus("Correct! Next question.");
                }
                return true;
            }
            recordError("Incorrect answer. Check the graph representations and try again.");
            return false;
        }
        return false;
    }

    if (mission_ == 1 && phase_ == 1 && actionId == 0) {
        // Backtrack in DFS
        if (stackTop_ > 1) {
            --stackTop_;
            currentVertex_ = stack_[stackTop_ - 1];
            setStatus("Backtracked in DFS stack.");
            syncManualSnapshot();
            return true;
        }
        return false;
    }

    if (mission_ == 3) {
        if (actionId == 0 && bfPass_ < graph_.vertexCount()) {
            // Run full pass
            bool any = false;
            for (int i = 0; i < graph_.edgeCount(); ++i) {
                const Edge* e = graph_.edge(i);
                if (dist_[e->from] != Infinity && dist_[e->from] + e->weight < dist_[e->to]) {
                    dist_[e->to] = dist_[e->from] + e->weight;
                    parent_[e->to] = e->from;
                    any = true;
                }
            }
            ++bfPass_;
            if (!any || bfPass_ >= graph_.vertexCount()) {
                bfPass_ = graph_.vertexCount();
                setStatus("V-1 passes done! Click 'Check Neg Cycle' to verify.");
            } else {
                char msg[96];
                std::snprintf(msg, sizeof(msg), "Pass %d: relax edges or run full pass.", bfPass_);
                setStatus(msg);
            }
            syncManualSnapshot();
            return true;
        }
        if (actionId == 1) {
            // Check negative cycle
            if (bfPass_ < graph_.vertexCount()) {
                recordError("Complete all V-1 passes before running negative-cycle detection.");
                return false;
            }
            bool cycle = false;
            for (int i = 0; i < graph_.edgeCount(); ++i) {
                const Edge* e = graph_.edge(i);
                if (dist_[e->from] != Infinity && dist_[e->from] + e->weight < dist_[e->to]) cycle = true;
            }
            bfNegCycleReported_ = cycle;
            manualComplete_ = true;
            setStatus(cycle ? "Reachable negative cycle detected! Click Finish."
                            : "No reachable negative cycle! Shortest distances valid. Click Finish.");
            syncManualSnapshot();
            return true;
        }
    }

    if (mission_ == 4 && !manualComplete_ && kruskalIdx_ < graph_.edgeCount()) {
        const Edge* e = graph_.edge(sortedEdges_[kruskalIdx_]);
        bool sameComp = ufFind(ufParent_, e->from) == ufFind(ufParent_, e->to);
        if (actionId == 0) { // Accept
            if (sameComp) {
                recordError("Invalid! Accepting this edge creates a cycle (same component).");
                return false;
            }
            ufUnite(ufParent_, ufSize_, e->from, e->to);
            mstEdges_[mstCount_++] = e->id;
            mstWeight_ += e->weight;
            ++kruskalIdx_;
            if (mstCount_ == graph_.vertexCount() - 1) {
                manualComplete_ = true;
                setStatus("Kruskal MST complete (V-1 edges)! Click Finish.");
            } else {
                setStatus("Edge accepted! Inspect next smallest edge.");
            }
            syncManualSnapshot();
            return true;
        }
        if (actionId == 1) { // Reject
            if (!sameComp) {
                recordError("This edge connects two different components — it is safe and minimal!");
                return false;
            }
            ++kruskalIdx_;
            setStatus("Correctly rejected cycle-forming edge.");
            syncManualSnapshot();
            return true;
        }
    }

    if (mission_ == 6 && actionId == 0) {
        // Report cycle
        bool anyZero = false;
        for (int i = 0; i < graph_.vertexCount(); ++i) {
            if (!visited_[i] && indegree_[i] == 0) anyZero = true;
        }
        if (anyZero) {
            recordError("Zero-indegree vertices still exist! Schedule them first.");
            return false;
        }
        topoCycleReported_ = true;
        manualComplete_ = true;
        setStatus("Directed cycle confirmed — topological ordering is impossible. Click Finish.");
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 7) {
        if (actionId == 0) {
            selectedColor_ = 1 - selectedColor_;
            setStatus(selectedColor_ == 0 ? "Selected Group A (Blue)." : "Selected Group B (Gold).");
            syncManualSnapshot();
            return true;
        }
        if (actionId == 1) {
            BipartiteResult ref = testBipartite(graph_);
            if (ref.bipartite) {
                recordError("This graph IS bipartite — continue 2-coloring.");
                return false;
            }
            bipConflictReported_ = true;
            conflictU_ = ref.conflictFrom;
            conflictV_ = ref.conflictTo;
            manualComplete_ = true;
            setStatus("Odd-cycle conflict confirmed! Click Finish.");
            syncManualSnapshot();
            return true;
        }
    }

    if (mission_ == 8 && actionId == 0) {
        // Verify bridges & articulation points
        int errs = 0;
        for (int e = 0; e < graph_.edgeCount(); ++e) {
            if (markedBridge_[e] != criticalRef_.bridge[e]) ++errs;
        }
        for (int v = 0; v < graph_.vertexCount(); ++v) {
            if (markedArtic_[v] != criticalRef_.articulation[v]) ++errs;
        }
        if (errs > 0) {
            recordError("Check disc/low rules: Bridge if low[v]>disc[u]; Cut vertex if low[v]>=disc[u].");
            return false;
        }
        manualComplete_ = true;
        setStatus("All bridges and articulation points verified! Click Finish.");
        syncManualSnapshot();
        return true;
    }

    if (mission_ == 9) {
        if (actionId == 0) { // Augment Flow
            if (pathLen_ < 2 || path_[pathLen_ - 1] != graph_.vertexCount() - 1) {
                recordError("Complete the augmenting path to Airfield first.");
                return false;
            }
            for (int i = 0; i + 1 < pathLen_; ++i) {
                int u = path_[i], v = path_[i + 1];
                residual_[u][v] -= pathBottleneck_;
                residual_[v][u] += pathBottleneck_;
            }
            totalFlow_ += pathBottleneck_;
            path_[0] = 0;
            pathLen_ = 1;
            pathBottleneck_ = Infinity;
            setStatus("Flow augmented! Build another path or Confirm Max-Flow.");
            syncManualSnapshot();
            return true;
        }
        if (actionId == 1) { // Clear Path
            path_[0] = 0;
            pathLen_ = 1;
            pathBottleneck_ = Infinity;
            setStatus("Path cleared. Start from Vault (0).");
            syncManualSnapshot();
            return true;
        }
        if (actionId == 2) { // Confirm Max-Flow
            FlowResult ref = edmondsKarp(graph_, 0, graph_.vertexCount() - 1);
            if (totalFlow_ < ref.totalFlow) {
                recordError("An augmenting path still exists in the residual network!");
                return false;
            }
            flowDone_ = true;
            manualComplete_ = true;
            setStatus("Max-Flow = Min-Cut confirmed! Click Finish to validate.");
            syncManualSnapshot();
            return true;
        }
    }

    return false;
}

const char* MissionController::requestHint() noexcept {
    if (hintLevel_ < 3) ++hintLevel_;
    score_.recordHintUsed(hintLevel_);

    switch (mission_) {
        case 0:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Compare O(V^2) Matrix vs O(V+E) List.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Undirected degree sum equals 2*E.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Visit Matrix, Adj List, Edge List tabs, then answer Quiz.");
            break;
        case 1:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: BFS explores level-by-level (Queue); DFS goes deep (Stack).");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Visit all unvisited neighbors of the gold vertex.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click an unvisited neighbor of the gold vertex (or Backtrack in DFS).");
            break;
        case 2:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Dijkstra greedily settles the closest unsettled vertex.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Relax u->v if d[u] + w(u,v) < d[v].");
            else {
                int best = -1, bestD = Infinity;
                for (int v = 0; v < graph_.vertexCount(); ++v)
                    if (!visited_[v] && dist_[v] < bestD) { bestD = dist_[v]; best = v; }
                if (phase_ == 0 && best >= 0)
                    std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click unsettled vertex '%s' (d=%d).",
                                  graph_.vertex(best)->label, bestD);
                else
                    std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click an unvisited neighbor of '%s'.",
                                  currentVertex_ >= 0 ? graph_.vertex(currentVertex_)->label : "Vault");
            }
            break;
        case 3:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Bellman-Ford relaxes all edges up to V-1 passes.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: A V-th pass relaxation detects a reachable negative cycle.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click 'Run Pass' until V-1 passes finish, then 'Check Neg Cycle'.");
            break;
        case 4:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Kruskal sorts edges and avoids cycles using Union-Find.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: If both endpoints have the same root ID, Reject.");
            else if (kruskalIdx_ < graph_.edgeCount()) {
                const Edge* e = graph_.edge(sortedEdges_[kruskalIdx_]);
                bool cyc = ufFind(ufParent_, e->from) == ufFind(ufParent_, e->to);
                std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click %s for edge %s-%s.",
                              cyc ? "Reject" : "Accept", graph_.vertex(e->from)->label, graph_.vertex(e->to)->label);
            }
            break;
        case 5:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Prim grows one tree by picking the cheapest crossing edge.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Look at blue edges between green MST and grey vertices.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click the blue crossing edge with the smallest weight.");
            break;
        case 6:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Kahn's schedules vertices whose prerequisites are 0.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Removing a vertex decrements its neighbors' indegrees.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click any unscheduled vertex with indegree 0 (or Report Cycle).");
            break;
        case 7:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Adjacent vertices must have opposite groups (A vs B).");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: An odd cycle makes 2-coloring impossible.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Toggle Group A/B to differ from neighbor, then click vertex.");
            break;
        case 8:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Bridges have low[v] > disc[u]; Cut vertices have low[v] >= disc[u].");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: Look at edges/vertices connecting the two loops.");
            else {
                int b = -1, ap = -1;
                for (int e = 0; e < graph_.edgeCount(); ++e) if (criticalRef_.bridge[e] && !markedBridge_[e]) { b = e; break; }
                for (int v = 0; v < graph_.vertexCount(); ++v) if (criticalRef_.articulation[v] && !markedArtic_[v]) { ap = v; break; }
                if (b >= 0) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Mark bridge %s-%s.",
                                          graph_.vertex(graph_.edge(b)->from)->label,
                                          graph_.vertex(graph_.edge(b)->to)->label);
                else if (ap >= 0) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Mark articulation point %s.",
                                                graph_.vertex(ap)->label);
                else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click 'Verify Weak Points'.");
            }
            break;
        case 9:
            if (hintLevel_ == 1) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 1: Edmonds-Karp finds augmenting paths in the residual graph.");
            else if (hintLevel_ == 2) std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 2: You can use reverse residual edges to reroute flow.");
            else std::snprintf(hintMsg_, sizeof(hintMsg_), "Hint 3: Click vertices from Vault to Airfield, then Augment Flow.");
            break;
        default: break;
    }
    return hintMsg_;
}

bool MissionController::canFinish() const noexcept {
    if (mode_ == PlayMode::Automated) return autoStep_ >= trace_.count;
    return manualComplete_;
}

Validation MissionController::finishAndValidate(int& outStars) noexcept {
    Validation v{};
    int achievedCost = 0;

    if (mode_ == PlayMode::Automated) {
        switch (mission_) {
            case 0: v = validateRepresentation(graph_); break;
            case 1: {
                TraversalResult b = breadthFirst(graph_, 0);
                v = validateTraversal(graph_, 0, b, true);
                break;
            }
            case 2: {
                auto r = dijkstra(graph_, 0);
                achievedCost = r.distance[graph_.vertexCount() - 1];
                v = validateShortestPath(graph_, 0, graph_.vertexCount() - 1, r);
                break;
            }
            case 3: v = validateBellmanFord(graph_, 0, bellmanFord(graph_, 0)); break;
            case 4: v = validateMst(graph_, kruskal(graph_)); break;
            case 5: v = validateMst(graph_, prim(graph_, 0)); break;
            case 6: {
                auto r = topologicalSort(graph_);
                v = validateTopological(graph_, r);
                if (!r.acyclic && variant_ == 1) {
                    v.valid = true;
                    std::snprintf(v.message, sizeof(v.message),
                                  "Cycle correctly detected; topological ordering is impossible.");
                }
                break;
            }
            case 7: {
                auto r = testBipartite(graph_);
                v = validateBipartite(graph_, r);
                if (!r.bipartite && variant_ == 1) {
                    v.valid = true;
                    std::snprintf(v.message, sizeof(v.message), "Odd-cycle conflict independently confirmed.");
                }
                break;
            }
            case 8: v = validateCritical(graph_, findCritical(graph_)); break;
            case 9: v = validateFlow(graph_, 0, graph_.vertexCount() - 1, edmondsKarp(graph_, 0, graph_.vertexCount() - 1)); break;
            default: break;
        }
        outStars = score_.calculateStars(v.valid, achievedCost);
        return v;
    }

    // Manual Mode validation
    switch (mission_) {
        case 0: v = validateRepresentation(graph_); break;
        case 1: {
            TraversalResult tr{};
            tr.count = orderCount_;
            for (int i = 0; i < orderCount_; ++i) tr.order[i] = order_[i];
            for (int i = 0; i < MaxVertices; ++i) tr.parent[i] = parent_[i];
            v = validateTraversal(graph_, orderCount_ > 0 ? order_[0] : 0, tr, false);
            break;
        }
        case 2: {
            ShortestPathResult sp{};
            sp.validInput = true;
            for (int i = 0; i < MaxVertices; ++i) {
                sp.distance[i] = dist_[i];
                sp.predecessor[i] = parent_[i];
            }
            achievedCost = dist_[graph_.vertexCount() - 1];
            v = validateShortestPath(graph_, 0, graph_.vertexCount() - 1, sp);
            break;
        }
        case 3: {
            ShortestPathResult sp{};
            sp.negativeCycle = bfNegCycleReported_;
            for (int i = 0; i < MaxVertices; ++i) {
                sp.distance[i] = dist_[i];
                sp.predecessor[i] = parent_[i];
            }
            v = validateBellmanFord(graph_, 0, sp);
            break;
        }
        case 4:
        case 5: {
            MstResult mst{};
            mst.count = mstCount_;
            mst.totalWeight = mstWeight_;
            mst.connected = (mstCount_ == graph_.vertexCount() - 1);
            for (int i = 0; i < mstCount_; ++i) mst.edgeIds[i] = mstEdges_[i];
            v = validateMst(graph_, mst);
            break;
        }
        case 6: {
            TopologicalResult tr{};
            tr.count = orderCount_;
            tr.acyclic = !topoCycleReported_ && (orderCount_ == graph_.vertexCount());
            for (int i = 0; i < orderCount_; ++i) tr.order[i] = order_[i];
            v = validateTopological(graph_, tr);
            if (topoCycleReported_ && !topologicalSort(graph_).acyclic) {
                v.valid = true;
                std::snprintf(v.message, sizeof(v.message), "Directed cycle independently confirmed.");
            }
            break;
        }
        case 7: {
            BipartiteResult br{};
            br.bipartite = !bipConflictReported_;
            br.conflictFrom = conflictU_;
            br.conflictTo = conflictV_;
            for (int i = 0; i < MaxVertices; ++i) br.color[i] = color_[i];
            v = validateBipartite(graph_, br);
            if (bipConflictReported_ && !testBipartite(graph_).bipartite) {
                v.valid = true;
                std::snprintf(v.message, sizeof(v.message), "Odd-cycle conflict independently confirmed.");
            }
            break;
        }
        case 8: {
            CriticalResult cr = criticalRef_;
            for (int e = 0; e < graph_.edgeCount(); ++e) cr.bridge[e] = markedBridge_[e];
            for (int i = 0; i < graph_.vertexCount(); ++i) cr.articulation[i] = markedArtic_[i];
            v = validateCritical(graph_, cr);
            break;
        }
        case 9: {
            FlowResult ref = edmondsKarp(graph_, 0, graph_.vertexCount() - 1);
            v.valid = (totalFlow_ == ref.totalFlow) && validateFlow(graph_, 0, graph_.vertexCount() - 1, ref).valid;
            std::snprintf(v.message, sizeof(v.message),
                          v.valid ? "Manual augmenting paths achieved Max-Flow = Min-Cut!"
                                  : "Flow does not match maximum flow.");
            break;
        }
        default: break;
    }

    outStars = score_.calculateStars(v.valid, achievedCost);
    return v;
}

const char* MissionController::actionLabel(int slot) const noexcept {
    if (mode_ != PlayMode::Manual) return "";
    switch (mission_) {
        case 0:
            if (slot == 0) return "Matrix";
            if (slot == 1) return "Adj List";
            if (slot == 2) return "Edge List";
            if (slot == 3) return "Quiz";
            break;
        case 1:
            if (slot == 0 && phase_ == 1) return "Backtrack";
            break;
        case 3:
            if (slot == 0) return "Run Pass";
            if (slot == 1) return "Check Neg Cycle";
            break;
        case 4:
            if (slot == 0) return "Accept Edge";
            if (slot == 1) return "Reject Edge";
            break;
        case 6:
            if (slot == 0) return "Report Cycle";
            break;
        case 7:
            if (slot == 0) return selectedColor_ == 0 ? "Group: A" : "Group: B";
            if (slot == 1) return "Report Odd Cycle";
            break;
        case 8:
            if (slot == 0) return "Verify Weak Points";
            break;
        case 9:
            if (slot == 0) return "Augment Flow";
            if (slot == 1) return "Clear Path";
            if (slot == 2) return "Confirm Max-Flow";
            break;
        default: break;
    }
    return "";
}

bool MissionController::actionEnabled(int slot) const noexcept {
    return actionLabel(slot)[0] != '\0';
}

const char* MissionController::quizQuestion() const noexcept {
    const char* qs[4] = {
        "Q1: What is the degree of Vault (vertex 0) in this map?",
        "Q2: What is the space complexity of an Adjacency Matrix?",
        "Q3: Which representation is best for sparse city road networks?",
        "Q4: Which algorithm directly iterates over an Edge List?"
    };
    return (quizIdx_ >= 0 && quizIdx_ < 4) ? qs[quizIdx_] : "All quiz questions answered!";
}

const char* MissionController::quizOption(int opt) const noexcept {
    const char* opts[4][4] = {
        {"2", "3", "4", "1"},
        {"O(V + E)", "O(V^2)", "O(E)", "O(V log V)"},
        {"Adjacency Matrix", "Incidence Matrix", "Adjacency List", "Dense Table"},
        {"Dijkstra", "Kruskal", "BFS", "Prim"}
    };
    if (quizIdx_ < 0 || quizIdx_ >= 4 || opt < 0 || opt >= 4) return "";
    return opts[quizIdx_][opt];
}

} // namespace vault
