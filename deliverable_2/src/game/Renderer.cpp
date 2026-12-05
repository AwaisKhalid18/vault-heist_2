#include "game/Renderer.h"
#include "core/TextUtil.h"
#include <cmath>
#include <cstdio>

namespace vh {

Renderer::Renderer()
    : lightReady(false), scanReady(false), fontReady(false), monoReady(false), now(0.0f) {}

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
    // The design calls for Inter for interface text and JetBrains Mono for anything
    // tabular. Neither can be assumed present, and shipping either raises a licensing
    // question a coursework submission should not have to answer - so both are probed
    // for first and the game simply uses them when a machine has them. Failing that it
    // falls back to Segoe UI and Cascadia Mono, which are close in proportion and are on
    // every modern Windows install, and then to the usual faces below those.
    const char* proportional[9];
    proportional[0] = "assets/font.ttf";
    proportional[1] = "deliverable_2/assets/font.ttf";
    proportional[2] = "C:/Windows/Fonts/Inter-Regular.ttf";
    proportional[3] = "C:/Windows/Fonts/Rajdhani-Medium.ttf";
    proportional[4] = "C:/Users/Public/Fonts/Inter-Regular.ttf";
    proportional[5] = "C:/Windows/Fonts/segoeui.ttf";
    proportional[6] = "C:/Windows/Fonts/arial.ttf";
    proportional[7] = "C:/Windows/Fonts/tahoma.ttf";
    proportional[8] = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";

    const char* fixedWidth[9];
    fixedWidth[0] = "assets/mono.ttf";
    fixedWidth[1] = "deliverable_2/assets/mono.ttf";
    fixedWidth[2] = "C:/Windows/Fonts/JetBrainsMono-Regular.ttf";
    fixedWidth[3] = "C:/Users/Public/Fonts/JetBrainsMono-Regular.ttf";
    fixedWidth[4] = "C:/Windows/Fonts/CascadiaMono.ttf";
    fixedWidth[5] = "C:/Windows/Fonts/consola.ttf";
    fixedWidth[6] = "C:/Windows/Fonts/cour.ttf";
    fixedWidth[7] = "C:/Windows/Fonts/lucon.ttf";
    fixedWidth[8] = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";

    fontReady = openFirstAvailable(typeface, proportional, 9);
    monoReady = openFirstAvailable(monoTypeface, fixedWidth, 9);

    // Tabular text falls back to the proportional face rather than vanishing; it will be
    // ragged, but it will still be there.
    return fontReady;
}

// Every piece of text in the game goes through one of the four helpers below, which is why
// the oversampling trick only has to be written four times. The face is asked for glyphs at
// size * k, the sf::Text is then scaled by 1 / k, and the result lands on exactly the layout
// coordinate it was asked for - but rasterised at three times the detail, so the view's
// magnification to full HD has something to downsample rather than something to stretch.
// Measurements come back in oversampled units, so they are divided out here.
float Renderer::textWidth(const std::string& text, unsigned int size) {
    if (!fontReady) { return 0.0f; }
    float k = Theme::textOversample();
    sf::Text probe(typeface, text, (unsigned int)((float)size * k));
    return probe.getLocalBounds().size.x / k;
}

void Renderer::drawText(sf::RenderTarget& window, const std::string& text, float x, float y,
                        unsigned int size, sf::Color colour) {
    if (!fontReady) { return; }
    float k = Theme::textOversample();
    sf::Text label(typeface, text, (unsigned int)((float)size * k));
    label.setFillColor(colour);
    label.setScale(sf::Vector2f(1.0f / k, 1.0f / k));
    label.setPosition(sf::Vector2f(x, y));
    window.draw(label);
}

// Tracked uppercase. SFML's letter spacing is a multiplier on the face's own spacing, so
// `tracking` here is a count of extra layout units between glyphs and is converted.
static float spacingFactorFor(unsigned int size, float tracking) {
    if (size == 0u) { return 1.0f; }
    return 1.0f + tracking / (float)size * 4.0f;
}

float Renderer::displayWidth(const std::string& text, unsigned int size, float tracking) {
    if (!fontReady) { return 0.0f; }
    float k = Theme::textOversample();
    sf::Text probe(typeface, text, (unsigned int)((float)size * k));
    probe.setLetterSpacing(spacingFactorFor(size, tracking));
    return probe.getLocalBounds().size.x / k;
}

void Renderer::drawDisplay(sf::RenderTarget& window, const std::string& text, float x,
                           float y, unsigned int size, sf::Color colour, float tracking) {
    if (!fontReady) { return; }
    float k = Theme::textOversample();
    sf::Text label(typeface, text, (unsigned int)((float)size * k));
    label.setLetterSpacing(spacingFactorFor(size, tracking));
    label.setFillColor(colour);
    label.setScale(sf::Vector2f(1.0f / k, 1.0f / k));
    label.setPosition(sf::Vector2f(x, y));
    window.draw(label);
}

