#include "vault/Renderer.hpp"

#include <cmath>
#include <cstdio>

namespace vault {
namespace {

sf::Color stateColor(VisState s, const ThemeColors& t, bool isEdge) noexcept {
    switch (s) {
        case VisState::Frontier: return t.frontier;
        case VisState::Current: return t.current;
        case VisState::Visited: return t.visited;
        case VisState::Accepted: return t.accepted;
        case VisState::Rejected: return t.rejected;
        default: return isEdge ? t.edgeIdle : t.unvisited;
    }
}

void drawText(sf::RenderWindow& window, const sf::Font* font, const char* str, float x, float y, unsigned size,
              sf::Color color) noexcept {
    if (!font || !str || !str[0]) return;
    sf::Text text(*font, str, size);
    text.setFillColor(color);
    text.setPosition({x, y});
    window.draw(text);
}

void drawThickLine(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) noexcept {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.0f) return;
    sf::RectangleShape rect({len, thickness});
    rect.setOrigin({0.0f, thickness * 0.5f});
    rect.setPosition(a);
    float angleDeg = std::atan2(d.y, d.x) * 180.0f / 3.14159265f;
    rect.setRotation(sf::degrees(angleDeg));
    rect.setFillColor(color);
    window.draw(rect);
}

void drawArrowHead(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, float nodeRadius,
                   sf::Color color) noexcept {
    sf::Vector2f d = to - from;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < nodeRadius + 10.0f) return;
    sf::Vector2f dir = {d.x / len, d.y / len};
    sf::Vector2f perp = {-dir.y, dir.x};
    sf::Vector2f tip = to - dir * (nodeRadius + 3.0f);
    sf::Vector2f base = tip - dir * 12.0f;

    sf::ConvexShape tri(3);
    tri.setPoint(0, tip);
    tri.setPoint(1, base + perp * 5.5f);
    tri.setPoint(2, base - perp * 5.5f);
    tri.setFillColor(color);
    window.draw(tri);
}

float distPointToSegment(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) noexcept {
    sf::Vector2f ab = b - a;
    float lenSq = ab.x * ab.x + ab.y * ab.y;
    if (lenSq < 1e-4f) {
        sf::Vector2f d = p - a;
        return std::sqrt(d.x * d.x + d.y * d.y);
    }
    float t = ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / lenSq;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    sf::Vector2f proj = {a.x + t * ab.x, a.y + t * ab.y};
    sf::Vector2f d = p - proj;
    return std::sqrt(d.x * d.x + d.y * d.y);
}

} // namespace

sf::Vector2f Renderer::vertexScreenPos(const Graph& g, int vertexId, const sf::FloatRect& canvas) noexcept {
    const Vertex* v = g.vertex(vertexId);
    if (!v) return {canvas.position.x, canvas.position.y};
    float padX = 52.0f;
    float padTop = canvas.size.y < 360.0f ? 32.0f : 44.0f;
    float padBot = canvas.size.y < 360.0f ? 56.0f : 62.0f;
    float usableW = canvas.size.x - padX * 2.0f;
    float usableH = canvas.size.y - padTop - padBot;
    if (usableW < 100.0f) usableW = 100.0f;
    if (usableH < 100.0f) usableH = 100.0f;
    return {canvas.position.x + padX + v->x * usableW, canvas.position.y + padTop + v->y * usableH};
}

int Renderer::hitTestVertex(const Graph& g, const sf::FloatRect& canvas, sf::Vector2f point) noexcept {
    constexpr float hitRadius = 26.0f;
    for (int v = 0; v < g.vertexCount(); ++v) {
        sf::Vector2f pos = vertexScreenPos(g, v, canvas);
        float dx = point.x - pos.x;
        float dy = point.y - pos.y;
        if (dx * dx + dy * dy <= hitRadius * hitRadius) return v;
    }
    return -1;
}

int Renderer::hitTestEdge(const Graph& g, const sf::FloatRect& canvas, sf::Vector2f point) noexcept {
    if (hitTestVertex(g, canvas, point) >= 0) return -1;
    int best = -1;
    float bestDist = 14.0f;
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* edge = g.edge(e);
        sf::Vector2f a = vertexScreenPos(g, edge->from, canvas);
        sf::Vector2f b = vertexScreenPos(g, edge->to, canvas);
        float d = distPointToSegment(point, a, b);
        if (d < bestDist) {
            bestDist = d;
            best = e;
        }
    }
    return best;
}

int Renderer::hitTestQuizOption(const sf::FloatRect& canvas, sf::Vector2f point) noexcept {
    sf::FloatRect box({canvas.position.x, canvas.position.y + canvas.size.y * 0.50f},
                      {canvas.size.x, canvas.size.y * 0.50f});
    float x = box.position.x + 20.0f;
    float w = box.size.x - 40.0f;
    if (point.x < x || point.x > x + w) return -1;
    for (int i = 0; i < 4; ++i) {
        float y = box.position.y + 72.0f + static_cast<float>(i) * 44.0f;
        if (point.y >= y && point.y <= y + 36.0f) return i;
    }
    return -1;
}

