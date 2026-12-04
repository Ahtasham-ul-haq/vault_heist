#pragma once

#include "vault/Graph.hpp"
#include "vault/GraphAlgorithms.hpp"
#include "vault/LevelManager.hpp"
#include "vault/ScoreManager.hpp"
#include "vault/Validator.hpp"

namespace vault {

enum class PlayMode {
    Manual,
    Automated
};

class MissionController {
public:
    void init(int missionIndex, PlayMode mode, int size = 8, int weightScale = 1, int variant = 0) noexcept;
    void setMode(PlayMode mode) noexcept;
    void restart() noexcept;

    int missionIndex() const noexcept { return mission_; }
    PlayMode mode() const noexcept { return mode_; }
    int variant() const noexcept { return variant_; }
    const Graph& graph() const noexcept { return graph_; }
    const ScoreManager& score() const noexcept { return score_; }
    const Trace& trace() const noexcept { return trace_; }

    // Automated mode controls
    int autoStep() const noexcept { return autoStep_; }
    bool stepForward() noexcept;
    bool stepBackward() noexcept;
    bool isAutoFinished() const noexcept { return autoStep_ >= trace_.count; }

    // Manual mode interactions
    bool onVertexClick(int vertexId) noexcept;
    bool onEdgeClick(int edgeId) noexcept;
    bool onAction(int actionId) noexcept; // Mission-specific action buttons (0, 1, 2, 3...)

    // Hints
    const char* requestHint() noexcept;
    int currentHintLevel() const noexcept { return hintLevel_; }

    // Completion & validation
    bool isManualComplete() const noexcept { return manualComplete_; }
    bool canFinish() const noexcept;
    Validation finishAndValidate(int& outStars) noexcept;

    // Current visual state for Renderer & StatePanel
    const StepSnapshot& currentSnapshot() const noexcept;
    const char* statusMessage() const noexcept { return statusMsg_; }
    const char* actionLabel(int slot) const noexcept; // Up to 4 mode-specific buttons (slots 0..3)
    bool actionEnabled(int slot) const noexcept;

    // Mission 1.1 workshop & quiz helpers
    int repTab() const noexcept { return repTab_; }
    int quizIndex() const noexcept { return quizIdx_; }
    bool quizDone() const noexcept { return quizIdx_ >= 4; }
    const char* quizQuestion() const noexcept;
    const char* quizOption(int opt) const noexcept;

    // Mission 5.2 augmenting path helpers
    int pathLength() const noexcept { return pathLen_; }
    int pathVertex(int idx) const noexcept { return (idx >= 0 && idx < pathLen_) ? path_[idx] : -1; }
    int currentBottleneck() const noexcept { return pathBottleneck_; }

private:
    int mission_ = 0;
    PlayMode mode_ = PlayMode::Manual;
    int size_ = 8;
    int weightScale_ = 1;
    int variant_ = 0;

    Graph graph_{false};
    ScoreManager score_{};
    Trace trace_{};
    int autoStep_ = 0;

    StepSnapshot manualSnap_{};
    bool manualComplete_ = false;
    int hintLevel_ = 0;
    char hintMsg_[160]{};
    char statusMsg_[160]{};

    // Shared manual state
    int currentVertex_ = -1;
    int queue_[MaxVertices]{};
    int qHead_ = 0;
    int qTail_ = 0;
    int stack_[MaxVertices]{};
    int stackTop_ = 0;
    bool visited_[MaxVertices]{};
    int order_[MaxVertices]{};
    int orderCount_ = 0;
    int parent_[MaxVertices]{};
    int phase_ = 0; // Mission 1.2: 0=BFS, 1=DFS; Mission 2.1: 0=pick min, 1=relax; Mission 2.2: pass

    // Dijkstra / Bellman-Ford manual state
    int dist_[MaxVertices]{};
    bool edgeChecked_[MaxEdges]{};
    int bfPass_ = 1;
    bool bfChanged_ = false;
    bool bfNegCycleReported_ = false;
    ShortestPathResult referenceSp_{};

    // Kruskal manual state
    int sortedEdges_[MaxEdges]{};
    int kruskalIdx_ = 0;
    int ufParent_[MaxVertices]{};
    int ufSize_[MaxVertices]{};
    int mstEdges_[MaxVertices]{};
    int mstCount_ = 0;
    int mstWeight_ = 0;

    // Prim manual state
    bool inMst_[MaxVertices]{};

    // Topological sort manual state
    int indegree_[MaxVertices]{};
    bool topoCycleReported_ = false;

    // Bipartite manual state
    int color_[MaxVertices]{};
    int selectedColor_ = 0;
    bool bipConflictReported_ = false;
    int conflictU_ = -1;
    int conflictV_ = -1;

    // Bridges & Articulation points manual state
    CriticalResult criticalRef_{};
    bool markedBridge_[MaxEdges]{};
    bool markedArtic_[MaxVertices]{};

    // Edmonds-Karp manual state
    int residual_[MaxVertices][MaxVertices]{};
    int path_[MaxVertices]{};
    int pathLen_ = 0;
    int pathBottleneck_ = 0;
    int totalFlow_ = 0;
    bool flowDone_ = false;

    // Mission 1.1 workshop & quiz state
    int repTab_ = 0; // 0=Matrix, 1=AdjList, 2=EdgeList, 3=Quiz
    bool tabVisited_[3]{};
    int quizIdx_ = 0;

    void setStatus(const char* msg) noexcept;
    void buildAutomatedTrace() noexcept;
    void initManualState() noexcept;
    void syncManualSnapshot() noexcept;
    void recordError(const char* msg) noexcept;
};

} // namespace vault