void Renderer::drawDisplayCentred(sf::RenderTarget& window, const std::string& text,
                                  float centreX, float y, unsigned int size,
                                  sf::Color colour, float tracking) {
    if (!fontReady) { return; }
    float k = Theme::textOversample();
    sf::Text label(typeface, text, (unsigned int)((float)size * k));
    label.setLetterSpacing(spacingFactorFor(size, tracking));
    label.setFillColor(colour);
    sf::FloatRect bounds = label.getLocalBounds();
    label.setScale(sf::Vector2f(1.0f / k, 1.0f / k));
    label.setPosition(
        sf::Vector2f(centreX - (bounds.size.x / 2.0f + bounds.position.x) / k, y));
    window.draw(label);
}

void Renderer::drawMono(sf::RenderTarget& window, const std::string& text, float x, float y,
                        unsigned int size, sf::Color colour) {
    if (!monoReady) { drawText(window, text, x, y, size, colour); return; }
    float k = Theme::textOversample();
    sf::Text label(monoTypeface, text, (unsigned int)((float)size * k));
    label.setFillColor(colour);
    label.setScale(sf::Vector2f(1.0f / k, 1.0f / k));
    label.setPosition(sf::Vector2f(x, y));
    window.draw(label);
}

float Renderer::monoWidth(const std::string& text, unsigned int size) {
    if (!monoReady) { return textWidth(text, size); }
    float k = Theme::textOversample();
    sf::Text probe(monoTypeface, text, (unsigned int)((float)size * k));
    return probe.getLocalBounds().size.x / k;
}

void Renderer::drawTextCentred(sf::RenderTarget& window, const std::string& text,
                               float centreX, float y, unsigned int size, sf::Color colour) {
    if (!fontReady) { return; }
    float k = Theme::textOversample();
    sf::Text label(typeface, text, (unsigned int)((float)size * k));
    label.setFillColor(colour);
    sf::FloatRect bounds = label.getLocalBounds();
    label.setScale(sf::Vector2f(1.0f / k, 1.0f / k));
    label.setPosition(
        sf::Vector2f(centreX - (bounds.size.x / 2.0f + bounds.position.x) / k, y));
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
void Renderer::ensureLightTexture() {
    if (lightReady) { return; }

    const unsigned int size = 512u;
    sf::Image image(sf::Vector2u(size, size), sf::Color(255, 255, 255, 0));

    float centre = (float)size * 0.5f;
    for (unsigned int y = 0; y < size; y = y + 1) {
        for (unsigned int x = 0; x < size; x = x + 1) {
            float dx = ((float)x + 0.5f) - centre;
            float dy = ((float)y + 0.5f) - centre;
            float distance = std::sqrt(dx * dx + dy * dy) / centre;
            if (distance >= 1.0f) { continue; }

            // A smooth shoulder rather than a linear ramp: squaring twice keeps the middle
            // bright and lets the rim reach zero gently, so no edge is visible where the
            // sprite ends.
            float fall = 1.0f - distance;
            float value = fall * fall * (3.0f - 2.0f * fall);
            image.setPixel(sf::Vector2u(x, y),
                           sf::Color(255, 255, 255, (std::uint8_t)(value * value * 255.0f)));
        }
    }

    if (lightTexture.loadFromImage(image)) {
        lightTexture.setSmooth(true);
        lightReady = true;
    }
}

void Renderer::ensureScanTexture() {
    if (scanReady) { return; }

    sf::Image image(sf::Vector2u(4u, 4u), sf::Color(0, 0, 0, 0));
    for (unsigned int x = 0; x < 4u; x = x + 1) {
        image.setPixel(sf::Vector2u(x, 3u), sf::Color(0, 0, 0, 26));
    }
    if (scanTexture.loadFromImage(image)) {
        scanTexture.setRepeated(true);
        scanTexture.setSmooth(false);
        scanReady = true;
    }
}

void Renderer::drawSoftLight(sf::RenderTarget& window, sf::Vector2f centre, float radius,
                             sf::Color colour, float strength) {
    if (strength <= 0.0f || radius <= 0.0f) { return; }
    ensureLightTexture();
    if (!lightReady) { return; }

    float scale = radius / 256.0f;
    sf::Sprite pool(lightTexture);
    pool.setOrigin(sf::Vector2f(256.0f, 256.0f));
    pool.setScale(sf::Vector2f(scale, scale));
    pool.setPosition(centre);
    pool.setColor(Theme::withAlpha(colour, strength));
    window.draw(pool);
}

void Renderer::drawGlowAt(sf::RenderTarget& window, sf::Vector2f centre, float radius,
                          sf::Color colour, float strength) {
    // The same sprite, drawn tighter and brighter. A halo on a district is only a small
    // pool of light with a shorter reach.
    drawSoftLight(window, centre, radius * 2.6f, colour, strength * 0.60f);
}

void Renderer::drawRoundedRect(sf::RenderTarget& window, sf::Vector2f position,
                               sf::Vector2f size, float radius, sf::Color fill,
                               sf::Color outline, float thickness) {
    if (radius < 0.5f || size.x < radius * 2.0f || size.y < radius * 2.0f) {
        sf::RectangleShape plain(size);
        plain.setPosition(position);
        plain.setFillColor(fill);
        plain.setOutlineColor(outline);
        plain.setOutlineThickness(thickness);
        window.draw(plain);
        return;
    }

    // Ten points per corner rather than six. At six the arc is visibly a chamfer
    // once the picture is magnified to full HD; at ten it reads as a curve.
    const int perCorner = 10;
    sf::ConvexShape shape;
    shape.setPointCount(perCorner * 4);

    // Corner centres, clockwise from the top left.
    float cx[4];
    float cy[4];
    cx[0] = position.x + radius;            cy[0] = position.y + radius;
    cx[1] = position.x + size.x - radius;   cy[1] = position.y + radius;
    cx[2] = position.x + size.x - radius;   cy[2] = position.y + size.y - radius;
    cx[3] = position.x + radius;            cy[3] = position.y + size.y - radius;

    const float quarter = 1.5707963f;
    int index = 0;
    for (int corner = 0; corner < 4; corner = corner + 1) {
        float base = quarter * (float)corner - 3.1415927f;
        for (int step = 0; step < perCorner; step = step + 1) {
            float angle = base + quarter * ((float)step / (float)(perCorner - 1));
            shape.setPoint((std::size_t)index,
                           sf::Vector2f(cx[corner] + std::cos(angle) * radius,
                                        cy[corner] + std::sin(angle) * radius));
            index = index + 1;
        }
    }

    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thickness);
    window.draw(shape);
}