void Renderer::drawGraph(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                         const sf::FloatRect& canvas, const ThemeColors& theme) noexcept {
    // Canvas background card
    sf::RectangleShape bg(canvas.size);
    bg.setPosition(canvas.position);
    bg.setFillColor(theme.panel);
    bg.setOutlineThickness(1.0f);
    bg.setOutlineColor(theme.border);
    window.draw(bg);

    const Graph& g = ctrl.graph();
    const StepSnapshot& snap = ctrl.currentSnapshot();
    const int m = ctrl.missionIndex();
    constexpr float nodeR = 22.0f;

    // Draw edges
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge* edge = g.edge(e);
        sf::Vector2f a = vertexScreenPos(g, edge->from, canvas);
        sf::Vector2f b = vertexScreenPos(g, edge->to, canvas);
        VisState es = snap.edgeState[e];
        sf::Color ec = stateColor(es, theme, true);
        float thick = (es == VisState::Unvisited) ? 2.5f : 4.2f;

        drawThickLine(window, a, b, thick, ec);
        if (edge->directed) {
            drawArrowHead(window, a, b, nodeR, ec);
        }

        // Edge weight / capacity pill
        sf::Vector2f mid = {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f};
        char lbl[24]{};
        if (m == 9) {
            std::snprintf(lbl, sizeof(lbl), "cap:%d", edge->capacity);
        } else if (m == 2 || m == 3 || m == 4 || m == 5 || m == 0) {
            std::snprintf(lbl, sizeof(lbl), "%d", edge->weight);
        }
        if (lbl[0]) {
            float pillW = m == 9 ? 48.0f : 26.0f;
            sf::RectangleShape pill({pillW, 18.0f});
            pill.setOrigin({pillW * 0.5f, 9.0f});
            pill.setPosition(mid);
            pill.setFillColor(theme.panelAlt);
            pill.setOutlineThickness(1.0f);
            pill.setOutlineColor(es == VisState::Unvisited ? theme.border : ec);
            window.draw(pill);
            drawText(window, font, lbl, mid.x - pillW * 0.36f, mid.y - 8.0f, 12,
                     es == VisState::Rejected ? theme.rejected : theme.ink);
        }
    }

    // Draw vertices
    for (int v = 0; v < g.vertexCount(); ++v) {
        const Vertex* node = g.vertex(v);
        sf::Vector2f pos = vertexScreenPos(g, v, canvas);
        VisState vs = snap.vertexState[v];
        sf::Color fill = stateColor(vs, theme, false);

        sf::CircleShape dot(nodeR);
        dot.setOrigin({nodeR, nodeR});
        dot.setPosition(pos);
        dot.setFillColor(fill);
        dot.setOutlineThickness(vs == VisState::Current ? 3.5f : 2.0f);
        dot.setOutlineColor(vs == VisState::Current ? theme.ink : theme.panel);
        window.draw(dot);

        // Inner ID number so color is not the sole indicator
        char idTxt[8];
        std::snprintf(idTxt, sizeof(idTxt), "%d", v);
        drawText(window, font, idTxt, pos.x - (v >= 10 ? 7.0f : 4.0f), pos.y - 8.0f, 13, sf::Color::White);

        // District label below node
        drawText(window, font, node->label, pos.x - 24.0f, pos.y + nodeR + 4.0f, 12, theme.ink);

        // Algorithm-specific badge above node
        char badge[24]{};
        if (m == 2 || m == 3) {
            if (snap.primary[v] >= Infinity)
                std::snprintf(badge, sizeof(badge), "d:INF");
            else
                std::snprintf(badge, sizeof(badge), "d:%d", snap.primary[v]);
        } else if (m == 6) {
            std::snprintf(badge, sizeof(badge), "in:%d", snap.primary[v]);
        } else if (m == 7 && snap.primary[v] >= 0) {
            std::snprintf(badge, sizeof(badge), "Grp %c", snap.primary[v] == 0 ? 'A' : 'B');
        } else if (m == 8 && snap.primary[v] > 0) {
            std::snprintf(badge, sizeof(badge), "%d/%d", snap.primary[v], snap.secondary[v]);
        } else if (m == 4) {
            std::snprintf(badge, sizeof(badge), "set:%d", snap.primary[v]);
        }
        if (badge[0]) {
            drawText(window, font, badge, pos.x - 18.0f, pos.y - nodeR - 17.0f, 11, theme.frontier);
        }
    }

    // Legend bar at bottom of canvas
    float ly = canvas.position.y + canvas.size.y - 26.0f;
    float lx = canvas.position.x + 16.0f;
    const char* legNames[6] = {"Unvisited", "Current", "Frontier", "Visited", "Accepted", "Conflict/Crit"};
    const sf::Color legCols[6] = {theme.unvisited, theme.current, theme.frontier,
                                  theme.visited,   theme.accepted, theme.rejected};
    for (int i = 0; i < 6; ++i) {
        sf::CircleShape c(5.5f);
        c.setPosition({lx, ly + 2.0f});
        c.setFillColor(legCols[i]);
        window.draw(c);
        drawText(window, font, legNames[i], lx + 15.0f, ly, 11, theme.muted);
        lx += 105.0f;
    }
}

