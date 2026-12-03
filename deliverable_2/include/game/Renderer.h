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
    void drawStyledLine(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                        sf::Color colour, float width, int style);

private:
    void drawArrowHead(sf::RenderTarget& window, sf::Vector2f from, sf::Vector2f to,
                       sf::Color colour, float size);

    sf::Font typeface;
    sf::Font monoTypeface;
    bool fontReady;
    bool monoReady;
};

} // namespace vh

#endif