// The night city, burning somewhere out of frame.
//
// Five layers, back to front: a vertical gradient, three slow pools of light, a flickering
// fire glow along the bottom, a field of rising embers, and the vignette. Every one of them
// is driven by `now` and by the particle's own index, never by a random number generator -
// so the backdrop moves, but two runs of the game move identically and a screenshot taken
// today can be compared with one taken last week.
// sf::Vertex is an aggregate in SFML 3 - it has no two-argument constructor - and brace
// initialisation inside an append() call reads badly, so one small helper makes the
// vertex arrays below legible. A file-static function, not a global variable.
static sf::Vertex lineVertex(sf::Vector2f position, sf::Color colour) {
    sf::Vertex v;
    v.position = position;
    v.color = colour;
    return v;
}

// The abstract network that sits behind every screen.
//
// Eighteen nodes and the links between them, positioned from each node's index rather
// than from a random number generator - so the same city sits behind the game on every
// run, and a screenshot taken today can be compared with one taken last week. Pulses
// travel the links at their own speeds. It is drawn very dim on purpose: this is the
// world the interface lives in, not something the player is meant to read.
void Renderer::drawNetworkField(sf::RenderTarget& window, float left, float width,
                                float height) {
    const int nodeCount = 18;
    float nx[18];
    float ny[18];

    for (int i = 0; i < nodeCount; i = i + 1) {
        float a = (float)i * 2.39996f;                       // golden angle, so no clumps
        float spread = 0.18f + 0.82f * std::fmod((float)i * 0.6180339f, 1.0f);
        nx[i] = left + width * (0.06f + 0.88f * std::fmod((float)i * 0.3819f + 0.13f, 1.0f));
        ny[i] = height * (0.05f + 0.90f * spread);
        // A slow independent drift, a few units only.
        nx[i] = nx[i] + 9.0f * std::sin(now * 0.07f + a);
        ny[i] = ny[i] + 7.0f * std::cos(now * 0.055f + a * 1.7f);
    }

    // Links: each node reaches to the two nodes a fixed stride away, which produces a
    // connected web without needing a table of pairs.
    sf::VertexArray links(sf::PrimitiveType::Lines);
    for (int i = 0; i < nodeCount; i = i + 1) {
        for (int s = 1; s <= 2; s = s + 1) {
            int j = (i + s * 5) % nodeCount;
            if (j == i) { continue; }
            sf::Color dim = Theme::withAlpha(Theme::electric(), 0.055f);
            links.append(lineVertex(sf::Vector2f(nx[i], ny[i]), dim));
            links.append(lineVertex(sf::Vector2f(nx[j], ny[j]), dim));
        }
    }
    window.draw(links);

    // A pulse running along a link now and then. One lit packet at a time per link, with
    // the link index setting both its speed and its phase, so they never march in step.
    for (int i = 0; i < nodeCount; i = i + 1) {
        int j = (i + 5) % nodeCount;
        float speed = 0.055f + std::fmod((float)i * 0.0173f, 0.075f);
        float travel = std::fmod(now * speed + (float)i * 0.137f, 1.0f);

        // Only lit for part of its journey, so the field is not uniformly busy.
        float lit = 1.0f - std::fabs(travel - 0.5f) * 2.0f;
        if (lit <= 0.02f) { continue; }

        float px = nx[i] + (nx[j] - nx[i]) * travel;
        float py = ny[i] + (ny[j] - ny[i]) * travel;

        // Drawn as a small disc rather than as a soft-light sprite. A pulse is three
        // pixels across; a 26-unit sprite blends a region hundreds of times that area,
        // eighteen times a frame, at full HD, for a difference nobody can see.
        sf::CircleShape packet(2.6f);
        packet.setPointCount(10);
        packet.setOrigin(sf::Vector2f(2.6f, 2.6f));
        packet.setPosition(sf::Vector2f(px, py));
        packet.setFillColor(Theme::withAlpha(Theme::accent(), 0.42f * lit));
        window.draw(packet);
    }

    // The nodes themselves: a dim dot, breathing, with the occasional one lit brighter.
    for (int i = 0; i < nodeCount; i = i + 1) {
        float breath = Theme::pulse(now, 0.05f + std::fmod((float)i * 0.011f, 0.05f));
        bool lively = (i % 5) == 0;
        float alpha = (lively ? 0.26f : 0.12f) * (0.55f + 0.45f * breath);
        sf::Color colour = lively ? Theme::accent() : Theme::electric();

        if (lively) {
            drawSoftLight(window, sf::Vector2f(nx[i], ny[i]), 26.0f, colour, alpha * 0.5f);
        }
        sf::CircleShape dot(2.2f);
        dot.setPointCount(12);
        dot.setOrigin(sf::Vector2f(2.2f, 2.2f));
        dot.setPosition(sf::Vector2f(nx[i], ny[i]));
        dot.setFillColor(Theme::withAlpha(colour, alpha + 0.10f));
        window.draw(dot);

        // A ring around the lit ones, so a few nodes read as instrumented.
        if (lively) {
            sf::CircleShape ring(7.0f);
            ring.setPointCount(24);
            ring.setOrigin(sf::Vector2f(7.0f, 7.0f));
            ring.setPosition(sf::Vector2f(nx[i], ny[i]));
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(Theme::withAlpha(colour, alpha * 0.8f));
            ring.setOutlineThickness(1.0f);
            window.draw(ring);
        }
    }
}