void Renderer::drawWorkshopOverlay(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                                   const sf::FloatRect& canvas, const ThemeColors& theme) noexcept {
    int tab = ctrl.repTab();
    sf::FloatRect box({canvas.position.x, canvas.position.y + canvas.size.y * 0.50f},
                      {canvas.size.x, canvas.size.y * 0.50f});
    sf::RectangleShape bg(box.size);
    bg.setPosition(box.position);
    bg.setFillColor(theme.panel);
    bg.setOutlineThickness(1.5f);
    bg.setOutlineColor(theme.frontier);
    window.draw(bg);

    const Graph& g = ctrl.graph();
    const char* tabNames[4] = {"Adjacency Matrix (O(V^2))", "Adjacency List (O(V+E))", "Edge List (O(E))",
                               "Representation Quiz"};
    drawText(window, font, tabNames[tab], box.position.x + 16.0f, box.position.y + 10.0f, 15, theme.frontier);

    if (tab == 0) {
        drawText(window, font, "M[u][v] = weight (0 if no road). Fast O(1) edge lookup; O(V^2) space.",
                 box.position.x + 16.0f, box.position.y + 34.0f, 12, theme.muted);
        int n = g.vertexCount();
        for (int r = 0; r < n; ++r) {
            char row[96]{};
            int pos = std::snprintf(row, sizeof(row), "%-8s |", g.vertex(r)->label);
            for (int c = 0; c < n && pos < 88; ++c) {
                int w = g.edgeWeightBetween(r, c);
                pos += std::snprintf(row + pos, sizeof(row) - pos, " %2d", w);
            }
            drawText(window, font, row, box.position.x + 20.0f, box.position.y + 60.0f + static_cast<float>(r) * 24.0f,
                     13, theme.ink);
        }
    } else if (tab == 1) {
        drawText(window, font, "Each vertex stores a linked list of neighbors. Best O(V+E) for sparse cities.",
                 box.position.x + 16.0f, box.position.y + 34.0f, 12, theme.muted);
        for (int v = 0; v < g.vertexCount(); ++v) {
            char line[128]{};
            int pos = std::snprintf(line, sizeof(line), "%d (%s) ->", v, g.vertex(v)->label);
            for (int a = g.firstArc(v); a != -1 && pos < 115; a = g.arc(a)->next) {
                const Arc* arc = g.arc(a);
                pos += std::snprintf(line + pos, sizeof(line) - pos, " [%d:w=%d]", arc->to,
                                     g.edge(arc->edgeId)->weight);
            }
            drawText(window, font, line, box.position.x + 20.0f, box.position.y + 60.0f + static_cast<float>(v) * 24.0f,
                     13, theme.ink);
        }
    } else if (tab == 2) {
        drawText(window, font, "Flat array of (u, v, weight). Ideal for Kruskal's edge sorting; O(E) space.",
                 box.position.x + 16.0f, box.position.y + 34.0f, 12, theme.muted);
        for (int e = 0; e < g.edgeCount() && e < 8; ++e) {
            const Edge* x = g.edge(e);
            char line[96];
            std::snprintf(line, sizeof(line), "E%d: (%s -- %s)  w=%d", e, g.vertex(x->from)->label,
                          g.vertex(x->to)->label, x->weight);
            drawText(window, font, line, box.position.x + 20.0f, box.position.y + 60.0f + static_cast<float>(e) * 22.0f,
                     13, theme.ink);
        }
    } else {
        drawText(window, font, ctrl.quizQuestion(), box.position.x + 20.0f, box.position.y + 38.0f, 14, theme.ink);
        if (!ctrl.quizDone()) {
            for (int i = 0; i < 4; ++i) {
                float y = box.position.y + 72.0f + static_cast<float>(i) * 44.0f;
                sf::RectangleShape opt({box.size.x - 40.0f, 36.0f});
                opt.setPosition({box.position.x + 20.0f, y});
                opt.setFillColor(theme.panelAlt);
                opt.setOutlineThickness(1.0f);
                opt.setOutlineColor(theme.border);
                window.draw(opt);
                char optTxt[96];
                std::snprintf(optTxt, sizeof(optTxt), "%c) %s", 'A' + i, ctrl.quizOption(i));
                drawText(window, font, optTxt, box.position.x + 34.0f, y + 8.0f, 14, theme.ink);
            }
        } else {
            drawText(window, font, "Quiz Complete! Visit all 3 tabs and click Finish.", box.position.x + 20.0f,
                     box.position.y + 84.0f, 15, theme.accepted);
        }
    }
}

} // namespace vault
