#include "game/Renderer.h"
#include "core/TextUtil.h"
#include <cmath>
#include <cstdio>

namespace vh {

Renderer::Renderer() : fontReady(false), monoReady(false), now(0.0f) {}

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
                              sf::Color colour, float width, int style, float dashPhase) {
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

    // The phase slides the pattern along the line without changing its length, so the
    // first dash is usually part of one. Starting before zero and clipping keeps the
    // crawl smooth rather than making the line jump each cycle.
    float period = on + off;
    float shift = dashPhase - std::floor(dashPhase / period) * period;
    float travelled = shift - period;
    while (travelled < length) {
        float start = travelled;
        float segment = on;
        if (start < 0.0f) { segment = segment + start; start = 0.0f; }
        if (segment <= 0.0f) { travelled = travelled + period; continue; }
        if (start + segment > length) { segment = length - start; }
        if (segment <= 0.0f) { break; }
        sf::RectangleShape bar(sf::Vector2f(segment, width));
        bar.setOrigin(sf::Vector2f(0.0f, width / 2.0f));
        bar.setPosition(sf::Vector2f(from.x + dx * (start / length),
                                     from.y + dy * (start / length)));
        bar.setRotation(sf::degrees(angle));
        bar.setFillColor(colour);
        window.draw(bar);
        travelled = travelled + period;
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

// The night city: a vertical gradient, a vignette that darkens the corners, and a slow
// drift of lights. Drawn from plain rectangles and circles rather than a shader, so it
// needs nothing beyond the SFML shapes the rest of the interface already uses.
void Renderer::drawBackdrop(sf::RenderTarget& window) {
    const int bands = 56;
    float width = (float)Theme::windowWidth();
    float height = (float)Theme::windowHeight();
    float bandHeight = height / (float)bands;

    for (int i = 0; i < bands; i = i + 1) {
        float t = (float)i / (float)(bands - 1);
        sf::RectangleShape band(sf::Vector2f(width, bandHeight + 1.0f));
        band.setPosition(sf::Vector2f(0.0f, (float)i * bandHeight));
        band.setFillColor(Theme::mix(Theme::backdropTop(), Theme::backdropBottom(), t));
        window.draw(band);
    }

    // Lights drifting upward, each on its own course and blinking at its own rate. The
    // positions come from the index rather than a random generator, so two runs of the
    // game look identical and a screenshot can be compared with the one before it.
    for (int i = 0; i < 54; i = i + 1) {
        float lane = std::fmod((float)i * 97.137f, 1.0f);
        float offset = std::fmod((float)i * 41.731f, 1.0f);
        float speed = 5.0f + std::fmod((float)i * 13.7f, 11.0f);
        float y = std::fmod(offset * height + now * speed, height + 20.0f) - 10.0f;
        float twinkle = 0.35f + 0.65f * Theme::pulse(now, 0.21f + 0.05f * (float)(i % 7));

        sf::CircleShape dot(1.0f + std::fmod((float)i * 7.3f, 1.4f));
        dot.setPosition(sf::Vector2f(lane * width, height - y));
        dot.setFillColor(Theme::withAlpha(((i % 5) == 0) ? Theme::accent()
                                                         : sf::Color(140, 180, 240),
                                          0.07f + 0.09f * twinkle));
        window.draw(dot);
    }

    // Vignette. Thirty thin bands with a squared falloff rather than ten thick ones with
    // a straight one: the eye picks out an even step in brightness readily, and at ten
    // bands the corners showed a visible frame instead of a fade.
    const int steps = 30;
    for (int i = 0; i < steps; i = i + 1) {
        float thickness = 4.0f;
        float remaining = 1.0f - (float)i / (float)steps;
        float alpha = 0.13f * remaining * remaining;
        sf::Color shade = Theme::withAlpha(sf::Color(0, 0, 0), alpha);

        sf::RectangleShape top(sf::Vector2f(width, thickness));
        top.setPosition(sf::Vector2f(0.0f, (float)i * thickness));
        top.setFillColor(shade);
        window.draw(top);

        sf::RectangleShape bottom(sf::Vector2f(width, thickness));
        bottom.setPosition(sf::Vector2f(0.0f, height - (float)(i + 1) * thickness));
        bottom.setFillColor(shade);
        window.draw(bottom);

        sf::RectangleShape left(sf::Vector2f(thickness, height));
        left.setPosition(sf::Vector2f((float)i * thickness, 0.0f));
        left.setFillColor(shade);
        window.draw(left);

        sf::RectangleShape right(sf::Vector2f(thickness, height));
        right.setPosition(sf::Vector2f(width - (float)(i + 1) * thickness, 0.0f));
        right.setFillColor(shade);
        window.draw(right);
    }
}

void Renderer::drawGlowAt(sf::RenderTarget& window, sf::Vector2f centre, float radius,
                        sf::Color colour, float strength) {
    if (strength <= 0.0f) { return; }
    const int rings = 5;
    for (int i = rings; i >= 1; i = i - 1) {
        float scale = 1.0f + 0.30f * (float)i;
        float alpha = strength * 0.11f * (float)(rings - i + 1) / (float)rings;
        sf::CircleShape ring(radius * scale);
        ring.setOrigin(sf::Vector2f(radius * scale, radius * scale));
        ring.setPosition(centre);
        ring.setFillColor(Theme::withAlpha(colour, alpha));
        window.draw(ring);
    }
}

void Renderer::drawCard(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                        sf::Color fill, sf::Color edge, float edgeWidth, float glow) {
    if (glow > 0.0f) {
        // A halo behind the card, which is how the selected menu row reads as selected
        // even before its border colour is noticed.
        for (int i = 4; i >= 1; i = i - 1) {
            float grow = (float)i * 3.0f;
            sf::RectangleShape halo(sf::Vector2f(size.x + grow * 2.0f, size.y + grow * 2.0f));
            halo.setPosition(sf::Vector2f(position.x - grow, position.y - grow));
            halo.setFillColor(Theme::withAlpha(edge, glow * 0.06f * (float)(5 - i)));
            window.draw(halo);
        }
    }

    sf::RectangleShape card(size);
    card.setPosition(position);
    card.setFillColor(fill);
    card.setOutlineColor(edge);
    card.setOutlineThickness(edgeWidth);
    window.draw(card);

    // A one-pixel highlight along the top edge, so the surface reads as lit from above.
    sf::RectangleShape sheen(sf::Vector2f(size.x, 1.0f));
    sheen.setPosition(position);
    sheen.setFillColor(Theme::withAlpha(sf::Color(255, 255, 255), 0.05f));
    window.draw(sheen);
}

void Renderer::drawCanvasFrame(sf::RenderTarget& window, const std::string& heading,
                               const std::string& prompt) {
    // Slightly transparent, so the drifting lights behind it stay faintly visible and
    // the canvas reads as a pane over the city rather than a hole cut out of it.
    drawCard(window, sf::Vector2f(12.0f, 32.0f),
             sf::Vector2f(Theme::canvasWidth() - 24.0f, 756.0f),
             sf::Color(20, 24, 33, 232), Theme::panelEdge(), 1.0f, 0.0f);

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

        // A candidate street crawls; a rejected one is dotted but still. Movement is
        // reserved for the streets the algorithm is weighing right now.
        float crawl = (state == VisState::FRONTIER) ? (now * 26.0f) : 0.0f;
        if (state == VisState::CURRENT || state == VisState::ACCEPTED) {
            drawStyledLine(window, start, finish,
                           Theme::withAlpha(colour, 0.20f + 0.14f * Theme::pulse(now, 0.5f)),
                           width + 6.0f, 0);
        }
        drawStyledLine(window, start, finish, colour, width, style, crawl);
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
            drawGlowAt(window, sf::Vector2f(vertex.x, vertex.y), radius * 0.95f,
                     sf::Color(255, 255, 255), 0.75f);
        }

        // The district the algorithm is looking at breathes, and carries a halo. This is
        // the one place motion is used to say something rather than to decorate: the eye
        // finds the active district immediately, even on a graph this dense.
        float grow = 0.0f;
        if (state == VisState::CURRENT) {
            grow = 2.4f * Theme::pulse(now, 0.75f);
            drawGlowAt(window, sf::Vector2f(vertex.x, vertex.y), radius, colour,
                     0.55f + 0.45f * Theme::pulse(now, 0.75f));
        } else if (state == VisState::FRONTIER) {
            drawGlowAt(window, sf::Vector2f(vertex.x, vertex.y), radius * 0.85f, colour, 0.30f);
        } else if (state == VisState::ACCEPTED) {
            drawGlowAt(window, sf::Vector2f(vertex.x, vertex.y), radius * 0.8f, colour, 0.22f);
        }

        sf::CircleShape disc(radius + grow);
        disc.setOrigin(sf::Vector2f(radius + grow, radius + grow));
        disc.setPosition(sf::Vector2f(vertex.x, vertex.y));
        disc.setFillColor(sf::Color(24, 29, 40));
        disc.setOutlineColor(colour);
        disc.setOutlineThickness(Theme::vertexOutline(state));
        window.draw(disc);

        // The player's pick: a ring outside the state outline, so the two never compete.
        int mark = (v < overlay.vertexMark.size()) ? overlay.vertexMark.at(v) : -1;
        if (mark >= 0) {
            float ringRadius = radius + 5.0f + 0.9f * Theme::pulse(now, 0.4f);
            sf::CircleShape ring(ringRadius);
            ring.setOrigin(sf::Vector2f(ringRadius, ringRadius));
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