// The operations terminal this game is played on.
//
// Eight layers, back to front: the gradient, two cold pools of light, the technical grid
// with its coordinate ticks, the network field, a scan sweep, scan lines, digital noise
// and the vignette. Every one is driven by `now` and by its own index, never by a random
// number generator, so the backdrop moves but two runs of the game move identically.
//
// The whole thing is deliberately quiet. It is the room the interface stands in.
void Renderer::drawBackdrop(sf::RenderTarget& window) {
    const float left   = Theme::stageLeft();
    const float width  = Theme::stageWidth();
    const float right  = left + width;
    const float height = Theme::layoutHeight();

    // --- 1. the base gradient ----------------------------------------------------------
    // One quad with a colour at each corner, interpolated by the hardware. Stacked flat
    // rectangles also make a gradient, and that is how this started, but the steps are
    // countable once the picture is magnified to full HD. A quad has no steps in it.
    {
        sf::VertexArray sky(sf::PrimitiveType::TriangleStrip, 4);
        sky[0].position = sf::Vector2f(left,  0.0f);   sky[0].color = Theme::backdropTop();
        sky[1].position = sf::Vector2f(right, 0.0f);   sky[1].color = Theme::backdropTop();
        sky[2].position = sf::Vector2f(left,  height); sky[2].color = Theme::backdropBottom();
        sky[3].position = sf::Vector2f(right, height); sky[3].color = Theme::backdropBottom();
        window.draw(sky);
    }

    // --- 2. two cold pools of light, drifting -------------------------------------------
    // Cyan low and left, violet high and right, on periods that do not divide into one
    // another so the pattern they make together never quite repeats inside a sitting.
    drawSoftLight(window,
                  sf::Vector2f(250.0f + 110.0f * std::sin(now * 0.041f),
                               600.0f + 60.0f * std::cos(now * 0.033f)),
                  470.0f, sf::Color(0, 140, 190),
                  0.21f + 0.06f * Theme::pulse(now, 0.031f));
    drawSoftLight(window,
                  sf::Vector2f(1010.0f + 120.0f * std::cos(now * 0.029f),
                               230.0f + 80.0f * std::sin(now * 0.047f)),
                  430.0f, sf::Color(104, 62, 198),
                  0.19f + 0.06f * Theme::pulse(now, 0.023f));

    // --- 3. the technical grid ----------------------------------------------------------
    // Minor lines every 40 units, a brighter one every fourth. Drawn as a single vertex
    // array rather than a few dozen rectangles: one draw call instead of seventy.
    {
        const float cell = 40.0f;
        float drift = std::fmod(now * 2.6f, cell);
        sf::VertexArray grid(sf::PrimitiveType::Lines);

        int column = 0;
        for (float x = left - cell + drift; x < right + cell; x = x + cell) {
            bool major = (column % 4) == 0;
            sf::Color c = Theme::withAlpha(sf::Color(84, 140, 190), major ? 0.050f : 0.022f);
            grid.append(lineVertex(sf::Vector2f(x, 0.0f), c));
            grid.append(lineVertex(sf::Vector2f(x, height), c));
            column = column + 1;
        }
        int row = 0;
        for (float y = 0.0f; y < height + cell; y = y + cell) {
            bool major = (row % 4) == 0;
            sf::Color c = Theme::withAlpha(sf::Color(84, 140, 190), major ? 0.045f : 0.020f);
            grid.append(lineVertex(sf::Vector2f(left, y), c));
            grid.append(lineVertex(sf::Vector2f(right, y), c));
            row = row + 1;
        }
        window.draw(grid);
    }

    // --- 4. the network ------------------------------------------------------------------
    drawNetworkField(window, left, width, height);

    // --- 5. a scan sweep ------------------------------------------------------------------
    // A soft bright band travelling down the screen, once every twenty-two seconds. Rare
    // enough that it reads as the system doing something rather than as an animation.
    {
        float cycle = std::fmod(now, 22.0f) / 22.0f;
        float band = cycle * (height + 240.0f) - 120.0f;
        const float reach = 110.0f;

        sf::VertexArray sweep(sf::PrimitiveType::TriangleStrip, 6);
        sf::Color edge = Theme::withAlpha(Theme::accent(), 0.0f);
        sf::Color core = Theme::withAlpha(Theme::accent(), 0.030f);
        sweep[0].position = sf::Vector2f(left,  band - reach); sweep[0].color = edge;
        sweep[1].position = sf::Vector2f(right, band - reach); sweep[1].color = edge;
        sweep[2].position = sf::Vector2f(left,  band);         sweep[2].color = core;
        sweep[3].position = sf::Vector2f(right, band);         sweep[3].color = core;
        sweep[4].position = sf::Vector2f(left,  band + reach); sweep[4].color = edge;
        sweep[5].position = sf::Vector2f(right, band + reach); sweep[5].color = edge;
        window.draw(sweep);

        sf::RectangleShape line(sf::Vector2f(width, 1.0f));
        line.setPosition(sf::Vector2f(left, band));
        line.setFillColor(Theme::withAlpha(Theme::accent(), 0.055f));
        window.draw(line);
    }

    // --- 6. scan lines ----------------------------------------------------------------
    // The texture of a cheap display: one dark row in every four. Drawn as a single
    // repeating texture stretched over the stage. Two hundred thin lines produce the
    // same picture and measured three milliseconds of an eight millisecond frame, which
    // is what a thin blended quad costs under 8x multisampling, two hundred times over.
    {
        ensureScanTexture();
        if (scanReady) {
            sf::Sprite lines(scanTexture);
            lines.setTextureRect(sf::IntRect({0, 0}, {(int)width, (int)height}));
            lines.setPosition(sf::Vector2f(left, 0.0f));
            window.draw(lines);
        }
    }

    // --- 7. digital noise ----------------------------------------------------------------
    // Forty specks, each appearing and vanishing on its own clock. Their positions jump
    // between a small set of places rather than being random, which keeps the whole
    // backdrop reproducible while still looking like interference.
    {
        const int specks = 40;
        for (int i = 0; i < specks; i = i + 1) {
            float tick = std::floor(now * (0.8f + std::fmod((float)i * 0.07f, 1.6f))
                                    + (float)i);
            float sx = std::fmod(tick * 97.31f + (float)i * 41.7f, 1.0f);
            float sy = std::fmod(tick * 57.73f + (float)i * 13.1f, 1.0f);
            float life = std::fmod(now * 1.7f + (float)i * 0.31f, 1.0f);
            if (life > 0.30f) { continue; }

            sf::RectangleShape speck(sf::Vector2f(2.0f, 1.0f));
            speck.setPosition(sf::Vector2f(left + sx * width, sy * height));
            speck.setFillColor(Theme::withAlpha(Theme::accent(), 0.11f * (1.0f - life / 0.30f)));
            window.draw(speck);
        }
    }

    // --- 8. vignette ---------------------------------------------------------------------
    // Four gradient strips, transparent on the inside edge and dark on the outside, so the
    // corners - where two strips overlap - come out darkest, which is what a vignette wants.
    {
        const float depth = 200.0f;
        const sf::Color clear = sf::Color(0, 0, 0, 0);
        const sf::Color dark  = sf::Color(0, 0, 0, 132);

        float ox[4][2] = { { left, right }, { left, right }, { left, left }, { right, right } };
        float oy[4][2] = { { 0.0f, 0.0f }, { height, height }, { 0.0f, height }, { 0.0f, height } };
        float ix[4][2] = { { left, right }, { left, right },
                           { left + depth, left + depth }, { right - depth, right - depth } };
        float iy[4][2] = { { depth, depth }, { height - depth, height - depth },
                           { 0.0f, height }, { 0.0f, height } };

        for (int side = 0; side < 4; side = side + 1) {
            sf::VertexArray edge(sf::PrimitiveType::TriangleStrip, 4);
            edge[0].position = sf::Vector2f(ox[side][0], oy[side][0]); edge[0].color = dark;
            edge[1].position = sf::Vector2f(ox[side][1], oy[side][1]); edge[1].color = dark;
            edge[2].position = sf::Vector2f(ix[side][0], iy[side][0]); edge[2].color = clear;
            edge[3].position = sf::Vector2f(ix[side][1], iy[side][1]); edge[3].color = clear;
            window.draw(edge);
        }
    }
}

