#pragma once

#include "vault/GraphAlgorithms.hpp"

namespace vault {

struct Validation {
    bool valid = false;
    char message[160]{};
};

Validation validateRepresentation(const Graph&) noexcept;
Validation validateTraversal(const Graph&, int start, const TraversalResult&, bool isBfs) noexcept;
Validation validateShortestPath(const Graph&, int source, int destination, const ShortestPathResult&) noexcept;
Validation validateMst(const Graph&, const MstResult&) noexcept;
Validation validateTopological(const Graph&, const TopologicalResult&) noexcept;
Validation validateBipartite(const Graph&, const BipartiteResult&) noexcept;
Validation validateBellmanFord(const Graph&, int source, const ShortestPathResult&) noexcept;
Validation validateCritical(const Graph&, const CriticalResult&) noexcept;
Validation validateFlow(const Graph&, int source, int sink, const FlowResult&) noexcept;

} // namespace vault
