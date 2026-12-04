# Vault Heist: The Escape Network

A native C++17 / SFML 3.0 educational desktop game for **Design and Analysis of Algorithms (DAA)** that teaches graph representations and ten core graph algorithms through interactive Manual Mode gameplay and step-by-step Automated Mode visualization.

---

## 1. Project Overview & Game Concept

A thief has escaped from a high-security vault, triggering an alarm across the city. The player must navigate a city network—represented as a graph where **vertices** are districts, **edges** are roads/tunnels, **weights** are travel costs, **directed edges** are one-way streets, and **capacities** are maximum route flows—from the **Vault** to the **Airfield** across **5 Acts and 10 Missions**.

---

## 2. Technology Stack & Constraints

| Component | Requirement |
|---|---|
| Language | C++17 |
| Graphics / Window / Audio | SFML 3.0 (`Graphics`, `Window`, `Audio`, `System`, `Main`) |
| Build System | CMake (>= 3.24) |
| IDE | Visual Studio (2022 / 2026) |
| Platform | Windows Desktop (native executable) |

**STL Container & Algorithm Policy:**
- No prohibited STL containers (`std::vector`, `std::queue`, `std::stack`, `std::map`, `std::unordered_map`, `std::set`, `std::unordered_set`, `std::priority_queue`, `std::array`) or STL algorithms (`std::sort`, `std::min_element`, `std::max_element`) are used anywhere in `include/`, `src/`, or `tests/`.
- All queues, stacks, binary min-heaps, Union-Find (with path compression and union by size), merge sort / insertion sort, and adjacency-list structures are implemented manually.
- Hybrid memory management: fixed-capacity arrays for bounded campaign/practice graphs (`MaxVertices = 64`, `MaxEdges = 256`, campaign max 20) and explicit `new[]` / `delete[]` ownership in `Trace` and `AudioManager`.

---

## 3. SFML 3.0 Setup

1. Install the official **SFML 3.0.0** Windows SDK matching your Visual Studio architecture (`x64`) and toolset (e.g., `C:\SFML-3.0.0`).
2. Ensure `SFML_DIR` points to `<SFML_ROOT>/lib/cmake/SFML` when configuring CMake.
3. No external fonts or audio assets are required to run: the UI uses Windows `segoeui.ttf` / `arial.ttf` with graceful fallback, and `AudioManager` synthesizes sound effects in memory.

---

## 4. CMake & Visual Studio Build Instructions

From PowerShell (or Visual Studio Developer PowerShell):

