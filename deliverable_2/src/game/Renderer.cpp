#include "game/Renderer.h"
#include "core/TextUtil.h"
#include <cmath>
#include <cstdio>

namespace vh {

Renderer::Renderer()
    : lightReady(false), fontReady(false), monoReady(false), now(0.0f) {}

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
void Renderer::drawBackdrop(sf::RenderTarget& window) {
    const float left   = Theme::stageLeft();
    const float width  = Theme::stageWidth();
    const float right  = left + width;
    const float height = Theme::layoutHeight();

    // --- 1. the base gradient ----------------------------------------------------------
    // One quad with a colour at each corner, interpolated by the hardware. Stacking sixty-
    // four flat rectangles also makes a gradient, and that is how this started, but across
    // eight hundred units the steps are countable once the whole picture is magnified to
    // full HD. A quad has no steps in it at all, and costs one draw instead of sixty-four.
    {
        sf::VertexArray sky(sf::PrimitiveType::TriangleStrip, 4);
        sky[0].position = sf::Vector2f(left,  0.0f);   sky[0].color = Theme::backdropTop();
        sky[1].position = sf::Vector2f(right, 0.0f);   sky[1].color = Theme::backdropTop();
        sky[2].position = sf::Vector2f(left,  height); sky[2].color = Theme::backdropBottom();
        sky[3].position = sf::Vector2f(right, height); sky[3].color = Theme::backdropBottom();
        window.draw(sky);
    }

    // --- 2. pools of light, drifting ----------------------------------------------------
    // Three of them, on circular paths of different sizes and periods, so the pattern they
    // make together never quite repeats inside a sitting.
    drawSoftLight(window,
                  sf::Vector2f(230.0f + 90.0f * std::sin(now * 0.07f),
                               620.0f + 50.0f * std::cos(now * 0.05f)),
                  440.0f, sf::Color(214, 102, 38),
                  0.30f + 0.10f * Theme::pulse(now, 0.045f));
    drawSoftLight(window,
                  sf::Vector2f(980.0f + 110.0f * std::cos(now * 0.043f),
                               250.0f + 70.0f * std::sin(now * 0.061f)),
                  400.0f, sf::Color(48, 96, 190),
                  0.24f + 0.08f * Theme::pulse(now, 0.037f));
    drawSoftLight(window,
                  sf::Vector2f(660.0f + 150.0f * std::sin(now * 0.029f), height + 40.0f),
                  540.0f, sf::Color(226, 132, 44),
                  0.26f + 0.10f * Theme::pulse(now, 0.071f));

    // --- 3. the fire along the bottom ---------------------------------------------------
    // Three layers of flame, each a single triangle strip across the stage. The lower edge
    // sits on the bottom of the screen and is hot and opaque; the upper edge is transparent
    // and rides on three sine waves whose wavelengths do not divide into one another, so the
    // ridge reshapes as it travels instead of sliding along unchanged. Flat horizontal bands
    // - which is what this was - read as a glow. A moving ridge reads as fire.
    const int columns = 72;
    for (int layer = 0; layer < 3; layer = layer + 1) {
        float reach = 150.0f + (float)layer * 66.0f;
        float speed = 0.85f + (float)layer * 0.34f;
        float alpha = 0.17f - 0.045f * (float)layer;

        sf::VertexArray flame(sf::PrimitiveType::TriangleStrip,
                              (std::size_t)(columns + 1) * 2);
        for (int i = 0; i <= columns; i = i + 1) {
            float x = left + width * (float)i / (float)columns;
            float ridge = 0.56f
                        + 0.26f * std::sin(x * 0.0131f + now * speed * 1.7f + (float)layer)
                        + 0.14f * std::sin(x * 0.0372f - now * speed * 2.6f)
                        + 0.09f * std::sin(x * 0.0719f + now * speed * 4.3f);
            float top = height - reach * ridge;

            std::size_t k = (std::size_t)i * 2;
            flame[k].position     = sf::Vector2f(x, top);
            flame[k].color        = Theme::withAlpha(sf::Color(252, 202, 104), 0.0f);
            flame[k + 1].position = sf::Vector2f(x, height);
            flame[k + 1].color    = Theme::withAlpha(sf::Color(234, 104, 32), alpha);
        }
        window.draw(flame);
    }

    // A flicker over the whole flame, on two unrelated periods. One wave is a pulse; two
    // stop the eye finding the beat.
    {
        float flicker = 0.34f
                      + 0.13f * std::sin(now * 2.7f)
                      + 0.08f * std::sin(now * 6.1f);
        sf::VertexArray heat(sf::PrimitiveType::TriangleStrip, 4);
        heat[0].position = sf::Vector2f(left,  height - 300.0f);
        heat[1].position = sf::Vector2f(right, height - 300.0f);
        heat[2].position = sf::Vector2f(left,  height);
        heat[3].position = sf::Vector2f(right, height);
        heat[0].color = Theme::withAlpha(sf::Color(236, 118, 36), 0.0f);
        heat[1].color = heat[0].color;
        heat[2].color = Theme::withAlpha(sf::Color(236, 118, 36), 0.10f * flicker);
        heat[3].color = heat[2].color;
        window.draw(heat);
    }

    // --- 4. embers ----------------------------------------------------------------------
    // Each rises at its own speed, sways on its own sine, and burns out towards the top.
    // The larger ones carry a halo; giving every ember one costs several hundred draws a
    // frame and looks worse, because nothing stands out when everything glows.
    const int emberCount = 92;
    for (int i = 0; i < emberCount; i = i + 1) {
        float lane   = std::fmod((float)i * 97.137f, 1.0f);
        float offset = std::fmod((float)i * 41.731f, 1.0f);
        float speed  = 14.0f + std::fmod((float)i * 13.7f, 30.0f);
        float life   = std::fmod(offset + now * speed / (height + 160.0f), 1.0f);

        float y = height + 60.0f - life * (height + 160.0f);
        float sway = 26.0f * std::sin(now * (0.5f + std::fmod((float)i * 0.37f, 0.8f))
                                      + (float)i * 1.7f);
        float x = left + lane * width + sway;

        // Bright and hot low down, fading to nothing as it climbs.
        float heat = 1.0f - life;
        float flicker = 0.55f + 0.45f * std::sin(now * (3.0f + std::fmod((float)i, 5.0f))
                                                 + (float)i);
        float alpha = 0.50f * heat * heat * (0.45f + 0.55f * flicker);
        float size = 0.9f + std::fmod((float)i * 7.3f, 2.2f);

        sf::Color colour = Theme::mix(sf::Color(255, 176, 72), sf::Color(248, 96, 32),
                                      std::fmod((float)i * 0.19f, 1.0f));

        if ((i % 5) == 0 && heat > 0.35f) {
            drawGlowAt(window, sf::Vector2f(x, y), size * 2.6f, colour, alpha * 0.85f);
        }

        sf::CircleShape spark(size);
        spark.setPointCount(16);
        spark.setOrigin(sf::Vector2f(size, size));
        spark.setPosition(sf::Vector2f(x, y));
        spark.setFillColor(Theme::withAlpha(colour, alpha));
        window.draw(spark);
    }

    // --- 5. a faint map grid, scrolling very slowly --------------------------------------
    // Street blocks seen from above. Almost invisible on purpose: it gives the backdrop a
    // sense of scale without competing with the graph drawn on top of it.
    float drift = std::fmod(now * 5.0f, 80.0f);
    for (float x = left - 80.0f + drift; x < right + 80.0f; x = x + 80.0f) {
        sf::RectangleShape line(sf::Vector2f(1.0f, height));
        line.setPosition(sf::Vector2f(x, 0.0f));
        line.setFillColor(Theme::withAlpha(sf::Color(120, 150, 200), 0.022f));
        window.draw(line);
    }
    for (float y = 0.0f; y < height; y = y + 80.0f) {
        sf::RectangleShape line(sf::Vector2f(width, 1.0f));
        line.setPosition(sf::Vector2f(left, y));
        line.setFillColor(Theme::withAlpha(sf::Color(120, 150, 200), 0.018f));
        window.draw(line);
    }

    // --- 6. vignette ---------------------------------------------------------------------
    // Four gradient strips, transparent on the inside edge and dark on the outside, so the
    // corners - where two strips overlap - come out darkest, which is what a vignette wants.
    // This was twenty-six stacked rectangles per side and the steps showed.
    {
        const float depth = 190.0f;
        const sf::Color clear = sf::Color(0, 0, 0, 0);
        const sf::Color dark  = sf::Color(0, 0, 0, 122);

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

void Renderer::drawCard(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                        sf::Color fill, sf::Color edge, float edgeWidth, float glow) {
    const float radius = 9.0f;

    // A shadow underneath, offset downward. Without it a panel floats on the backdrop with
    // nothing holding it there, which is most of why the old flat rectangles looked unfinished.
    for (int i = 4; i >= 1; i = i - 1) {
        float spread = (float)i * 2.2f;
        drawRoundedRect(window,
                        sf::Vector2f(position.x - spread * 0.5f, position.y + 2.0f + spread * 0.5f),
                        sf::Vector2f(size.x + spread, size.y + spread),
                        radius + spread * 0.4f,
                        Theme::withAlpha(sf::Color(0, 0, 0), 0.055f),
                        sf::Color::Transparent, 0.0f);
    }

    if (glow > 0.0f) {
        for (int i = 4; i >= 1; i = i - 1) {
            float grow = (float)i * 3.0f;
            drawRoundedRect(window,
                            sf::Vector2f(position.x - grow, position.y - grow),
                            sf::Vector2f(size.x + grow * 2.0f, size.y + grow * 2.0f),
                            radius + grow * 0.6f,
                            Theme::withAlpha(edge, glow * 0.055f * (float)(5 - i)),
                            sf::Color::Transparent, 0.0f);
        }
    }

    drawRoundedRect(window, position, size, radius, fill, edge, edgeWidth);

    // A highlight along the top, so the surface reads as lit from above.
    sf::RectangleShape sheen(sf::Vector2f(size.x - radius * 2.0f, 1.0f));
    sheen.setPosition(sf::Vector2f(position.x + radius, position.y + 1.0f));
    sheen.setFillColor(Theme::withAlpha(sf::Color(255, 255, 255), 0.06f));
    window.draw(sheen);
}

void Renderer::drawCanvasFrame(sf::RenderTarget& window, const std::string& heading,
                               const std::string& prompt) {
    // Slightly transparent, so the drifting lights behind it stay faintly visible and
    // the canvas reads as a pane over the city rather than a hole cut out of it.
    drawCard(window, sf::Vector2f(12.0f, 32.0f),
             sf::Vector2f(Theme::canvasWidth() - 24.0f, 756.0f),
             sf::Color(16, 20, 29, 214), Theme::panelEdge(), 1.0f, 0.0f);

    // A gold rule under the heading. A small thing, but it gives the column a top edge
    // to hang from instead of text starting in mid-air.
    sf::RectangleShape rule(sf::Vector2f(Theme::canvasWidth() - 48.0f, 1.0f));
    rule.setPosition(sf::Vector2f(24.0f, 64.0f));
    rule.setFillColor(Theme::withAlpha(Theme::accent(), 0.22f));
    window.draw(rule);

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
        disc.setPointCount(72);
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
