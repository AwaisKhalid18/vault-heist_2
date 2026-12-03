#ifndef VH_GAME_CANVASOVERLAY_H
#define VH_GAME_CANVASOVERLAY_H

#include <string>
#include "core/Graph.h"
#include "core/ds/DynArray.h"

// What the player has done, on top of whatever the algorithm's own state says, and what
// the panel should tell them about it.
//
// Both of these live in their own header, free of any SFML include, for one reason: the
// mission rules are tested headlessly. MissionSession produces this data and the renderer
// consumes it, so keeping the data type SFML-free is what lets the rules be driven with no
// window open at all.

namespace vh {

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

class PanelFeedback {
public:
    PanelFeedback() : kind(0), text("") {}

    static constexpr int NEUTRAL = 0;
    static constexpr int GOOD    = 1;
    static constexpr int BAD     = 2;

    int kind;
    std::string text;
};

} // namespace vh

#endif
