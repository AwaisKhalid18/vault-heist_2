#include "game/Renderer.h"
#include "core/TextUtil.h"
#include <cmath>
#include <cstdio>

namespace vh {

Renderer::Renderer() : fontReady(false), monoReady(false) {}

// Opens the first face in a list that actually exists. The existence check comes first
// because a failed open writes to stderr, and probing six paths would print five
// complaints on a perfectly normal start.
static bool openFirstAvailable(sf::Font& font, const char** candidates, int count) {
    for (int i = 0; i < count; i = i + 1) {
        std::FILE* probe = std::fopen(candidates[i], "rb");
        if (probe == 0) { continue; }
        std::fclose(probe);
        if (font.openFromFile(candidates[i])) { return true; }
    }
    return false;
}

bool Renderer::loadFont() {
    // A shipped face wins, so the game looks the same on another machine; otherwise fall
    // back through the usual system faces. The lists are local arrays, not globals.
    const char* proportional[6];
    proportional[0] = "assets/font.ttf";
    proportional[1] = "deliverable_2/assets/font.ttf";
    proportional[2] = "C:/Windows/Fonts/segoeui.ttf";
    proportional[3] = "C:/Windows/Fonts/arial.ttf";
    proportional[4] = "C:/Windows/Fonts/tahoma.ttf";
    proportional[5] = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";

    const char* fixedWidth[6];
    fixedWidth[0] = "assets/mono.ttf";
    fixedWidth[1] = "deliverable_2/assets/mono.ttf";
    fixedWidth[2] = "C:/Windows/Fonts/consola.ttf";
    fixedWidth[3] = "C:/Windows/Fonts/cour.ttf";
    fixedWidth[4] = "C:/Windows/Fonts/lucon.ttf";
    fixedWidth[5] = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";

    fontReady = openFirstAvailable(typeface, proportional, 6);
    monoReady = openFirstAvailable(monoTypeface, fixedWidth, 6);

    // Tabular text falls back to the proportional face rather than vanishing; it will be
    // ragged, but it will still be there.
    return fontReady;
}

float Renderer::textWidth(const std::string& text, unsigned int size) {
    if (!fontReady) { return 0.0f; }
    sf::Text probe(typeface, text, size);
    return probe.getLocalBounds().size.x;
}

void Renderer::drawText(sf::RenderTarget& window, const std::string& text, float x, float y,
                        unsigned int size, sf::Color colour) {
    if (!fontReady) { return; }
    sf::Text label(typeface, text, size);
    label.setFillColor(colour);
    label.setPosition(sf::Vector2f(x, y));
    window.draw(label);
}

void Renderer::drawMono(sf::RenderTarget& window, const std::string& text, float x, float y,
                        unsigned int size, sf::Color colour) {
    if (!monoReady) { drawText(window, text, x, y, size, colour); return; }
    sf::Text label(monoTypeface, text, size);
    label.setFillColor(colour);
    label.setPosition(sf::Vector2f(x, y));
    window.draw(label);
}

void Renderer::drawTextCentred(sf::RenderTarget& window, const std::string& text,
                               float centreX, float y, unsigned int size, sf::Color colour) {
    if (!fontReady) { return; }
    sf::Text label(typeface, text, size);
    label.setFillColor(colour);
    sf::FloatRect bounds = label.getLocalBounds();
    label.setPosition(sf::Vector2f(centreX - bounds.size.x / 2.0f - bounds.position.x, y));
    window.draw(label);
}

// Greedy word wrap. Returns the y just past the last line drawn, so callers can stack
// blocks of prose without measuring anything themselves.
float Renderer::drawWrapped(sf::RenderTarget& window, const std::string& text, float x,
                            float y, float width, unsigned int size, sf::Color colour) {
    if (!fontReady) { return y; }
    float lineHeight = (float)size * 1.42f;
    std::string line;
    std::string word;
    float cursorY = y;

    for (int i = 0; i <= (int)text.size(); i = i + 1) {
        char c = (i < (int)text.size()) ? text[i] : ' ';
        if (c != ' ' && c != '\n') {
            word += c;
            continue;
        }

        std::string candidate = line.size() == 0 ? word : (line + " " + word);
        if (textWidth(candidate, size) > width && line.size() > 0) {
            drawText(window, line, x, cursorY, size, colour);
            cursorY = cursorY + lineHeight;
            line = word;
        } else {
            line = candidate;
        }
        word.clear();

        if (c == '\n') {
            drawText(window, line, x, cursorY, size, colour);
            cursorY = cursorY + lineHeight;
            line.clear();
        }
    }
    if (line.size() > 0) {
        drawText(window, line, x, cursorY, size, colour);
        cursorY = cursorY + lineHeight;
    }
    return cursorY;
}

void Renderer::drawStyledLine(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                              sf::Color colour, float width, int style) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.5f) { return; }

    float angle = std::atan2(dy, dx) * 180.0f / 3.14159265f;

    if (style == 0) {
        sf::RectangleShape bar(sf::Vector2f(length, width));
        bar.setOrigin(sf::Vector2f(0.0f, width / 2.0f));
        bar.setPosition(from);
        bar.setRotation(sf::degrees(angle));
        bar.setFillColor(colour);
        window.draw(bar);
        return;
    }

    // Dashed and dotted are the Section 6.3 second cue: the state is legible from the line
    // itself, with no colour needed.
    float on = (style == 1) ? 12.0f : 3.0f;
    float off = (style == 1) ? 8.0f : 7.0f;
    float travelled = 0.0f;
    while (travelled < length) {
        float segment = on;
        if (travelled + segment > length) { segment = length - travelled; }
        sf::RectangleShape bar(sf::Vector2f(segment, width));
        bar.setOrigin(sf::Vector2f(0.0f, width / 2.0f));
        bar.setPosition(sf::Vector2f(from.x + dx * (travelled / length),
                                     from.y + dy * (travelled / length)));
        bar.setRotation(sf::degrees(angle));
        bar.setFillColor(colour);
        window.draw(bar);
        travelled = travelled + on + off;
    }
}

