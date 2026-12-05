#ifndef VH_GAME_THEME_H
#define VH_GAME_THEME_H

#include <string>
#include <cmath>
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
    // Deeper and cooler than a flat grey. The backdrop is a gradient between these two,
    // so the canvas sits in a pool of light and the corners fall away - a night-time city
    // seen from above, which is what the game is about.
    static sf::Color backdropTop()    { return sf::Color(21, 26, 38); }
    static sf::Color backdropBottom() { return sf::Color(7, 9, 14); }
    static sf::Color background()   { return sf::Color(11, 13, 19); }
    static sf::Color panelFill()    { return sf::Color(18, 22, 31); }
    static sf::Color panelRaised()  { return sf::Color(26, 31, 43); }
    static sf::Color panelEdge()    { return sf::Color(47, 56, 76); }
    static sf::Color textPrimary()  { return sf::Color(233, 238, 247); }
    static sf::Color textMuted()    { return sf::Color(142, 154, 175); }
    static sf::Color accent()       { return sf::Color(243, 186, 78); }   // the gold
    static sf::Color danger()       { return sf::Color(248, 113, 113); }
    static sf::Color good()         { return sf::Color(74, 222, 128); }

    // --- animation helpers ------------------------------------------------------------
    // Movement in this interface is always driven by elapsed time rather than by a frame
    // counter, so it runs at the same speed whatever the machine manages to render.
    static sf::Color mix(sf::Color a, sf::Color b, float t) {
        if (t < 0.0f) { t = 0.0f; }
        if (t > 1.0f) { t = 1.0f; }
        return sf::Color(
            (std::uint8_t)((float)a.r + ((float)b.r - (float)a.r) * t),
            (std::uint8_t)((float)a.g + ((float)b.g - (float)a.g) * t),
            (std::uint8_t)((float)a.b + ((float)b.b - (float)a.b) * t),
            (std::uint8_t)((float)a.a + ((float)b.a - (float)a.a) * t));
    }

    static sf::Color withAlpha(sf::Color colour, float alpha) {
        if (alpha < 0.0f) { alpha = 0.0f; }
        if (alpha > 1.0f) { alpha = 1.0f; }
        return sf::Color(colour.r, colour.g, colour.b, (std::uint8_t)(255.0f * alpha));
    }

    // 0 -> 1, fast at first and settling at the end. The standard easing for something
    // arriving on screen.
    static float easeOut(float t) {
        if (t < 0.0f) { return 0.0f; }
        if (t > 1.0f) { return 1.0f; }
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }

    // Overshoots slightly past 1 before settling, which is what makes a star feel like it
    // landed rather than appeared.
    static float easeOutBack(float t) {
        if (t < 0.0f) { return 0.0f; }
        if (t > 1.0f) { return 1.0f; }
        float inv = t - 1.0f;
        return 1.0f + inv * inv * (2.70158f * inv + 1.70158f);
    }

    // A 0..1 breath at the given rate in cycles per second.
    static float pulse(float time, float rate) {
        return 0.5f + 0.5f * std::sin(time * rate * 6.2831853f);
    }

    // --- Section 6.3 state table ------------------------------------------------------
    // Unvisited / unused  : neutral grey
    // Current             : gold
    // Frontier / candidate: blue
    // Visited / processed : muted teal
    // Accepted            : green
    // Rejected            : red
    static sf::Color stateColour(int visState) {
        if (visState == VisState::CURRENT)  { return sf::Color(243, 186, 78); }
        if (visState == VisState::FRONTIER) { return sf::Color(96, 165, 250); }
        if (visState == VisState::VISITED)  { return sf::Color(45, 212, 191); }
        if (visState == VisState::ACCEPTED) { return sf::Color(74, 222, 128); }
        if (visState == VisState::REJECTED) { return sf::Color(248, 113, 113); }
        return sf::Color(104, 113, 133);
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