void Renderer::drawChamfer(sf::RenderTarget& window, sf::Vector2f position,
                           sf::Vector2f size, float cut, sf::Color fill,
                           sf::Color outline, float thickness) {
    if (cut < 0.5f || size.x < cut * 2.0f || size.y < cut * 2.0f) {
        sf::RectangleShape plain(size);
        plain.setPosition(position);
        plain.setFillColor(fill);
        plain.setOutlineColor(outline);
        plain.setOutlineThickness(thickness);
        window.draw(plain);
        return;
    }

    // Eight points: each corner becomes a short 45 degree bevel.
    float l = position.x;
    float r = position.x + size.x;
    float tp = position.y;
    float bt = position.y + size.y;

    sf::ConvexShape shape;
    shape.setPointCount(8);
    shape.setPoint(0, sf::Vector2f(l + cut, tp));
    shape.setPoint(1, sf::Vector2f(r - cut, tp));
    shape.setPoint(2, sf::Vector2f(r, tp + cut));
    shape.setPoint(3, sf::Vector2f(r, bt - cut));
    shape.setPoint(4, sf::Vector2f(r - cut, bt));
    shape.setPoint(5, sf::Vector2f(l + cut, bt));
    shape.setPoint(6, sf::Vector2f(l, bt - cut));
    shape.setPoint(7, sf::Vector2f(l, tp + cut));
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thickness);
    window.draw(shape);
}