void Renderer::drawArrowHead(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                             sf::Color colour, float size) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.5f) { return; }
    float ux = dx / length;
    float uy = dy / length;

    sf::ConvexShape head;
    head.setPointCount(3);
    head.setPoint(0, sf::Vector2f(to.x, to.y));
    head.setPoint(1, sf::Vector2f(to.x - ux * size - uy * size * 0.52f,
                                  to.y - uy * size + ux * size * 0.52f));
    head.setPoint(2, sf::Vector2f(to.x - ux * size + uy * size * 0.52f,
                                  to.y - uy * size - ux * size * 0.52f));
    head.setFillColor(colour);
    window.draw(head);
}

int Renderer::vertexAt(const Graph& graph, sf::Vector2f point) {
    for (int v = 0; v < graph.vertexCount(); v = v + 1) {
        float dx = point.x - graph.vertex(v).x;
        float dy = point.y - graph.vertex(v).y;
        if (dx * dx + dy * dy <= Theme::vertexRadius() * Theme::vertexRadius() * 1.6f) {
            return v;
        }
    }
    return -1;
}

int Renderer::edgeAt(const Graph& graph, sf::Vector2f point) {
    int best = -1;
    float bestDistance = 11.0f;   // click tolerance in pixels

    for (int e = 0; e < graph.edgeCount(); e = e + 1) {
        const Edge& edge = graph.edge(e);
        sf::Vector2f a(graph.vertex(edge.from).x, graph.vertex(edge.from).y);
        sf::Vector2f b(graph.vertex(edge.to).x, graph.vertex(edge.to).y);

        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float lengthSquared = dx * dx + dy * dy;
        if (lengthSquared < 1.0f) { continue; }

        // Project the click onto the segment, clamped to its ends.
        float t = ((point.x - a.x) * dx + (point.y - a.y) * dy) / lengthSquared;
        if (t < 0.0f) { t = 0.0f; }
        if (t > 1.0f) { t = 1.0f; }

        float px = a.x + dx * t;
        float py = a.y + dy * t;
        float distance = std::sqrt((point.x - px) * (point.x - px)
                                 + (point.y - py) * (point.y - py));

        // Clicks close to a district belong to the district, not to a street leaving it.
        if (distance < bestDistance && vertexAt(graph, point) < 0) {
            bestDistance = distance;
            best = e;
        }
    }
    return best;
}

