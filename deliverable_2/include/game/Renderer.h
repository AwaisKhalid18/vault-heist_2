#ifndef VH_GAME_RENDERER_H
#define VH_GAME_RENDERER_H

#include <string>
#include <SFML/Graphics.hpp>
#include "core/Graph.h"
#include "core/AlgoTrace.h"
#include "Theme.h"
#include "CanvasOverlay.h"

// Draws the city: districts, streets, labels and the current algorithm highlights.
//
// The renderer computes nothing. It is handed an AlgoStep — which already holds a complete
// per-district and per-street state snapshot — plus whatever the player has clicked, and it
// turns those codes into shapes. That is the whole of Section 4.1's separation seen from
// this side: if the renderer had to work out which street belonged to the tree, the
// algorithm would have leaked into the interface.
//
// Section 6.3 forbids relying on colour alone, so every state is drawn with its colour, its
// line style and its badge together.

namespace vh {

class Renderer {
public:
    Renderer();

    // Looks for assets/font.ttf first, then falls back to a system face. Returns false if
    // no face could be opened at all, which the caller reports rather than crashing on.
    bool loadFont();
    const sf::Font& font() const { return typeface; }
    bool hasFont() const { return fontReady; }

    // Seconds since the game started. Everything that moves reads this, so the whole
    // interface animates from one clock and the screenshot mode can freeze it by passing
    // a constant - which is what keeps the captured screens reproducible.
    void setTime(float seconds) { now = seconds; }
    float time() const { return now; }

    // The night-city gradient, its vignette and the drifting lights.
    void drawBackdrop(sf::RenderTarget& window);

    // A rounded-feeling raised card. Used by the menu, the map and the result sheet so
    // they share one surface treatment instead of three.
    void drawCard(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                  sf::Color fill, sf::Color edge, float edgeWidth, float glow);

    // A soft halo, for anything that should look lit rather than filled.
    void drawGlowAt(sf::RenderTarget& window, sf::Vector2f centre, float radius,
                    sf::Color colour, float strength);

    // A wide, very soft pool of light. Same idea as drawGlowAt but with many more, much
    // fainter rings, which is what makes it read as light in the air rather than a disc.
    void drawSoftLight(sf::RenderTarget& window, sf::Vector2f centre, float radius,
                       sf::Color colour, float strength);

    // SFML has no rounded rectangle, so one is built from a convex outline with arcs at
    // the corners. Kept because the light pools and a few small plates still want a soft
    // corner; the panels themselves no longer do.
    void drawRoundedRect(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                         float radius, sf::Color fill, sf::Color outline, float thickness);

    // A chamfered rectangle: the corners are cut off at 45 degrees rather than rounded.
    // This is the shape of every surface in the game. A rounded corner reads as a card in
    // a web page; a cut corner reads as a panel on a machine, which is the world this
    // interface is meant to belong to.
    void drawChamfer(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                     float cut, sf::Color fill, sf::Color outline, float thickness);

    // Short L-shaped marks at the four corners of a panel - the registration brackets of
    // a targeting overlay. They are what make a panel look aimed rather than placed.
    void drawCorners(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                     float length, sf::Color colour, float thickness);

    // Headings are uppercase and widely tracked. No display face can be relied on being
    // installed, and shipping one raises a licensing question a coursework submission
    // should not have to answer, so the body face is tracked out instead: at this size
    // and this spacing it reads as a machine's labelling rather than as prose.
    void drawDisplay(sf::RenderTarget& window, const std::string& text, float x, float y,
                     unsigned int size, sf::Color colour, float tracking);
    void drawDisplayCentred(sf::RenderTarget& window, const std::string& text, float centreX,
                            float y, unsigned int size, sf::Color colour, float tracking);
    float displayWidth(const std::string& text, unsigned int size, float tracking);

    void drawCanvasFrame(sf::RenderTarget& window, const std::string& heading,
                         const std::string& prompt);

    void drawGraph(sf::RenderTarget& window, const Graph& graph, const AlgoStep& step,
                   const CanvasOverlay& overlay, const LongArray& edgeLoad, bool hasLoad);

    // Draws the Section 6.3 key, so the player can read the conventions without the manual.
    void drawLegend(sf::RenderTarget& window, float x, float y);

    // Hit testing, in canvas coordinates.
    static int vertexAt(const Graph& graph, sf::Vector2f point);
    static int edgeAt(const Graph& graph, sf::Vector2f point);

    // Shared text helpers, also used by the state panel and the screens.
    void drawText(sf::RenderTarget& window, const std::string& text, float x, float y,
                  unsigned int size, sf::Color colour);

    // The same, in a fixed-width face. Anything the engine formats with padding - the
    // adjacency matrix, the edge list, the distance tables - assumes every character is the
    // same width. Drawn in a proportional face those columns do not line up, and the matrix
    // headers run into each other, so tabular text gets its own typeface.
    void drawMono(sf::RenderTarget& window, const std::string& text, float x, float y,
                  unsigned int size, sf::Color colour);
    // The fixed-width face measures differently from the proportional one, so anything
    // that sizes a plate around mono text has to ask the right face how wide it is.
    float monoWidth(const std::string& text, unsigned int size);
    bool hasMonoFont() const { return monoReady; }
    void drawTextCentred(sf::RenderTarget& window, const std::string& text, float centreX,
                         float y, unsigned int size, sf::Color colour);
    float drawWrapped(sf::RenderTarget& window, const std::string& text, float x, float y,
                      float width, unsigned int size, sf::Color colour);
    float textWidth(const std::string& text, unsigned int size);

    // A line in one of the three styles: 0 solid, 1 dashed, 2 dotted.
    // dashPhase shifts the dashes along the line. Driven by the clock it makes a
    // candidate street crawl, which is what separates "being considered right now" from
    // "drawn with a dashed line" at a glance.
    void drawStyledLine(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                        sf::Color colour, float width, int style, float dashPhase = 0.0f);

private:
    void drawArrowHead(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                       sf::Color colour, float size);

    // One 256x256 image of a soft radial falloff, built once and then stretched and
    // tinted wherever light is needed. Stacking filled circles also works, but a pool
    // 400 pixels across needs about forty of them before the rings stop showing, and at
    // three pools and seventy embers that is a great deal of overdraw for every frame.
    // One textured sprite is smoother and costs a single draw.
    void ensureLightTexture();
    sf::Texture lightTexture;
    bool lightReady;

    // The abstract network drawn behind every screen. Positions are derived from the
    // node's index rather than from a random number generator, so the same city sits
    // behind the game on every run and a screenshot can be compared with an older one.
    void drawNetworkField(sf::RenderTarget& window, float left, float width, float height);

    // Four pixels tall, one dark row in four, set to repeat. Drawn once, stretched over
    // the whole stage, it is the scan-line texture of a cheap display. The alternative -
    // two hundred thin lines a frame - measured at three milliseconds of the frame's
    // eight, because a thin blended quad under 8x multisampling is not cheap.
    void ensureScanTexture();
    sf::Texture scanTexture;
    bool scanReady;

    sf::Font typeface;
    sf::Font monoTypeface;
    bool fontReady;
    bool monoReady;
    float now;
};

} // namespace vh

#endif