void Renderer::drawCorners(sf::RenderTarget& window, sf::Vector2f position,
                           sf::Vector2f size, float length, sf::Color colour,
                           float thickness) {
    float l = position.x;
    float r = position.x + size.x;
    float tp = position.y;
    float bt = position.y + size.y;

    // Two arms per corner, eight marks in all. Written as a table rather than eight
    // near-identical blocks, because eight near-identical blocks is where a typo hides.
    float x[8];  float y[8];  float w[8];  float h[8];
    x[0] = l;              y[0] = tp;              w[0] = length;    h[0] = thickness;
    x[1] = l;              y[1] = tp;              w[1] = thickness; h[1] = length;
    x[2] = r - length;     y[2] = tp;              w[2] = length;    h[2] = thickness;
    x[3] = r - thickness;  y[3] = tp;              w[3] = thickness; h[3] = length;
    x[4] = l;              y[4] = bt - thickness;  w[4] = length;    h[4] = thickness;
    x[5] = l;              y[5] = bt - length;     w[5] = thickness; h[5] = length;
    x[6] = r - length;     y[6] = bt - thickness;  w[6] = length;    h[6] = thickness;
    x[7] = r - thickness;  y[7] = bt - length;     w[7] = thickness; h[7] = length;

    for (int i = 0; i < 8; i = i + 1) {
        sf::RectangleShape arm(sf::Vector2f(w[i], h[i]));
        arm.setPosition(sf::Vector2f(x[i], y[i]));
        arm.setFillColor(colour);
        window.draw(arm);
    }
}

// Every surface in the game is drawn by this one function - the menu rows, the mission
// cards, the canvas, the state panel and the result sheet - which is what keeps them
// looking like parts of the same machine rather than five separately designed boxes.
// The signature has not changed, so every existing call site picked up the new look
// without being touched.
void Renderer::drawCard(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                        sf::Color fill, sf::Color edge, float edgeWidth, float glow) {
    const float cut = 11.0f;

    // A shadow underneath, offset downward, so the panel sits on the backdrop instead of
    // floating in front of it with nothing holding it there.
    for (int i = 4; i >= 1; i = i - 1) {
        float spread = (float)i * 2.2f;
        drawChamfer(window,
                    sf::Vector2f(position.x - spread * 0.5f, position.y + 2.0f + spread * 0.5f),
                    sf::Vector2f(size.x + spread, size.y + spread),
                    cut + spread * 0.4f,
                    Theme::withAlpha(sf::Color(0, 0, 0), 0.07f),
                    sf::Color::Transparent, 0.0f);
    }

    if (glow > 0.0f) {
        for (int i = 4; i >= 1; i = i - 1) {
            float grow = (float)i * 3.0f;
            drawChamfer(window,
                        sf::Vector2f(position.x - grow, position.y - grow),
                        sf::Vector2f(size.x + grow * 2.0f, size.y + grow * 2.0f),
                        cut + grow * 0.6f,
                        Theme::withAlpha(edge, glow * 0.05f * (float)(5 - i)),
                        sf::Color::Transparent, 0.0f);
        }
    }

    drawChamfer(window, position, size, cut, fill, edge, edgeWidth);

    // A short accent bar on the top edge, starting past the bevel. One lit segment on an
    // otherwise dim border is the whole of the neon budget for a panel: enough to say the
    // surface is powered, not enough to compete with the graph.
    float barWidth = size.x * 0.22f;
    if (barWidth > 86.0f) { barWidth = 86.0f; }
    if (barWidth > 8.0f) {
        sf::RectangleShape bar(sf::Vector2f(barWidth, 2.0f));
        bar.setPosition(sf::Vector2f(position.x + cut + 2.0f, position.y - 1.0f));
        bar.setFillColor(Theme::withAlpha(edge, glow > 0.0f ? 0.95f : 0.55f));
        window.draw(bar);
    }

    // Registration brackets, dim. They are what make a panel look aimed rather than placed.
    if (size.x > 60.0f && size.y > 40.0f) {
        drawCorners(window, sf::Vector2f(position.x + 4.0f, position.y + 4.0f),
                    sf::Vector2f(size.x - 8.0f, size.y - 8.0f), 9.0f,
                    Theme::withAlpha(edge, glow > 0.0f ? 0.85f : 0.40f), 1.0f);
    }

    // A highlight along the top, so the surface reads as lit from above.
    sf::RectangleShape sheen(sf::Vector2f(size.x - cut * 2.0f, 1.0f));
    sheen.setPosition(sf::Vector2f(position.x + cut, position.y + 1.0f));
    sheen.setFillColor(Theme::withAlpha(sf::Color(255, 255, 255), 0.05f));
    window.draw(sheen);
}

