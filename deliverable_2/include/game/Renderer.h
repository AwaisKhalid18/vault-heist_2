#ifndef VH_GAME_RENDERER_H
#define VH_GAME_RENDERER_H

#include <string>
#include <SFML/Graphics.hpp>
#include "core/Graph.h"
#include "core/AlgoTrace.h"
#include "Theme.h"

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

// What the player has done on top of the algorithm's own state.
class CanvasOverlay {
public:
    CanvasOverlay() : hoverVertex(-1), hoverEdge(-1), edgeLabelMode(0), showOrderNumbers(true) {}

    void reset(const Graph& graph);

    IntArray vertexMark;   // -1 none, 0 picked, 1 crew A, 2 crew B
    IntArray edgeMark;     // -1 none, 0 picked
    IntArray vertexOrder;  // the player's click number on a district, -1 if unclicked
    IntArray edgeOrder;    // the player's click number on a street, -1 if unclicked
    int hoverVertex;
    int hoverEdge;

    // 0 = travel cost, 1 = load / capacity, 2 = nothing
    static constexpr int LABEL_WEIGHT   = 0;
    static constexpr int LABEL_CAPACITY = 1;
    static constexpr int LABEL_NONE     = 2;
    int edgeLabelMode;
    bool showOrderNumbers;
};

class Renderer {
public:
    Renderer();

    // Looks for assets/font.ttf first, then falls back to a system face. Returns false if
    // no face could be opened at all, which the caller reports rather than crashing on.
    bool loadFont();
    const sf::Font& font() const { return typeface; }
    bool hasFont() const { return fontReady; }

    void drawCanvasFrame(sf::RenderWindow& window, const std::string& heading,
                         const std::string& prompt);

    void drawGraph(sf::RenderWindow& window, const Graph& graph, const AlgoStep& step,
                   const CanvasOverlay& overlay, const LongArray& edgeLoad, bool hasLoad);

    // Draws the Section 6.3 key, so the player can read the conventions without the manual.
    void drawLegend(sf::RenderWindow& window, float x, float y);

    // Hit testing, in canvas coordinates.
    static int vertexAt(const Graph& graph, sf::Vector2f point);
    static int edgeAt(const Graph& graph, sf::Vector2f point);

    // Shared text helpers, also used by the state panel and the screens.
    void drawText(sf::RenderWindow& window, const std::string& text, float x, float y,
                  unsigned int size, sf::Color colour);
    void drawTextCentred(sf::RenderWindow& window, const std::string& text, float centreX,
                         float y, unsigned int size, sf::Color colour);
    float drawWrapped(sf::RenderWindow& window, const std::string& text, float x, float y,
                      float width, unsigned int size, sf::Color colour);
    float textWidth(const std::string& text, unsigned int size);

    // A line in one of the three styles: 0 solid, 1 dashed, 2 dotted.
    void drawStyledLine(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to,
                        sf::Color colour, float width, int style);

private:
    void drawArrowHead(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to,
                       sf::Color colour, float size);

    sf::Font typeface;
    bool fontReady;
};

} // namespace vh

#endif
