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
    // Two coordinate systems, on purpose.
    //
    // Everything in this project is positioned in *layout units*: a fixed 1280 x 800 space
    // the whole interface was authored in. Section 6.3 rules out zoom and pan, which is what
    // makes a fixed space workable in the first place. The window, meanwhile, is full HD, and
    // an sf::View maps one onto the other - so the picture is rasterised at 1920 x 1080 real
    // pixels without a single coordinate anywhere else in the game changing.
    static unsigned int windowWidth()  { return 1920u; }
    static unsigned int windowHeight() { return 1080u; }

    static float layoutWidth()  { return 1280.0f; }
    static float layoutHeight() { return 800.0f; }

    // The backdrop has to cover whatever the view ends up showing, and the view is as wide
    // as the window's aspect ratio makes it: 1422 units at 16:9, more if the window is
    // dragged wider. Rather than recompute the backdrop's extent every frame - or letterbox
    // the picture with black bars - the stage is simply made wide enough for any sane aspect
    // ratio and the extra is more night sky, which costs nothing because it is off screen.
    static float stageWidth() { return layoutHeight() * 2.4f; }
    static float stageLeft()  { return (layoutWidth() - stageWidth()) * 0.5f; }

    // Fit the layout's height to the window and let the width fall where it may, centred on
    // the layout. Nothing is ever stretched, because the scale is the same on both axes.
    static sf::View stageView(sf::Vector2u pixels) {
        float aspect = (pixels.y == 0u)
                     ? ((float)windowWidth() / (float)windowHeight())
                     : ((float)pixels.x / (float)pixels.y);
        return sf::View(sf::Vector2f(layoutWidth() * 0.5f, layoutHeight() * 0.5f),
                        sf::Vector2f(layoutHeight() * aspect, layoutHeight()));
    }

    // Glyphs are rasterised this many times larger than they are drawn, and then scaled
    // back down. One layout unit is 1.35 real pixels at full HD, so a face rasterised at its
    // nominal size would have to be magnified to fit and would go soft at every edge;
    // rasterised at 3x and drawn at 1.35x it is downsampled instead. That is the difference
    // between type that looks like type at this resolution and type that looks enlarged.
    static float textOversample() { return 3.0f; }

    // Multisampling, requested of the context. Every district is a circle and every street a
    // rotated rectangle, and without this each one is drawn with staircased edges.
    static unsigned int antiAliasing() { return 8u; }

    static float canvasWidth()  { return 820.0f; }   // the graph lives left of this
    static float panelLeft()    { return 836.0f; }   // the state panel starts here
    static float panelWidth()   { return 428.0f; }

    static float vertexRadius() { return 23.0f; }

    // --- palette ----------------------------------------------------------------------
    // One palette, used by every screen. The world is a criminal underground operations
    // terminal: near-black panels lit by a cold cyan, with warm gold held back for the
    // things the player earns and for the one district the algorithm is touching.
    //
    // The discipline that matters here is restraint. Cyan on everything is a screensaver,
    // not an interface; cyan on the few things that need the eye is what makes those
    // things read. So the surfaces are desaturated near-black, the borders are a dim
    // slate, and the saturated colours appear only where they carry meaning.
    static sf::Color backdropTop()    { return sf::Color(13, 20, 32); }   // #0D1420
    static sf::Color backdropBottom() { return sf::Color(8, 11, 18); }    // #080B12
    static sf::Color background()     { return sf::Color(8, 11, 18); }    // #080B12

    // Not quite opaque. The network behind the panels drifts and pulses, and at full
    // opacity none of it reaches the eye once the two big cards are up - the game looks
    // static even while it is moving. A few percent of transparency lets it through
    // without touching the contrast the text needs.
    static sf::Color panelFill()    { return sf::Color(17, 28, 42, 236); }   // #111C2A
    static sf::Color panelRaised()  { return sf::Color(23, 38, 56, 240); }   // #172638
    static sf::Color panelEdge()    { return sf::Color(38, 55, 74); }        // #26374A
    static sf::Color textPrimary()  { return sf::Color(232, 240, 248); }     // #E8F0F8
    static sf::Color textMuted()    { return sf::Color(137, 152, 170); }     // #8998AA

    // The accent is cyan: headings, selection, the live edge of a panel. Gold is no
    // longer the interface colour, because it is needed elsewhere - see below.
    static sf::Color accent()       { return sf::Color(0, 217, 255); }       // #00D9FF
    static sf::Color electric()     { return sf::Color(54, 139, 255); }      // #368BFF
    static sf::Color purple()       { return sf::Color(146, 92, 255); }      // #925CFF

    // Gold means earned or live: stars, mission scores, and the single district the
    // algorithm is examining. Keeping it out of the general interface is what lets it
    // mean something when it appears.
    static sf::Color gold()         { return sf::Color(255, 200, 87); }      // #FFC857
    static sf::Color danger()       { return sf::Color(255, 77, 90); }       // #FF4D5A
    static sf::Color good()         { return sf::Color(53, 208, 127); }      // #35D07F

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
    //
    // These meanings are fixed across every algorithm in the game and never reassigned.
    // The hues moved with the rest of the palette, but which state owns which hue did not.
    static sf::Color stateColour(int visState) {
        if (visState == VisState::CURRENT)  { return gold(); }                   // #FFC857
        if (visState == VisState::FRONTIER) { return electric(); }               // #368BFF
        if (visState == VisState::VISITED)  { return sf::Color(53, 182, 196); }  // muted teal
        if (visState == VisState::ACCEPTED) { return good(); }                   // #35D07F
        if (visState == VisState::REJECTED) { return danger(); }                 // #FF4D5A
        return sf::Color(92, 107, 126);                                          // neutral grey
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