void Renderer::drawCanvasFrame(sf::RenderTarget& window, const std::string& heading,
                               const std::string& prompt) {
    // Slightly transparent, so the drifting lights behind it stay faintly visible and
    // the canvas reads as a pane over the city rather than a hole cut out of it.
    drawCard(window, sf::Vector2f(12.0f, 32.0f),
             sf::Vector2f(Theme::canvasWidth() - 24.0f, 756.0f),
             sf::Color(16, 20, 29, 214), Theme::panelEdge(), 1.0f, 0.0f);

    // A live indicator, blinking slowly, at the right of the heading line. The canvas is
    // the one part of the game that is actually executing something, and this says so.
    {
        float blink = 0.35f + 0.65f * Theme::pulse(now, 0.45f);
        float right = Theme::canvasWidth() - 36.0f;
        std::string tag = "LIVE";
        float tagWidth = displayWidth(tag, 11u, 2.0f);
        drawDisplay(window, tag, right - tagWidth, 45.0f, 11u,
                    Theme::withAlpha(Theme::good(), 0.55f + 0.45f * blink), 2.0f);

        sf::CircleShape pip(3.0f);
        pip.setPointCount(14);
        pip.setOrigin(sf::Vector2f(3.0f, 3.0f));
        pip.setPosition(sf::Vector2f(right - tagWidth - 11.0f, 51.0f));
        pip.setFillColor(Theme::withAlpha(Theme::good(), blink));
        window.draw(pip);
    }

    // A rule under the heading. A small thing, but it gives the column a top edge to
    // hang from instead of text starting in mid-air.
    sf::RectangleShape rule(sf::Vector2f(Theme::canvasWidth() - 48.0f, 1.0f));
    rule.setPosition(sf::Vector2f(24.0f, 64.0f));
    rule.setFillColor(Theme::withAlpha(Theme::accent(), 0.30f));
    window.draw(rule);

    sf::RectangleShape tick(sf::Vector2f(3.0f, 20.0f));
    tick.setPosition(sf::Vector2f(24.0f, 42.0f));
    tick.setFillColor(Theme::accent());
    window.draw(tick);

    drawDisplay(window, heading, 36.0f, 42.0f, 17u, Theme::accent(), 2.0f);
    drawWrapped(window, prompt, 24.0f, 70.0f, Theme::canvasWidth() - 90.0f, 15u,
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
            // Weights and capacities are numbers the player compares against each other,
            // so they are set in the fixed-width face: the digits then line up column for
            // column wherever two plates sit near one another.
            float w = monoWidth(label, 13u);
            drawChamfer(window, sf::Vector2f(midX - w / 2.0f - 7.0f, midY - 11.0f),
                        sf::Vector2f(w + 14.0f, 20.0f), 4.0f,
                        sf::Color(10, 18, 28, 238),
                        Theme::withAlpha(colour, state == VisState::UNUSED ? 0.55f : 0.95f),
                        1.0f);
            drawMono(window, label, midX - w / 2.0f, midY - 9.0f, 13u,
                     state == VisState::UNUSED ? Theme::textPrimary() : colour);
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

        // A district is drawn as an instrument, in three parts.
        //
        // The body is a dark disc with the state's colour as its outline - the hit test
        // is radial, so the shape stays a circle whatever else changes about it. Inside
        // it sits a faint second ring, which gives the disc depth without adding another
        // colour. Outside it, on the one district the algorithm is examining, four short
        // ticks turn slowly: the eye finds that district instantly on a dense graph, and
        // it finds it by movement and by shape, not only by the fact that it is gold.
        sf::CircleShape disc(radius + grow);
        disc.setPointCount(72);
        disc.setOrigin(sf::Vector2f(radius + grow, radius + grow));
        disc.setPosition(sf::Vector2f(vertex.x, vertex.y));
        disc.setFillColor(sf::Color(11, 20, 31, 248));
        disc.setOutlineColor(colour);
        disc.setOutlineThickness(Theme::vertexOutline(state));
        window.draw(disc);

        {
            float inner = radius + grow - 5.0f;
            sf::CircleShape bezel(inner);
            bezel.setPointCount(48);
            bezel.setOrigin(sf::Vector2f(inner, inner));
            bezel.setPosition(sf::Vector2f(vertex.x, vertex.y));
            bezel.setFillColor(sf::Color::Transparent);
            bezel.setOutlineColor(Theme::withAlpha(colour, 0.22f));
            bezel.setOutlineThickness(1.0f);
            window.draw(bezel);
        }

        if (state == VisState::CURRENT) {
            float spin = now * 0.6f;
            for (int t = 0; t < 4; t = t + 1) {
                float angle = spin + (float)t * 1.5707963f;
                float r0 = radius + grow + 5.0f;
                float r1 = radius + grow + 11.0f;
                sf::VertexArray tickMark(sf::PrimitiveType::Lines, 2);
                tickMark[0].position = sf::Vector2f(vertex.x + std::cos(angle) * r0,
                                                    vertex.y + std::sin(angle) * r0);
                tickMark[1].position = sf::Vector2f(vertex.x + std::cos(angle) * r1,
                                                    vertex.y + std::sin(angle) * r1);
                tickMark[0].color = Theme::withAlpha(colour, 0.85f);
                tickMark[1].color = Theme::withAlpha(colour, 0.15f);
                window.draw(tickMark);
            }
        }

        // The player's pick: a ring outside the state outline, so the two never compete.
        int mark = (v < overlay.vertexMark.size()) ? overlay.vertexMark.at(v) : -1;
        if (mark >= 0) {
            float ringRadius = radius + 5.0f + 0.9f * Theme::pulse(now, 0.4f);
            sf::CircleShape ring(ringRadius);
            ring.setPointCount(72);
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
                        state == VisState::UNUSED ? Theme::textPrimary()
                                                  : Theme::mix(Theme::textPrimary(), colour, 0.35f));

        // The state badge rides in a small cap just outside the disc. In a cap rather
        // than loose, because a bare "-" beside a circle reads as a stray mark; the same
        // "-" in a bordered box reads as a label.
        std::string badge = Theme::stateBadge(state);
        if (badge.size() > 0) {
            float bw = monoWidth(badge, 12u) + 9.0f;
            if (bw < 16.0f) { bw = 16.0f; }
            drawChamfer(window, sf::Vector2f(vertex.x + radius + 9.0f, vertex.y - 8.0f),
                        sf::Vector2f(bw, 16.0f), 3.0f,
                        Theme::withAlpha(colour, 0.15f), Theme::withAlpha(colour, 0.8f), 1.0f);
            drawMono(window, badge, vertex.x + radius + 13.0f, vertex.y - 8.0f, 12u, colour);
        }

        if (overlay.vertexOrder.size() > v && overlay.vertexOrder.at(v) >= 0
            && overlay.showOrderNumbers) {
            std::string order = TextUtil::fromInt(overlay.vertexOrder.at(v) + 1);
            float ow = monoWidth(order, 12u) + 12.0f;
            drawChamfer(window, sf::Vector2f(vertex.x - ow / 2.0f, vertex.y + radius + 4.0f),
                        sf::Vector2f(ow, 16.0f), 3.0f,
                        sf::Color(10, 18, 28, 240),
                        Theme::withAlpha(Theme::accent(), 0.8f), 1.0f);
            drawMono(window, order, vertex.x - ow / 2.0f + 6.0f, vertex.y + radius + 4.0f,
                     12u, Theme::accent());
        }
    }
}