void Renderer::drawCanvasFrame(sf::RenderTarget& window, const std::string& heading,
                               const std::string& prompt) {
    sf::RectangleShape frame(sf::Vector2f(Theme::canvasWidth() - 24.0f, 756.0f));
    frame.setPosition(sf::Vector2f(12.0f, 32.0f));
    frame.setFillColor(sf::Color(20, 24, 32));
    frame.setOutlineColor(Theme::panelEdge());
    frame.setOutlineThickness(1.0f);
    window.draw(frame);

    drawText(window, heading, 24.0f, 42.0f, 19u, Theme::accent());
    drawWrapped(window, prompt, 24.0f, 68.0f, Theme::canvasWidth() - 60.0f, 15u,
                Theme::textPrimary());
}

void Renderer::drawGraph(sf::RenderTarget& window, const Graph& graph, const AlgoStep& step,
                         const CanvasOverlay& overlay, const LongArray& edgeLoad,
                         bool hasLoad) {
    float radius = Theme::vertexRadius();

    // --- streets ---------------------------------------------------------------------
    for (int e = 0; e < graph.edgeCount(); e = e + 1) {
        const Edge& edge = graph.edge(e);
        sf::Vector2f a(graph.vertex(edge.from).x, graph.vertex(edge.from).y);
        sf::Vector2f b(graph.vertex(edge.to).x, graph.vertex(edge.to).y);

        int state = (e < step.edgeState.size()) ? step.edgeState.at(e) : VisState::UNUSED;
        sf::Color colour = Theme::stateColour(state);
        float width = Theme::stateLineWidth(state);
        int style = Theme::stateLineStyle(state);

        // Pull the line back from the circles so an arrow head lands on the rim rather
        // than under the district.
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float length = std::sqrt(dx * dx + dy * dy);
        sf::Vector2f start = a;
        sf::Vector2f finish = b;
        if (length > 1.0f) {
            start = sf::Vector2f(a.x + dx / length * radius, a.y + dy / length * radius);
            finish = sf::Vector2f(b.x - dx / length * radius, b.y - dy / length * radius);
        }

        if (overlay.hoverEdge == e) {
            drawStyledLine(window, start, finish, sf::Color(255, 255, 255, 70), width + 7.0f, 0);
        }
        if (overlay.edgeMark.size() > e && overlay.edgeMark.at(e) == 0) {
            // The player's own pick, drawn as a halo so it never hides the algorithm state.
            drawStyledLine(window, start, finish, Theme::accent(), width + 5.0f, 0);
        }

        drawStyledLine(window, start, finish, colour, width, style);
        if (edge.directed) { drawArrowHead(window, start, finish, colour, 13.0f); }

        float midX = (start.x + finish.x) / 2.0f;
        float midY = (start.y + finish.y) / 2.0f;

        std::string label;
        if (overlay.edgeLabelMode == CanvasOverlay::LABEL_WEIGHT) {
            label = TextUtil::fromInt(edge.weight);
        } else if (overlay.edgeLabelMode == CanvasOverlay::LABEL_CAPACITY) {
            long long load = (hasLoad && e < edgeLoad.size()) ? edgeLoad.at(e) : 0;
            label = TextUtil::fromInt(load) + "/" + TextUtil::fromInt(edge.capacity);
        }

        std::string badge = Theme::stateBadge(state);
        if (badge.size() > 0) { label = label.size() > 0 ? (label + " " + badge) : badge; }
        if (overlay.edgeOrder.size() > e && overlay.edgeOrder.at(e) >= 0
            && overlay.showOrderNumbers) {
            label = std::string("#") + TextUtil::fromInt(overlay.edgeOrder.at(e) + 1)
                  + " " + label;
        }

        if (label.size() > 0) {
            float w = textWidth(label, 14u);
            sf::RectangleShape plate(sf::Vector2f(w + 10.0f, 20.0f));
            plate.setPosition(sf::Vector2f(midX - w / 2.0f - 5.0f, midY - 11.0f));
            plate.setFillColor(sf::Color(18, 21, 28, 225));
            plate.setOutlineColor(colour);
            plate.setOutlineThickness(1.0f);
            window.draw(plate);
            drawTextCentred(window, label, midX, midY - 10.0f, 14u, Theme::textPrimary());
        }
    }

    // --- districts --------------------------------------------------------------------
    for (int v = 0; v < graph.vertexCount(); v = v + 1) {
        const Vertex& vertex = graph.vertex(v);
        int state = (v < step.vertexState.size()) ? step.vertexState.at(v) : VisState::UNUSED;
        sf::Color colour = Theme::stateColour(state);

        if (overlay.hoverVertex == v) {
            sf::CircleShape glow(radius + 7.0f);
            glow.setOrigin(sf::Vector2f(radius + 7.0f, radius + 7.0f));
            glow.setPosition(sf::Vector2f(vertex.x, vertex.y));
            glow.setFillColor(sf::Color(255, 255, 255, 34));
            window.draw(glow);
        }

        sf::CircleShape disc(radius);
        disc.setOrigin(sf::Vector2f(radius, radius));
        disc.setPosition(sf::Vector2f(vertex.x, vertex.y));
        disc.setFillColor(sf::Color(26, 31, 41));
        disc.setOutlineColor(colour);
        disc.setOutlineThickness(Theme::vertexOutline(state));
        window.draw(disc);

        // The player's pick: a ring outside the state outline, so the two never compete.
        int mark = (v < overlay.vertexMark.size()) ? overlay.vertexMark.at(v) : -1;
        if (mark >= 0) {
            sf::CircleShape ring(radius + 5.0f);
            ring.setOrigin(sf::Vector2f(radius + 5.0f, radius + 5.0f));
            ring.setPosition(sf::Vector2f(vertex.x, vertex.y));
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(3.0f);
            if (mark == 1)      { ring.setOutlineColor(sf::Color(226, 178, 72)); }
            else if (mark == 2) { ring.setOutlineColor(sf::Color(126, 196, 236)); }
            else                { ring.setOutlineColor(sf::Color(236, 236, 236)); }
            window.draw(ring);

            // Crew membership also gets a letter, so the two crews are not told apart by
            // colour alone.
            if (mark == 1) { drawTextCentred(window, "A", vertex.x, vertex.y - radius - 30.0f, 15u, sf::Color(226, 178, 72)); }
            if (mark == 2) { drawTextCentred(window, "B", vertex.x, vertex.y - radius - 30.0f, 15u, sf::Color(126, 196, 236)); }
        }

        drawTextCentred(window, vertex.label, vertex.x, vertex.y - 9.0f, 14u,
                        Theme::textPrimary());

        std::string badge = Theme::stateBadge(state);
        if (badge.size() > 0) {
            drawTextCentred(window, badge, vertex.x + radius + 11.0f, vertex.y - 10.0f, 14u,
                            colour);
        }

        if (overlay.vertexOrder.size() > v && overlay.vertexOrder.at(v) >= 0
            && overlay.showOrderNumbers) {
            drawTextCentred(window, TextUtil::fromInt(overlay.vertexOrder.at(v) + 1),
                            vertex.x, vertex.y + radius + 4.0f, 14u, Theme::accent());
        }
    }
}

void Renderer::drawLegend(sf::RenderTarget& window, float x, float y) {
    drawText(window, "KEY  (colour is never the only cue)", x, y, 13u, Theme::textMuted());
    float cursorY = y + 20.0f;

    for (int state = VisState::UNUSED; state <= VisState::REJECTED; state = state + 1) {
        sf::Color colour = Theme::stateColour(state);
        drawStyledLine(window, sf::Vector2f(x, cursorY + 8.0f),
                       sf::Vector2f(x + 34.0f, cursorY + 8.0f), colour,
                       Theme::stateLineWidth(state), Theme::stateLineStyle(state));
        std::string text = Theme::stateName(state);
        std::string badge = Theme::stateBadge(state);
        if (badge.size() > 0) { text = badge + "  " + text; }
        drawText(window, text, x + 44.0f, cursorY, 13u, colour);
        cursorY = cursorY + 20.0f;
    }
}

} // namespace vh
