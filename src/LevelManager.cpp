#include "vault/LevelManager.hpp"

#include <cmath>
#include <cstdio>

namespace vault {
namespace {

const MissionInfo missions[10] = {
    {"1.1", "Map the City", "Graph Representations (Matrix / List / Edge List)", "Act 1: Understanding the City",
     "Space: O(V^2) / O(V+E) / O(E)", "Standard Map", "Dense Hub"},
    {"1.2", "Scout the Districts", "BFS, DFS, Components & Cycle Detection", "Act 1: Understanding the City",
     "Time: O(V + E)", "Connected City", "2 Components"},
    {"2.1", "Fastest Escape", "Dijkstra's Shortest Path (Min-Heap)", "Act 2: Finding the Fastest Escape",
     "Time: O((V + E) log V)", "City Routes", "Multi-Path"},
    {"2.2", "Toll Trap", "Bellman-Ford & Reachable Negative Cycles", "Act 2: Finding the Fastest Escape",
     "Time: O(VE)", "Negative Tolls (Valid)", "Reachable Neg-Cycle"},
    {"3.1", "Build the Tunnel", "Kruskal's MST (Sort + Union-Find)", "Act 3: Building the Escape Network",
     "Time: O(E log E)", "Tunnel Network", "Equal-Weight Ties"},
    {"3.2", "Power the District", "Prim's MST (Min-Heap)", "Act 3: Building the Escape Network",
     "Time: O(E log V)", "Power Grid", "Equal-Weight Ties"},
    {"4.1", "Schedule the Heist", "Kahn's Topological Sort", "Act 4: Organizing the Crew",
     "Time: O(V + E)", "Valid DAG", "Cyclic Graph"},
    {"4.2", "Crew Assignment", "Bipartite Graph Testing (BFS 2-Color)", "Act 4: Organizing the Crew",
     "Time: O(V + E)", "Bipartite Crew", "Odd-Cycle Conflict"},
    {"5.1", "Find the Weak Point", "Bridges & Articulation Points (Low-Link DFS)", "Act 5: The Final Escape",
     "Time: O(V + E)", "Bridge & Cut Grid", "Biconnected"},
    {"5.2", "Escape Capacity", "Edmonds-Karp Max-Flow / Min-Cut", "Act 5: The Final Escape",
     "Time: O(V E^2)", "Reroute Network", "Bottleneck Grid"}
};

const char* districtNames[20] = {
    "Vault", "Market", "Old Town", "Harbor", "Tower",
    "Junction", "Depot", "Subway", "Bridge", "Plaza",
    "Alley", "Foundry", "Station", "Canal", "Overpass",
    "Warehouse", "Gate", "Tunnel", "Runway", "Airfield"
};

void addStandardUndirected(Graph& g, int n, int scale) noexcept {
    // Clean 2-row or 3-row layout in normalized [0.1..0.9] x [0.15..0.85]
    const int cols = n <= 6 ? 3 : (n <= 12 ? 4 : 5);
    const int rows = (n + cols - 1) / cols;
    for (int i = 0; i < n; ++i) {
        int r = i / cols;
        int c = i % cols;
        float x = cols == 1 ? 0.5f : 0.12f + (0.76f * static_cast<float>(c)) / static_cast<float>(cols - 1);
        float y = rows == 1 ? 0.5f : 0.18f + (0.64f * static_cast<float>(r)) / static_cast<float>(rows - 1);
        // Slight stagger on middle rows to avoid collinear overlap
        if (r % 2 == 1 && cols > 2) x += 0.03f;
        const char* label = (i == n - 1) ? "Airfield" : districtNames[i % 20];
        g.addVertex(label, x, y);
    }

    const int baseEdges[][3] = {
        {0, 1, 4}, {0, 2, 2}, {1, 2, 1}, {1, 3, 5}, {2, 3, 8},
        {2, 4, 7}, {3, 4, 2}, {3, 5, 6}, {4, 5, 3}, {4, 6, 7},
        {5, 6, 1}, {5, 7, 5}, {6, 7, 3}
    };
    for (const auto& e : baseEdges) {
        if (e[0] < n && e[1] < n) {
            g.addEdge(e[0], e[1], e[2] * scale);
        }
    }
    // Deterministically connect vertices >= 8 if Practice Lab increases size
    for (int i = 8; i < n; ++i) {
        int prev = i - 1;
        int jump = i - cols >= 0 ? i - cols : i - 2;
        g.addEdge(prev, i, ((i * 3) % 7 + 1) * scale);
        if (jump >= 0 && jump != prev && !g.hasEdge(jump, i)) {
            g.addEdge(jump, i, ((i * 5) % 9 + 2) * scale);
        }
    }
}

} // namespace

const MissionInfo& LevelManager::info(int i) noexcept {
    return missions[i >= 0 && i < MissionCount ? i : 0];
}

Graph LevelManager::createGraph(int m, int requested, int weightScale, int variant) noexcept {
    const int scale = weightScale < 1 ? 1 : (weightScale > 5 ? 5 : weightScale);
    const int n = requested < 1 ? 8 : (requested > MaxCampaignVertices ? MaxCampaignVertices : requested);

    // Mission 1.1: Small 5-vertex graph for representation workshop
    if (m == 0) {
        Graph g(false);
        const float pos[5][2] = {{0.18f, 0.28f}, {0.50f, 0.18f}, {0.82f, 0.30f}, {0.30f, 0.74f}, {0.70f, 0.74f}};
        const char* names[5] = {"Vault", "Market", "Tower", "Subway", "Airfield"};
        for (int i = 0; i < 5; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
        g.addEdge(0, 1, 3 * scale);
        g.addEdge(0, 3, 2 * scale);
        g.addEdge(1, 2, 4 * scale);
        g.addEdge(1, 3, 5 * scale);
        g.addEdge(2, 4, 2 * scale);
        if (variant == 1) {
            g.addEdge(1, 4, 6 * scale);
            g.addEdge(3, 4, 3 * scale);
        } else {
            g.addEdge(3, 4, 4 * scale);
        }
        return g;
    }

    // Mission 1.2: Scout the Districts (BFS / DFS / Components / Cycles)
    if (m == 1) {
        Graph g(false);
        if (variant == 1) {
            const int cnt = requested > 0 ? n : 8;
            const char* names[8] = {"Vault", "Market", "Old Town", "Harbor", "Tower", "Junction", "Depot", "Airfield"};
            for (int i = 0; i < cnt; ++i) {
                float x = 0.14f + 0.24f * static_cast<float>(i % 4);
                float y = 0.25f + 0.45f * static_cast<float>(i / 4);
                g.addVertex(i == cnt - 1 ? "Airfield" : names[i % 8], x, y);
            }
            // Component 1: 0-1-2-3 with a cycle
            g.addEdge(0, 1, 1 * scale);
            g.addEdge(1, 2, 1 * scale);
            g.addEdge(2, 3, 1 * scale);
            g.addEdge(0, 2, 1 * scale);
            // Component 2: 4..cnt-1 (disconnected from 0..3)
            for (int i = 4; i + 1 < cnt; ++i) g.addEdge(i, i + 1, 1 * scale);
            return g;
        }
        addStandardUndirected(g, requested > 0 ? n : 8, scale);
        return g;
    }

    // Mission 2.1: Fastest Escape (Dijkstra - non-negative)
    if (m == 2) {
        Graph g(false);
        addStandardUndirected(g, requested > 0 ? n : 8, scale);
        return g;
    }

    // Mission 2.2: Toll Trap (Bellman-Ford - directed with negative edges)
    if (m == 3) {
        Graph g(true);
        if (variant == 1) {
            // Reachable negative cycle + unreachable negative cycle
            const char* names[6] = {"Vault", "Alley", "Market", "Tunnel", "Trap", "Airfield"};
            const float pos[6][2] = {{0.12f, 0.50f}, {0.34f, 0.22f}, {0.34f, 0.78f},
                                     {0.62f, 0.24f}, {0.62f, 0.78f}, {0.88f, 0.50f}};
            for (int i = 0; i < 6; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
            g.addEdge(0, 1, 4 * scale, 0, true);
            g.addEdge(1, 2, -2 * scale, 0, true);
            g.addEdge(2, 1, -1 * scale, 0, true); // reachable negative cycle: 1->2->1 = -3
            g.addEdge(1, 3, 5 * scale, 0, true);
            g.addEdge(3, 5, 2 * scale, 0, true);
            g.addEdge(4, 4, -2 * scale, 0, true); // unreachable negative self-loop
            return g;
        }
        const char* names[6] = {"Vault", "Alley", "Market", "Tunnel", "Depot", "Airfield"};
        const float pos[6][2] = {{0.12f, 0.50f}, {0.34f, 0.22f}, {0.34f, 0.78f},
                                 {0.60f, 0.22f}, {0.60f, 0.78f}, {0.88f, 0.50f}};
        for (int i = 0; i < 6; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
        g.addEdge(0, 1, 4 * scale, 0, true);
        g.addEdge(0, 2, 5 * scale, 0, true);
        g.addEdge(1, 2, -2 * scale, 0, true);
        g.addEdge(1, 3, 6 * scale, 0, true);
        g.addEdge(2, 4, 3 * scale, 0, true);
        g.addEdge(4, 3, -1 * scale, 0, true);
        g.addEdge(3, 5, 2 * scale, 0, true);
        g.addEdge(4, 5, 4 * scale, 0, true);
        return g;
    }

    // Mission 3.1 & 3.2: Kruskal & Prim MST
    if (m == 4 || m == 5) {
        Graph g(false);
        const int cnt = requested > 0 ? n : 8;
        addStandardUndirected(g, cnt, scale);
        if (variant == 1 && cnt >= 6) {
            // Add equal-weight tie edges
            g.addEdge(0, 3, 4 * scale);
            g.addEdge(2, 5, 3 * scale);
        }
        return g;
    }

    // Mission 4.1: Schedule the Heist (Kahn's Topological Sort)
    if (m == 6) {
        Graph g(true);
        const char* names[7] = {"Vault", "Switch", "Lookout", "Safehouse", "Garage", "Runway", "Airfield"};
        const float pos[7][2] = {{0.12f, 0.50f}, {0.32f, 0.22f}, {0.32f, 0.78f}, {0.54f, 0.22f},
                                 {0.54f, 0.78f}, {0.74f, 0.50f}, {0.90f, 0.50f}};
        for (int i = 0; i < 7; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
        g.addEdge(0, 1, 1, 0, true);
        g.addEdge(0, 2, 1, 0, true);
        g.addEdge(1, 3, 1, 0, true);
        g.addEdge(2, 3, 1, 0, true);
        g.addEdge(2, 4, 1, 0, true);
        g.addEdge(3, 5, 1, 0, true);
        g.addEdge(4, 5, 1, 0, true);
        g.addEdge(5, 6, 1, 0, true);
        if (variant == 1) {
            // Introduce directed cycle: 5 -> 2 -> 3 -> 5
            g.addEdge(5, 2, 1, 0, true);
        }
        return g;
    }

    // Mission 4.2: Crew Assignment (Bipartite BFS)
    if (m == 7) {
        Graph g(false);
        const char* names[8] = {"Vault", "Market", "Old Town", "Harbor", "Tower", "Junction", "Depot", "Airfield"};
        const float pos[8][2] = {{0.15f, 0.25f}, {0.38f, 0.20f}, {0.62f, 0.20f}, {0.85f, 0.25f},
                                 {0.15f, 0.75f}, {0.38f, 0.80f}, {0.62f, 0.80f}, {0.85f, 0.75f}};
        for (int i = 0; i < 8; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
        // Pure bipartite graph (even cycles only)
        g.addEdge(0, 1, 1);
        g.addEdge(1, 2, 1);
        g.addEdge(2, 3, 1);
        g.addEdge(0, 4, 1);
        g.addEdge(4, 5, 1);
        g.addEdge(5, 6, 1);
        g.addEdge(6, 7, 1);
        g.addEdge(3, 7, 1);
        g.addEdge(1, 5, 1);
        g.addEdge(2, 6, 1);
        if (variant == 1) {
            // Add odd-cycle chord: 0-4-5-0 (triangle)
            g.addEdge(0, 5, 1);
        }
        return g;
    }

    // Mission 5.1: Find the Weak Point (Bridges & Articulation Points)
    if (m == 8) {
        Graph g(false);
        const char* names[8] = {"Vault", "Market", "Old Town", "Harbor", "Tower", "Junction", "Depot", "Airfield"};
        const float pos[8][2] = {{0.14f, 0.50f}, {0.30f, 0.22f}, {0.30f, 0.78f}, {0.48f, 0.50f},
                                 {0.66f, 0.50f}, {0.84f, 0.22f}, {0.84f, 0.78f}, {0.92f, 0.50f}};
        for (int i = 0; i < 8; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
        // Left cycle: 0-1-3-2-0
        g.addEdge(0, 1, 1);
        g.addEdge(1, 3, 1);
        g.addEdge(3, 2, 1);
        g.addEdge(2, 0, 1);
        // Bridge: 3-4
        g.addEdge(3, 4, 1);
        // Right cycle: 4-5-7-6-4
        g.addEdge(4, 5, 1);
        g.addEdge(5, 7, 1);
        g.addEdge(7, 6, 1);
        g.addEdge(6, 4, 1);
        if (variant == 1) {
            // Make biconnected by adding 1-5 and 2-6
            g.addEdge(1, 5, 1);
            g.addEdge(2, 6, 1);
        }
        return g;
    }

    // Mission 5.2: Escape Capacity (Edmonds-Karp Max-Flow)
    Graph g(true);
    const char* names[6] = {"Vault", "Market", "Tunnel", "Bridge", "Depot", "Airfield"};
    const float pos[6][2] = {{0.12f, 0.50f}, {0.38f, 0.22f}, {0.38f, 0.78f},
                             {0.64f, 0.22f}, {0.64f, 0.78f}, {0.88f, 0.50f}};
    for (int i = 0; i < 6; ++i) g.addVertex(names[i], pos[i][0], pos[i][1]);
    if (variant == 1) {
        g.addEdge(0, 1, 1, 8 * scale, true);
        g.addEdge(0, 2, 1, 6 * scale, true);
        g.addEdge(1, 2, 1, 3 * scale, true);
        g.addEdge(1, 3, 1, 5 * scale, true);
        g.addEdge(2, 4, 1, 7 * scale, true);
        g.addEdge(3, 5, 1, 6 * scale, true);
        g.addEdge(4, 3, 1, 4 * scale, true);
        g.addEdge(4, 5, 1, 6 * scale, true);
    } else {
        // Classic augmenting + reverse residual reroute network (max flow = 15)
        g.addEdge(0, 1, 1, 10 * scale, true);
        g.addEdge(0, 2, 1, 8 * scale, true);
        g.addEdge(1, 2, 1, 2 * scale, true);
        g.addEdge(1, 3, 1, 5 * scale, true);
        g.addEdge(2, 4, 1, 10 * scale, true);
        g.addEdge(3, 5, 1, 7 * scale, true);
        g.addEdge(4, 3, 1, 4 * scale, true);
        g.addEdge(4, 5, 1, 10 * scale, true);
    }
    return g;
}

} // namespace vault