void Renderer::drawLegend(sf::RenderTarget& window, float x, float y) {
    // The key sits on its own small slab, so it reads as a reference card laid on the
    // canvas rather than as text floating over the graph.
    drawChamfer(window, sf::Vector2f(x - 12.0f, y - 10.0f), sf::Vector2f(232.0f, 144.0f),
                7.0f, sf::Color(10, 17, 27, 216),
                Theme::withAlpha(Theme::panelEdge(), 0.85f), 1.0f);

    sf::RectangleShape tick(sf::Vector2f(2.0f, 10.0f));
    tick.setPosition(sf::Vector2f(x, y + 2.0f));
    tick.setFillColor(Theme::withAlpha(Theme::accent(), 0.85f));
    window.draw(tick);
    drawDisplay(window, "KEY", x + 9.0f, y, 11u, Theme::textMuted(), 2.0f);
    drawText(window, "colour is never the only cue", x + 42.0f, y - 1.0f, 11u,
             Theme::withAlpha(Theme::textMuted(), 0.75f));

    float cursorY = y + 18.0f;
    for (int state = VisState::UNUSED; state <= VisState::REJECTED; state = state + 1) {
        sf::Color colour = Theme::stateColour(state);
        drawStyledLine(window, sf::Vector2f(x, cursorY + 8.0f),
                       sf::Vector2f(x + 30.0f, cursorY + 8.0f), colour,
                       Theme::stateLineWidth(state), Theme::stateLineStyle(state));

        // The badge in its own small cap, so the second cue is as legible in the key as
        // it is on the graph.
        std::string badge = Theme::stateBadge(state);
        if (badge.size() > 0) {
            drawChamfer(window, sf::Vector2f(x + 38.0f, cursorY + 1.0f),
                        sf::Vector2f(20.0f, 15.0f), 3.0f,
                        Theme::withAlpha(colour, 0.14f), Theme::withAlpha(colour, 0.7f), 1.0f);
            drawMono(window, badge, x + 43.0f, cursorY + 1.0f, 11u, colour);
        }
        drawText(window, Theme::stateName(state), x + 64.0f, cursorY, 13u, colour);
        cursorY = cursorY + 20.0f;
    }
}

} // namespace vh