```powershell
cmake -S . -B build -A x64 -DSFML_DIR="C:/SFML-3.0.0/lib/cmake/SFML"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Visual Studio IDE
- **Option A (Generated Solution):** Open `build/VaultHeistEscapeNetwork.sln` in Visual Studio, set `vault_heist` as the Startup Project, and press `F5` / `Ctrl+F5`.
- **Option B (Open Folder):** Use **File → Open → Folder** on the repository root and select the `vault_heist.exe` startup target.

---

## 5. How to Run & Game Controls

Run `build/Release/vault_heist.exe` (or `build/Debug/vault_heist.exe`).

- **Title Screen:** Play, Settings, Theme Toggle (Light/Dark), Exit.
- **Main Menu:** Campaign Mode, Practice Lab, Settings, Interactive Tutorial, Exit.
- **Practice Lab:** All 10 missions unlocked; adjust vertex count (`4–20`), weight scale (`1–5`), graph template (`Template A/B`), and starting mode (`Manual` / `Auto`). Practice never overwrites campaign saves.
- **Mission Screen (Manual Mode):** Click vertices/edges to make algorithm decisions, use mission action buttons (`Accept/Reject`, `Run Pass`, `Check Neg Cycle`, `Group A/B`, `Augment Flow`, etc.), `Restart`, `Hint` (3 progressive levels), and `Finish`.
- **Mission Screen (Automated Mode):**
  - `Run / Pause` (or `Space`): Toggle automatic step playback.
  - `Step` (or `Right Arrow`): Advance one logical algorithm step.
  - `Restart` (or `R`): Reset execution trace.
  - `Speed`: Cycle `0.5x`, `1x`, `2x`.
- **Navigation:** `Escape` returns to the previous menu (or exits on Title). Window is freely resizable (`1366x768` default).

---

## 6. Ten Missions

| Act | Mission | Algorithm / Topic | Complexity |
|---|---|---|---|
| Act 1: Understanding the City | **1.1 Map the City** | Adjacency Matrix, Adjacency List, Edge List + Quiz | Space: O(V²), O(V+E), O(E) |
| Act 1: Understanding the City | **1.2 Scout the Districts** | BFS, DFS, Connected Components, Undirected Cycles | O(V + E) |
| Act 2: Finding the Fastest Escape | **2.1 Fastest Escape** | Dijkstra's Shortest Path (Binary Min-Heap) | O((V + E) log V) |
| Act 2: Finding the Fastest Escape | **2.2 Toll Trap** | Bellman-Ford & Reachable Negative-Cycle Detection | O(VE) |
| Act 3: Building the Escape Network | **3.1 Build the Tunnel** | Kruskal's MST (Merge Sort + Union-Find) | O(E log E) |
| Act 3: Building the Escape Network | **3.2 Power the District** | Prim's MST (Binary Min-Heap) | O(E log V) |
| Act 4: Organizing the Crew | **4.1 Schedule the Heist** | Kahn's Topological Sort (DAG & Cycle Detection) | O(V + E) |
| Act 4: Organizing the Crew | **4.2 Crew Assignment** | Bipartite Graph Testing (BFS 2-Coloring & Odd Cycles) | O(V + E) |
| Act 5: The Final Escape | **5.1 Find the Weak Point** | Bridges & Articulation Points (Low-Link DFS) | O(V + E) |
| Act 5: The Final Escape | **5.2 Escape Capacity** | Edmonds-Karp Max-Flow & Min-Cut | O(VE²) |

---

## 7. Project Structure & Architecture

```text
├── CMakeLists.txt
├── include/vault/
│   ├── Graph.hpp              # Vertex, Edge, Arc, adjacency-list Graph
│   ├── GraphAlgorithms.hpp    # 10 algorithms + Trace & StepSnapshot
│   ├── Validator.hpp          # Independent correctness verification
│   ├── LevelManager.hpp       # Deterministic 5-act / 10-mission templates
│   ├── ScoreManager.hpp       # Route heat, mistake penalties, 0-3 stars, hints
│   ├── SaveManager.hpp        # Versioned text save/load with corruption recovery
│   ├── MissionController.hpp  # Manual & Automated mission state machine
│   ├── Theme.hpp              # Light & Dark color palettes
│   ├── AudioManager.hpp       # Synthesized SFML 3.0 sound effects
│   ├── Renderer.hpp           # Scaled graph rendering, hit-testing, workshop UI
│   ├── StatePanel.hpp         # Right-hand data structure & step readout
│   └── Game.hpp               # SFML 3.0 window, screens, input loop
├── src/                       # Implementations (vault_core has zero SFML deps)
├── tests/AlgorithmTests.cpp   # Independent unit & integration test suite
└── docs/                      # Test reports, mission checklist, report outline
```

---

## 8. Testing

Run the automated test suite (`vault_tests`) via CTest:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

See `docs/ALGORITHM_TEST_REPORT.md`, `docs/VALIDATION_TEST_REPORT.md`, `docs/MISSION_CHECKLIST.md`, and `docs/REPORT_OUTLINE.md` for full verification details.

---

## 9. Known Limitations

- The graph core caps vertices at `64` and edges at `256` (with campaign/practice templates up to `20` vertices) to keep visual layouts legible without overlapping labels.
- Sound effects are synthesized PCM tones rather than recorded multi-track audio files.
