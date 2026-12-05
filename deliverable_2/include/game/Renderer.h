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
    // the corners. Every panel in the game goes through this, which is most of why the
    // interface stopped looking like a debug view.
    void drawRoundedRect(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
                         float radius, sf::Color fill, sf::Color outline, float thickness);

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

    sf::Font typeface;
    sf::Font monoTypeface;
    bool fontReady;
    bool monoReady;
    float now;
};

} // namespace vh

#endif
