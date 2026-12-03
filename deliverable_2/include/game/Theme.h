#ifndef VH_GAME_THEME_H
#define VH_GAME_THEME_H

#include <string>
#include <SFML/Graphics.hpp>
#include "core/AlgoTrace.h"

// Section 6.3's visual conventions, in one place.
//
// The table in the specification gives a colour per state, and then the sentence that
// actually constrains the design: "Do not rely on colour alone: use a second cue such as an
// outline, icon, label or line style." So every state here carries three things — a colour,
// a line style, and a short badge — and the renderer draws all three. A player who cannot
// distinguish the gold from the green still sees a thick solid line with a tick on one and
// a thick line with a diamond on the other.
//
// Section 6.3 also rules out zoom, pan and force-directed layout, so the canvas geometry is
// fixed and this file carries the layout numbers too.
//
// No global variables: everything is a static member function of a class.

namespace vh {

class Theme {
public:
    // --- window and layout ------------------------------------------------------------
    static unsigned int windowWidth()  { return 1280u; }
    static unsigned int windowHeight() { return 800u; }

    static float canvasWidth()  { return 820.0f; }   // the graph lives left of this
    static float panelLeft()    { return 836.0f; }   // the state panel starts here
    static float panelWidth()   { return 428.0f; }

    static float vertexRadius() { return 23.0f; }

    // --- palette ----------------------------------------------------------------------
    static sf::Color background()   { return sf::Color(16, 19, 26); }
    static sf::Color panelFill()    { return sf::Color(24, 28, 38); }
    static sf::Color panelEdge()    { return sf::Color(52, 60, 78); }
    static sf::Color textPrimary()  { return sf::Color(232, 236, 244); }
    static sf::Color textMuted()    { return sf::Color(150, 160, 178); }
    static sf::Color accent()       { return sf::Color(226, 178, 72); }   // the gold
    static sf::Color danger()       { return sf::Color(214, 86, 82); }
    static sf::Color good()         { return sf::Color(92, 184, 118); }

    // --- Section 6.3 state table ------------------------------------------------------
    // Unvisited / unused  : neutral grey
    // Current             : gold
    // Frontier / candidate: blue
    // Visited / processed : muted teal
    // Accepted            : green
    // Rejected            : red
    static sf::Color stateColour(int visState) {
        if (visState == VisState::CURRENT)  { return sf::Color(226, 178, 72); }
        if (visState == VisState::FRONTIER) { return sf::Color(86, 150, 226); }
        if (visState == VisState::VISITED)  { return sf::Color(78, 150, 148); }
        if (visState == VisState::ACCEPTED) { return sf::Color(92, 184, 118); }
        if (visState == VisState::REJECTED) { return sf::Color(214, 86, 82); }
        return sf::Color(104, 112, 128);
    }

    // The second cue, part one: a line style. 0 = solid, 1 = dashed, 2 = dotted.
    static int stateLineStyle(int visState) {
        if (visState == VisState::FRONTIER) { return 1; }
        if (visState == VisState::REJECTED) { return 2; }
        return 0;
    }

    static float stateLineWidth(int visState) {
        if (visState == VisState::CURRENT)  { return 5.0f; }
        if (visState == VisState::ACCEPTED) { return 5.0f; }
        if (visState == VisState::FRONTIER) { return 3.0f; }
        if (visState == VisState::REJECTED) { return 2.0f; }
        if (visState == VisState::VISITED)  { return 3.0f; }
        return 2.0f;
    }

    // The second cue, part two: a short badge drawn beside the vertex or along the edge.
    // Kept to plain characters so it renders in any system font.
    static std::string stateBadge(int visState) {
        if (visState == VisState::CURRENT)  { return std::string("<>"); }
        if (visState == VisState::FRONTIER) { return std::string("?"); }
        if (visState == VisState::VISITED)  { return std::string("-"); }
        if (visState == VisState::ACCEPTED) { return std::string("+"); }
        if (visState == VisState::REJECTED) { return std::string("x"); }
        return std::string("");
    }

    static std::string stateName(int visState) {
        if (visState == VisState::CURRENT)  { return std::string("current"); }
        if (visState == VisState::FRONTIER) { return std::string("candidate"); }
        if (visState == VisState::VISITED)  { return std::string("processed"); }
        if (visState == VisState::ACCEPTED) { return std::string("accepted"); }
        if (visState == VisState::REJECTED) { return std::string("rejected"); }
        return std::string("untouched");
    }

    // Vertex outline thickness, so a state is distinguishable on a vertex as well as on an
    // edge without reading the colour.
    static float vertexOutline(int visState) {
        if (visState == VisState::UNUSED) { return 2.0f; }
        if (visState == VisState::CURRENT) { return 5.0f; }
        return 3.5f;
    }
};

} // namespace vh

#endif
