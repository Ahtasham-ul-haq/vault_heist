#include "vault/StatePanel.hpp"

#include <cstdio>

namespace vault {
namespace {

void drawText(sf::RenderWindow& window, const sf::Font* font, const char* str, float x, float y, unsigned size,
              sf::Color color) noexcept {
    if (!font || !str || !str[0]) return;
    sf::Text text(*font, str, size);
    text.setFillColor(color);
    text.setPosition({x, y});
    window.draw(text);
}

void drawWrapped(sf::RenderWindow& window, const sf::Font* font, const char* str, float x, float y, float maxWidth,
                 unsigned size, sf::Color color) noexcept {
    if (!font || !str || !str[0]) return;
    char buf[256]{};
    int bi = 0;
    int lastSpace = -1;
    float lineY = y;
    for (int i = 0; str[i] != '\0' && bi < 250; ++i) {
        buf[bi++] = str[i];
        buf[bi] = '\0';
        if (str[i] == ' ') lastSpace = bi - 1;
        sf::Text measure(*font, buf, size);
        if (measure.getLocalBounds().size.x > maxWidth && lastSpace > 0) {
            buf[lastSpace] = '\0';
            drawText(window, font, buf, x, lineY, size, color);
            lineY += static_cast<float>(size) + 4.0f;
            int rem = 0;
            for (int k = lastSpace + 1; k < bi; ++k) buf[rem++] = buf[k];
            bi = rem;
            buf[bi] = '\0';
            lastSpace = -1;
        }
    }
    if (bi > 0) drawText(window, font, buf, x, lineY, size, color);
}

} // namespace

void StatePanel::draw(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                      const sf::FloatRect& rect, const ThemeColors& theme, const char* hintText,
                      const char* validationText, bool autoRunning) noexcept {
    sf::RectangleShape bg(rect.size);
    bg.setPosition(rect.position);
    bg.setFillColor(theme.panel);
    bg.setOutlineThickness(1.0f);
    bg.setOutlineColor(theme.border);
    window.draw(bg);

    const float x = rect.position.x + 16.0f;
    const float w = rect.size.x - 32.0f;
    float y = rect.position.y + 14.0f;

    const MissionInfo& info = LevelManager::info(ctrl.missionIndex());
    const bool isAuto = ctrl.mode() == PlayMode::Automated;

    // Header & Mode badge
    drawText(window, font, isAuto ? "AUTOMATED EXECUTION" : "MANUAL INTERACTION", x, y, 14,
             isAuto ? theme.frontier : theme.current);
    y += 22.0f;
    drawText(window, font, info.complexity, x, y, 12, theme.muted);
    y += 22.0f;

    // Heat / Mistakes / Hints bar
    const ScoreManager& sc = ctrl.score();
    char statLine[96];
    if (sc.isRouteMission()) {
        std::snprintf(statLine, sizeof(statLine), "Heat: %d / %d   Mistakes: %d   Hints: %d", sc.heat(),
                      sc.heatCapacity(), sc.mistakes(), sc.hintsUsed());
    } else {
        std::snprintf(statLine, sizeof(statLine), "Mistakes: %d / %d   Hints: %d", sc.mistakes(), sc.maxMistakes(),
                      sc.hintsUsed());
    }
    drawText(window, font, statLine, x, y, 13, sc.budgetExhausted() ? theme.rejected : theme.ink);
    y += 24.0f;

    // Divider
    sf::RectangleShape div({w, 1.0f});
    div.setPosition({x, y});
    div.setFillColor(theme.border);
    window.draw(div);
    y += 10.0f;

    // Step / Status message
    if (isAuto) {
        char stepLine[64];
        std::snprintf(stepLine, sizeof(stepLine), "Step %d / %d   %s", ctrl.autoStep(), ctrl.trace().count,
                      autoRunning ? "[RUNNING]" : "[PAUSED]");
        drawText(window, font, stepLine, x, y, 13, theme.frontier);
        y += 20.0f;
        const char* note = (ctrl.autoStep() > 0 && ctrl.autoStep() <= ctrl.trace().count && ctrl.trace().steps)
                               ? ctrl.trace().steps[ctrl.autoStep() - 1].note
                               : "Press Run or Step to trace the algorithm.";
        drawWrapped(window, font, note, x, y, w, 13, theme.ink);
        y += 44.0f;
    } else {
        drawWrapped(window, font, ctrl.statusMessage(), x, y, w, 13, theme.ink);
        y += 46.0f;
    }

    // Algorithm Data Structure Readout
    sf::RectangleShape dsBox({w, rect.size.y * 0.44f});
    dsBox.setPosition({x, y});
    dsBox.setFillColor(theme.panelAlt);
    dsBox.setOutlineThickness(1.0f);
    dsBox.setOutlineColor(theme.border);
    window.draw(dsBox);

    float dy = y + 8.0f;
    const float dx = x + 10.0f;
    const Graph& g = ctrl.graph();
    const StepSnapshot& snap = ctrl.currentSnapshot();
    const int m = ctrl.missionIndex();

    if (m == 0) {
        drawText(window, font, "VERTEX DEGREES", dx, dy, 12, theme.frontier);
        dy += 18.0f;
        for (int v = 0; v < g.vertexCount() && v < 8; ++v) {
            char row[64];
            std::snprintf(row, sizeof(row), "%d %-9s deg = %d", v, g.vertex(v)->label, g.degree(v));
            drawText(window, font, row, dx, dy, 12, theme.ink);
            dy += 17.0f;
        }
    } else if (m == 1) {
        drawText(window, font, snap.metricA == 0 ? "BFS QUEUE / ORDER" : "DFS STACK / ORDER", dx, dy, 12,
                 theme.frontier);
        dy += 20.0f;
        char qStr[128] = "Active: [ ";
        int pos = 10;
        for (int i = 0; i < snap.containerCount && pos < 115; ++i) {
            pos += std::snprintf(qStr + pos, sizeof(qStr) - pos, "%d ", snap.container[i]);
        }
        std::snprintf(qStr + pos, sizeof(qStr) - pos, "]");
        drawWrapped(window, font, qStr, dx, dy, w - 20.0f, 12, theme.ink);
        dy += 34.0f;
        drawText(window, font, "PARENT POINTERS:", dx, dy, 11, theme.muted);
        dy += 16.0f;
        for (int v = 0; v < g.vertexCount() && v < 8; ++v) {
            char row[64];
            std::snprintf(row, sizeof(row), "%-9s <- %d", g.vertex(v)->label, snap.secondary[v]);
            drawText(window, font, row, dx, dy, 11, theme.ink);
            dy += 15.0f;
        }
    } else if (m == 2 || m == 3) {
        char hdr[48];
        if (m == 3)
            std::snprintf(hdr, sizeof(hdr), "DISTANCES & PREDECESSORS (Pass %d)", snap.metricA);
        else
            std::snprintf(hdr, sizeof(hdr), "DISTANCES & PREDECESSORS");
        drawText(window, font, hdr, dx, dy, 12, theme.frontier);
        dy += 20.0f;
        for (int v = 0; v < g.vertexCount() && v < 9; ++v) {
            char row[64];
            if (snap.primary[v] >= Infinity)
                std::snprintf(row, sizeof(row), "%d %-8s d=INF   p=%d", v, g.vertex(v)->label, snap.secondary[v]);
            else
                std::snprintf(row, sizeof(row), "%d %-8s d=%-4d  p=%d", v, g.vertex(v)->label, snap.primary[v],
                              snap.secondary[v]);
            drawText(window, font, row, dx, dy, 12, theme.ink);
            dy += 17.0f;
        }
    } else if (m == 4 || m == 5) {
        drawText(window, font, m == 4 ? "KRUSKAL MST & UNION-FIND" : "PRIM MST STATE", dx, dy, 12, theme.frontier);
        dy += 20.0f;
        char sum[64];
        std::snprintf(sum, sizeof(sum), "MST Edges: %d / %d   Total Weight: %d", snap.metricB,
                      g.vertexCount() > 0 ? g.vertexCount() - 1 : 0, snap.metricA);
        drawText(window, font, sum, dx, dy, 12, theme.accepted);
        dy += 22.0f;
        for (int v = 0; v < g.vertexCount() && v < 8; ++v) {
            char row[64];
            if (m == 4)
                std::snprintf(row, sizeof(row), "%-9s root = %d", g.vertex(v)->label, snap.primary[v]);
            else
                std::snprintf(row, sizeof(row), "%-9s %s", g.vertex(v)->label,
                              snap.vertexState[v] == VisState::Accepted ? "[IN MST]" : "[OUT]");
            drawText(window, font, row, dx, dy, 12, theme.ink);
            dy += 17.0f;
        }
    } else if (m == 6) {
        drawText(window, font, "KAHN INDEGREES & ORDER", dx, dy, 12, theme.frontier);
        dy += 20.0f;
        for (int v = 0; v < g.vertexCount() && v < 8; ++v) {
            char row[64];
            std::snprintf(row, sizeof(row), "%d %-9s indeg = %d", v, g.vertex(v)->label, snap.primary[v]);
            drawText(window, font, row, dx, dy, 12, theme.ink);
            dy += 16.0f;
        }
        char ord[96] = "Order: ";
        int pos = 7;
        for (int i = 0; i < snap.containerCount && pos < 86; ++i) {
            pos += std::snprintf(ord + pos, sizeof(ord) - pos, "%d ", snap.container[i]);
        }
        drawText(window, font, ord, dx, dy + 4.0f, 12, theme.accepted);
    } else if (m == 7) {
        drawText(window, font, "BIPARTITE 2-COLORING", dx, dy, 12, theme.frontier);
        dy += 20.0f;
        for (int v = 0; v < g.vertexCount() && v < 9; ++v) {
            const char* grp = snap.primary[v] == 0 ? "Group A" : (snap.primary[v] == 1 ? "Group B" : "Uncolored");
            char row[64];
            std::snprintf(row, sizeof(row), "%d %-9s : %s", v, g.vertex(v)->label, grp);
            drawText(window, font, row, dx, dy, 12, theme.ink);
            dy += 17.0f;
        }
    } else if (m == 8) {
        drawText(window, font, "LOW-LINK DFS (disc / low)", dx, dy, 12, theme.frontier);
        dy += 20.0f;
        for (int v = 0; v < g.vertexCount() && v < 9; ++v) {
            char row[64];
            std::snprintf(row, sizeof(row), "%d %-9s disc=%d  low=%d", v, g.vertex(v)->label, snap.primary[v],
                          snap.secondary[v]);
            drawText(window, font, row, dx, dy, 12,
                     snap.vertexState[v] == VisState::Rejected ? theme.rejected : theme.ink);
            dy += 17.0f;
        }
    } else if (m == 9) {
        drawText(window, font, "EDMONDS-KARP MAX-FLOW", dx, dy, 12, theme.frontier);
        dy += 20.0f;
        char fStr[64];
        std::snprintf(fStr, sizeof(fStr), "Total Flow: %d", snap.metricA);
        drawText(window, font, fStr, dx, dy, 13, theme.accepted);
        dy += 20.0f;
        if (!isAuto && ctrl.pathLength() > 0) {
            char pStr[96] = "Path: ";
            int pos = 6;
            for (int i = 0; i < ctrl.pathLength() && pos < 86; ++i) {
                pos += std::snprintf(pStr + pos, sizeof(pStr) - pos, "%d ", ctrl.pathVertex(i));
            }
            drawText(window, font, pStr, dx, dy, 12, theme.ink);
            dy += 18.0f;
            if (ctrl.pathLength() > 1) {
                char bStr[48];
                std::snprintf(bStr, sizeof(bStr), "Current Bottleneck: %d", ctrl.currentBottleneck());
                drawText(window, font, bStr, dx, dy, 12, theme.current);
            }
        } else if (snap.metricB > 0) {
            char cStr[64];
            std::snprintf(cStr, sizeof(cStr), "Min-Cut Capacity: %d", snap.metricB);
            drawText(window, font, cStr, dx, dy, 13, theme.current);
        }
    }

    y += rect.size.y * 0.44f + 10.0f;

    // Hint box
    if (hintText && hintText[0]) {
        drawWrapped(window, font, hintText, x, y, w, 12, theme.current);
        y += 38.0f;
    }

    // Validation message
    if (validationText && validationText[0]) {
        drawWrapped(window, font, validationText, x, y, w, 12, theme.rejected);
    }
}

} // namespace vault
