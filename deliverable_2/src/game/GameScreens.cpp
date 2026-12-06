#include "game/Game.h"
#include "core/TextUtil.h"

// The four screens Section 6.1 requires. Kept apart from Game.cpp so the level controller's
// rules and the drawing of them stay readable on their own.
//
// Everything here is presentation. The hit rectangles these screens draw into are the ones
// Game::handleClick tests against - the menu rows at y = 420 + 52i, the mission cards at
// (120 + 520 * (i % 2), 170 + 112 * (i / 2)) sized 480 x 92 - and not one of them moved
// when the look changed. A redesign that shifts a button out from under its own hit test
// is a redesign that breaks the game.

namespace vh {

// --- shared furniture -----------------------------------------------------------------
// The pieces every screen is built from. Written once here rather than five times, which
// is the only reason the screens look like one product.

// The strip along the top of every full-screen view: who is speaking, and a live link
// indicator. It is the frame of the fiction - the player is looking at a terminal.
static void drawTerminalBar(sf::RenderTarget& window, Renderer& r, float time,
                            const std::string& channel, const std::string& status) {
    sf::RectangleShape rule(sf::Vector2f(1180.0f, 1.0f));
    rule.setPosition(sf::Vector2f(50.0f, 44.0f));
    rule.setFillColor(Theme::withAlpha(Theme::panelEdge(), 0.9f));
    window.draw(rule);

    r.drawDisplay(window, channel, 50.0f, 24.0f, 12u, Theme::textMuted(), 2.2f);

    // A slow blink on the indicator, so the link reads as live rather than printed.
    float blink = 0.45f + 0.55f * Theme::pulse(time, 0.5f);
    float dotRight = 1230.0f;
    float width = r.displayWidth(status, 12u, 2.2f);
    r.drawDisplay(window, status, dotRight - width, 24.0f, 12u, Theme::textMuted(), 2.2f);

    sf::CircleShape dot(3.5f);
    dot.setPointCount(16);
    dot.setOrigin(sf::Vector2f(3.5f, 3.5f));
    dot.setPosition(sf::Vector2f(dotRight - width - 13.0f, 30.0f));
    dot.setFillColor(Theme::withAlpha(Theme::good(), blink));
    window.draw(dot);
}

// A section label: tracked, uppercase, with a rule running out to the right of it. Used
// for every heading inside a panel, on every screen.
static float drawSectionLabel(sf::RenderTarget& window, Renderer& r, const std::string& text,
                              float x, float y, float width, sf::Color colour) {
    r.drawDisplay(window, text, x, y, 12u, colour, 2.4f);
    float used = r.displayWidth(text, 12u, 2.4f) + 12.0f;
    if (used < width) {
        sf::RectangleShape rule(sf::Vector2f(width - used, 1.0f));
        rule.setPosition(sf::Vector2f(x + used, y + 8.0f));
        rule.setFillColor(Theme::withAlpha(colour, 0.25f));
        window.draw(rule);
    }
    return y + 22.0f;
}

// The hint line at the foot of a screen, on its own dim slab so it reads as chrome rather
// than as something the player has to act on.
static void drawKeyHint(sf::RenderTarget& window, Renderer& r, const std::string& text,
                        float y) {
    float width = r.displayWidth(text, 12u, 1.6f);
    r.drawChamfer(window, sf::Vector2f(640.0f - width / 2.0f - 18.0f, y - 7.0f),
                  sf::Vector2f(width + 36.0f, 26.0f), 7.0f,
                  sf::Color(13, 22, 34, 170), Theme::withAlpha(Theme::panelEdge(), 0.8f), 1.0f);
    r.drawDisplay(window, text, 640.0f - width / 2.0f, y - 3.0f, 12u, Theme::textMuted(), 1.6f);
}

// A diamond. The reward shape of this game: campaign stars, result stars, act markers.
// A five-pointed star at this size turns to mush; a diamond stays a diamond.
static void drawGem(sf::RenderTarget& window, sf::Vector2f centre, float size,
                    sf::Color fill, sf::Color outline, float thickness) {
    sf::ConvexShape gem;
    gem.setPointCount(4);
    gem.setPoint(0, sf::Vector2f(centre.x, centre.y - size));
    gem.setPoint(1, sf::Vector2f(centre.x + size * 0.72f, centre.y));
    gem.setPoint(2, sf::Vector2f(centre.x, centre.y + size));
    gem.setPoint(3, sf::Vector2f(centre.x - size * 0.72f, centre.y));
    gem.setFillColor(fill);
    gem.setOutlineColor(outline);
    gem.setOutlineThickness(thickness);
    window.draw(gem);
}

// Cuts a line short, with an ellipsis, if it will not fit the width it is given. The
// mission subtitles vary from "Prim with a binary heap" to "BFS, DFS, connected
// components, undirected cycle detection", and the long one used to run straight under
// the star count on the right of the card. Clipping is the fix that keeps every card the
// same height; wrapping is not, because the card cannot grow - its size is the rectangle
// the click handler tests against.
static std::string fitText(Renderer& r, const std::string& text, unsigned int size,
                           float width) {
    if (r.textWidth(text, size) <= width) { return text; }
    std::string cut = text;
    while (cut.size() > 1 && r.textWidth(cut + "...", size) > width) {
        cut.erase(cut.size() - 1, 1);
    }
    return cut + "...";
}

// A labelled value, drawn as a small instrument readout: the caption tracked and dim
// above, the number in the fixed-width face below.
static void drawReadout(sf::RenderTarget& window, Renderer& r, const std::string& caption,
                        const std::string& value, float x, float y, sf::Color valueColour) {
    r.drawDisplay(window, caption, x, y, 11u, Theme::textMuted(), 2.0f);
    r.drawMono(window, value, x, y + 16.0f, 17u, valueColour);
}

// =====================================================================================

void Game::drawMenu(sf::RenderTarget& window) {
    drawTerminalBar(window, *renderer, elapsed,
                    "ESCAPE NETWORK  //  OPERATIONS TERMINAL",
                    "SECURE LINK ACTIVE");

    // The title keeps a slow glimmer on it, and sits inside a pair of brackets so it reads
    // as a plate on a machine rather than as a line of text floating in space.
    float shine = 0.78f + 0.22f * Theme::pulse(elapsed, 0.16f);
    sf::Color titleColour = Theme::mix(sf::Color(0, 126, 150), Theme::accent(), shine);

    renderer->drawGlowAt(window, sf::Vector2f(640.0f, 208.0f), 150.0f, Theme::accent(),
                         0.16f * shine);
    renderer->drawDisplayCentred(window, "VAULT HEIST", 640.0f, 168.0f, 62u, titleColour, 7.0f);

    float titleWidth = renderer->displayWidth("VAULT HEIST", 62u, 7.0f);
    renderer->drawCorners(window,
                          sf::Vector2f(640.0f - titleWidth / 2.0f - 30.0f, 170.0f),
                          sf::Vector2f(titleWidth + 60.0f, 78.0f), 16.0f,
                          Theme::withAlpha(Theme::accent(), 0.45f), 2.0f);

    renderer->drawDisplayCentred(window, "THE ESCAPE NETWORK", 640.0f, 258.0f, 22u,
                                 Theme::textPrimary(), 6.0f);

    renderer->drawTextCentred(window,
        "The thief is out of the vault and the city alarm is live.",
        640.0f, 306.0f, 16u, Theme::textMuted());
    renderer->drawTextCentred(window,
        "Districts are vertices. Streets are edges. Ten missions, five acts, one algorithm each.",
        640.0f, 332.0f, 16u, Theme::textMuted());

    // A divider with a diamond in the middle, between the masthead and the controls.
    {
        for (int side = 0; side < 2; side = side + 1) {
            sf::RectangleShape rule(sf::Vector2f(200.0f, 1.0f));
            rule.setPosition(sf::Vector2f(side == 0 ? 420.0f : 660.0f, 382.0f));
            rule.setFillColor(Theme::withAlpha(Theme::panelEdge(), 0.9f));
            window.draw(rule);
        }
        drawGem(window, sf::Vector2f(640.0f, 382.0f), 5.0f, sf::Color::Transparent,
                Theme::withAlpha(Theme::accent(), 0.6f), 1.0f);
    }

    const char* options[3];
    options[0] = "START CAMPAIGN";
    options[1] = "INSTRUCTIONS";
    options[2] = "EXIT";

    for (int i = 0; i < 3; i = i + 1) {
        // These are the rows Game::handleClick tests: y = 420 + 52i, 40 tall.
        float y = 420.0f + (float)i * 52.0f;
        bool selected = (i == menuIndex);

        // The selected row widens slightly and carries a breathing halo, so which option
        // is live is obvious from shape and movement, not only from its border colour.
        float lift = selected ? (6.0f + 2.0f * Theme::pulse(elapsed, 0.5f)) : 0.0f;
        renderer->drawCard(window, sf::Vector2f(480.0f - lift, y),
                           sf::Vector2f(320.0f + lift * 2.0f, 40.0f),
                           selected ? Theme::panelRaised() : Theme::panelFill(),
                           selected ? Theme::accent() : Theme::panelEdge(),
                           selected ? 2.0f : 1.0f,
                           selected ? (0.6f + 0.4f * Theme::pulse(elapsed, 0.5f)) : 0.0f);

        // The row index, in the fixed-width face, as a machine would number its options.
        renderer->drawMono(window,
                           std::string("0") + TextUtil::fromInt(i + 1),
                           500.0f - lift, y + 12.0f, 13u,
                           selected ? Theme::accent() : Theme::withAlpha(Theme::textMuted(), 0.6f));

        renderer->drawDisplayCentred(window, std::string(options[i]), 648.0f, y + 11.0f, 16u,
                                     selected ? Theme::accent() : Theme::textPrimary(), 2.6f);

        // A chevron that slides in on the selected row. Movement, but only on one row.
        if (selected) {
            float slide = 2.0f * Theme::pulse(elapsed, 0.5f);
            sf::ConvexShape mark;
            mark.setPointCount(3);
            mark.setPoint(0, sf::Vector2f(770.0f + slide - lift, y + 13.0f));
            mark.setPoint(1, sf::Vector2f(778.0f + slide - lift, y + 20.0f));
            mark.setPoint(2, sf::Vector2f(770.0f + slide - lift, y + 27.0f));
            mark.setFillColor(Theme::accent());
            window.draw(mark);
        }
    }

    // Progress, as two instrument readouts rather than a sentence.
    drawReadout(window, *renderer, "STARS COLLECTED",
                TextUtil::fromInt(campaign.totalStars()) + " / 30", 522.0f, 600.0f,
                campaign.totalStars() > 0 ? Theme::gold() : Theme::textMuted());
    drawReadout(window, *renderer, "MISSIONS CLEARED",
                TextUtil::fromInt(campaign.clearedCount()) + " / 10", 690.0f, 600.0f,
                campaign.clearedCount() > 0 ? Theme::good() : Theme::textMuted());

    drawKeyHint(window, *renderer, "ARROW KEYS TO CHOOSE     ENTER TO CONFIRM", 700.0f);
}

void Game::drawMap(sf::RenderTarget& window) {
    drawTerminalBar(window, *renderer, elapsed,
                    "CAMPAIGN  //  FIVE ACTS, TEN OPERATIONS",
                    "PLANNING MODE");

    renderer->drawDisplayCentred(window, "CAMPAIGN MAP", 640.0f, 62.0f, 30u,
                                 Theme::accent(), 6.0f);
    renderer->drawTextCentred(window,
        "Five acts, ten missions, every one of them open. Pick any mission and work its rule.",
        640.0f, 104.0f, 15u, Theme::textMuted());

    std::string currentAct;
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        const Level& level = campaign.level(i);

        // These are the rectangles Game::handleClick tests against. They have not moved.
        float x = 120.0f + (float)(i % 2) * 520.0f;
        float y = 170.0f + (float)(i / 2) * 112.0f;

        bool unlocked = campaign.isUnlocked(i);
        bool selected = (i == mapIndex);
        int stars = campaign.starsFor(i);

        // Four states, four border colours, and each one also differs in shape or in the
        // text it carries - a locked card says "LOCKED", a cleared one shows its count.
        sf::Color statusColour = Theme::panelEdge();
        if (!unlocked)        { statusColour = sf::Color(42, 52, 66); }
        else if (stars >= 3)  { statusColour = Theme::gold(); }
        else if (stars > 0)   { statusColour = Theme::good(); }
        else                  { statusColour = Theme::electric(); }

        // The selected mission lifts towards the player and breathes; a locked one sits
        // flat and dark. The lift is sideways only: growing the card vertically pushed it
        // over the act heading printed just above the row, which is a label the player needs.
        float lift = selected ? (5.0f + 2.0f * Theme::pulse(elapsed, 0.5f)) : 0.0f;
        renderer->drawCard(window, sf::Vector2f(x - lift, y),
                           sf::Vector2f(480.0f + lift * 2.0f, 92.0f),
                           unlocked ? Theme::panelRaised() : sf::Color(12, 18, 28, 238),
                           selected ? Theme::accent() : statusColour,
                           selected ? 2.5f : 1.0f,
                           selected ? (0.65f + 0.35f * Theme::pulse(elapsed, 0.5f)) : 0.0f);

        // A status stripe down the left edge, carrying the same information as the border
        // in a second place, where it is not competing with the selection highlight.
        sf::RectangleShape stripe(sf::Vector2f(3.0f, 62.0f));
        stripe.setPosition(sf::Vector2f(x - lift + 7.0f, y + 15.0f));
        stripe.setFillColor(Theme::withAlpha(statusColour, unlocked ? 0.95f : 0.45f));
        window.draw(stripe);

        // The mission code in a boxed tag, in the fixed-width face.
        renderer->drawChamfer(window, sf::Vector2f(x - lift + 20.0f, y + 14.0f),
                              sf::Vector2f(46.0f, 22.0f), 5.0f,
                              Theme::withAlpha(statusColour, unlocked ? 0.16f : 0.08f),
                              Theme::withAlpha(statusColour, unlocked ? 0.75f : 0.35f), 1.0f);
        renderer->drawMono(window, level.code, x - lift + 29.0f, y + 17.0f, 14u,
                           unlocked ? statusColour : sf::Color(84, 92, 104));

        renderer->drawDisplay(window, level.name, x - lift + 78.0f, y + 16.0f, 18u,
                              unlocked ? Theme::textPrimary() : sf::Color(96, 104, 116), 1.8f);
        renderer->drawText(window,
                           fitText(*renderer, level.concepts, 13u, 296.0f),
                           x - lift + 78.0f, y + 44.0f, 13u,
                           unlocked ? Theme::textMuted() : sf::Color(68, 76, 88));

        // Stars as diamonds, and as a count, so the score reads without relying on shape.
        for (int s = 0; s < 3; s = s + 1) {
            bool earned = s < stars;
            drawGem(window, sf::Vector2f(x - lift + 404.0f + (float)s * 24.0f, y + 26.0f),
                    8.0f,
                    earned ? Theme::gold() : sf::Color(28, 38, 52),
                    earned ? Theme::withAlpha(Theme::gold(), 0.9f)
                           : Theme::withAlpha(Theme::panelEdge(), 0.8f),
                    1.2f);
        }
        renderer->drawMono(window,
            unlocked ? (TextUtil::fromInt(stars) + " / 3") : std::string("LOCKED"),
            x - lift + 396.0f, y + 48.0f, 13u,
            unlocked ? (stars > 0 ? Theme::gold() : Theme::textMuted())
                     : sf::Color(84, 92, 104));

        if (level.actName != currentAct) {
            currentAct = level.actName;
            // Two card rows are 112 apart and a card is 92 tall, so there are exactly
            // twenty units between them. The act heading has to live inside that gap: a
            // unit higher and it is printed over the bottom of the card above it.
            drawGem(window, sf::Vector2f(x - lift + 6.0f, y - 10.0f), 3.5f,
                    Theme::withAlpha(Theme::accent(), 0.8f), sf::Color::Transparent, 0.0f);
            renderer->drawDisplay(window, currentAct, x - lift + 15.0f, y - 17.0f, 11u,
                                  Theme::withAlpha(Theme::accent(), 0.85f), 2.4f);
        }
    }

    // Campaign progress, in the one strip of this screen that is not already spoken for.
    // The last card row ends at 710 and the key hint sits at 752, so a bar across the
    // bottom would have had to be drawn over one of them.
    {
        float barX = 440.0f;
        float barW = 400.0f;
        renderer->drawDisplay(window, "CAMPAIGN PROGRESS", barX, 718.0f, 11u,
                              Theme::textMuted(), 2.0f);
        renderer->drawChamfer(window, sf::Vector2f(barX, 734.0f), sf::Vector2f(barW, 8.0f),
                              2.5f, sf::Color(14, 22, 34, 220),
                              Theme::withAlpha(Theme::panelEdge(), 0.9f), 1.0f);
        float filled = barW * (float)campaign.totalStars() / 30.0f;
        if (filled > 2.0f) {
            renderer->drawChamfer(window, sf::Vector2f(barX, 734.0f),
                                  sf::Vector2f(filled, 8.0f), 2.5f,
                                  Theme::withAlpha(Theme::gold(), 0.9f),
                                  sf::Color::Transparent, 0.0f);
        }
        renderer->drawMono(window, TextUtil::fromInt(campaign.totalStars()) + " / 30",
                           barX + barW - 42.0f, 716.0f, 13u, Theme::gold());
    }

    drawKeyHint(window, *renderer,
                "ARROWS OR MOUSE TO CHOOSE     ENTER TO PLAY     ESC FOR MENU", 772.0f);
}

void Game::drawLevel(sf::RenderTarget& window) {
    if (!mission.hasLevel()) { return; }
    const Level& level = mission.level();

    // The prompt is the level's own until a follow-up takes over.
    std::string heading = level.actName + "   -   " + level.name;
    if (mission.stageCount() > 1) {
        heading = heading + "   (step " + TextUtil::fromInt(mission.stageIndex() + 1)
                + " of " + TextUtil::fromInt(mission.stageCount()) + ")";
    }
    renderer->drawCanvasFrame(window, heading, mission.activePrompt());

    const AlgoStep* step = mission.currentStep();
    const AlgoStep& shown = mission.displayedStep();

    LongArray load;
    bool hasLoad = false;
    if (level.algorithm == AlgorithmKind::MAXFLOW) {
        // The step's table holds residual capacity; the label wants the load, which is the
        // capacity minus what is left.
        load.resize(level.graph.edgeCount(), 0);
        for (int e = 0; e < level.graph.edgeCount(); e = e + 1) {
            long long residual = (e < shown.auxValues.size())
                               ? shown.auxValues.at(e)
                               : level.graph.edge(e).capacity;
            load[e] = level.graph.edge(e).capacity - residual;
        }
        hasLoad = true;
    }

    renderer->drawGraph(window, level.graph, shown, mission.overlay(), load, hasLoad);
    // The key sits bottom-right. It used to sit bottom-left, which was fine while it was
    // loose text, but it is a slab now and a slab hid the Depot district on Mission 1.2.
    // Of the ten graphs, exactly one district falls anywhere near this corner - Yard, at
    // (560, 610) - and the slab starts below it.
    renderer->drawLegend(window, 568.0f, 646.0f);

    panel.draw(window, *renderer, level, step, mission.animation().index(),
               mission.animation().stepCount(),
               mission.score(), mission.feedback(), mission.progress(),
               mission.targetCount(),
               mission.animation().isPlaying(), representationMode,
               mission.activeQuestion());
}

void Game::drawResult(sf::RenderTarget& window) {
    if (!mission.hasLevel()) { return; }
    const Level& level = mission.level();

    // The sheet slides up into place rather than appearing, and its border glows in the
    // colour of the outcome.
    float rise = (1.0f - Theme::easeOut(resultShown / 0.35f)) * 26.0f;
    sf::Color outcome = lastSolved ? Theme::good() : Theme::danger();
    renderer->drawCard(window, sf::Vector2f(190.0f, 80.0f + rise),
                       sf::Vector2f(900.0f, 650.0f),
                       sf::Color(14, 24, 36, 246), outcome, 2.0f,
                       0.5f + 0.3f * Theme::pulse(elapsed, 0.3f));

    renderer->drawDisplayCentred(window, lastSolved ? "MISSION CLEARED" : "MISSION FAILED",
                                 640.0f, 108.0f, 32u, outcome, 6.0f);

    // A rule under the verdict, in the outcome's colour, so the two read as one unit.
    {
        sf::RectangleShape rule(sf::Vector2f(260.0f, 1.0f));
        rule.setPosition(sf::Vector2f(510.0f, 152.0f));
        rule.setFillColor(Theme::withAlpha(outcome, 0.45f));
        window.draw(rule);
    }

    renderer->drawDisplayCentred(window, level.code + "   " + level.name, 640.0f, 162.0f, 18u,
                                 Theme::textPrimary(), 2.2f);

    // The stars land one at a time, a fifth of a second apart, each overshooting its size
    // slightly before settling. Three arriving at once reads as a static picture; three
    // arriving in turn reads as a score being counted out.
    for (int s = 0; s < 3; s = s + 1) {
        bool earned = (s < lastStars);
        float since = resultShown - 0.20f * (float)s - 0.15f;
        float grown = earned ? Theme::easeOutBack(since / 0.45f) : 1.0f;
        if (earned && since <= 0.0f) { continue; }
        float size = 21.0f * grown;
        if (size < 0.5f) { continue; }

        sf::Vector2f at(575.0f + (float)s * 65.0f, 236.0f);
        if (earned) {
            renderer->drawGlowAt(window, at, size, Theme::gold(), 0.65f);
        }
        drawGem(window, at, size,
                earned ? Theme::gold() : sf::Color(22, 32, 46),
                earned ? Theme::withAlpha(sf::Color(255, 235, 190), 0.9f)
                       : Theme::withAlpha(Theme::panelEdge(), 0.9f),
                1.6f);
    }

    // The algorithm this mission taught, named under the title rather than in a readout -
    // it is a phrase, not a number, and the readouts are for numbers.
    renderer->drawTextCentred(window, level.concepts, 640.0f, 188.0f, 14u, Theme::textMuted());

    // The three numbers as instrument readouts rather than as a run-on sentence.
    drawReadout(window, *renderer, "STARS", TextUtil::fromInt(lastStars) + " / 3",
                420.0f, 282.0f, lastStars > 0 ? Theme::gold() : Theme::textMuted());
    drawReadout(window, *renderer, "HEAT",
                TextUtil::fromInt(mission.score().heat()) + " / "
                + TextUtil::fromInt(mission.score().capacity()),
                600.0f, 282.0f,
                mission.score().heat() >= mission.score().capacity()
                    ? Theme::danger() : Theme::textPrimary());
    drawReadout(window, *renderer, "MISTAKES", TextUtil::fromInt(mission.score().mistakes()),
                790.0f, 282.0f,
                mission.score().mistakes() > 0 ? Theme::danger() : Theme::good());

    float y = 346.0f;
    y = drawSectionLabel(window, *renderer, "REFERENCE ANSWER", 230.0f, y, 820.0f,
                         Theme::accent());
    y = renderer->drawWrapped(window, mission.referenceAnswerText(), 230.0f, y + 4.0f, 820.0f,
                              15u, Theme::textPrimary());

    y = y + 18.0f;
    y = drawSectionLabel(window, *renderer, "WHY IT WORKS", 230.0f, y, 820.0f, Theme::accent());
    renderer->drawWrapped(window, level.method, 230.0f, y + 4.0f, 820.0f, 15u,
                          Theme::textPrimary());

    if (!lastSolved) {
        renderer->drawTextCentred(window,
            "The budget ran out. Nothing is lost - press R and work the rule again.",
            640.0f, 646.0f, 15u, Theme::danger());
    }
    drawKeyHint(window, *renderer,
                "ENTER FOR THE CAMPAIGN MAP     R TO REPLAY THIS MISSION", 690.0f);
}

void Game::drawHelp(sf::RenderTarget& window) {
    drawTerminalBar(window, *renderer, elapsed,
                    "FIELD MANUAL  //  OPERATOR BRIEFING", "REFERENCE");

    renderer->drawDisplayCentred(window, "INSTRUCTIONS", 640.0f, 68.0f, 28u,
                                 Theme::accent(), 6.0f);

    float y = 128.0f;
    y = renderer->drawWrapped(window,
        "Each mission hands you one graph algorithm and asks you to drive it. You are not "
        "watching it run - you are making the choice it would make, one step at a time. The "
        "panel on the right always shows the algorithm's own state: the queue it is holding, "
        "the stack it is on, the distances it has settled or the capacities it has left.",
        180.0f, y, 920.0f, 16u, Theme::textPrimary());

    y = y + 20.0f;
    y = drawSectionLabel(window, *renderer, "CONTROLS", 180.0f, y, 920.0f, Theme::accent());
    y = y + 8.0f;

    const char* keys[7];
    const char* meanings[7];
    keys[0] = "SPACE";      meanings[0] = "Step - show the next meaningful algorithm state";
    keys[1] = "R";          meanings[1] = "Run - play the algorithm through to completion";
    keys[2] = "BACKSPACE";  meanings[2] = "Restart - put the mission back to its opening state";
    keys[3] = "LEFT/RIGHT"; meanings[3] = "Walk back and forth through the recorded states";
    keys[4] = "CLICK";      meanings[4] = "Choose a district or a street, as the mission asks";
    keys[5] = "ENTER";      meanings[5] = "Submit, on the missions that ask for a whole set";
    keys[6] = "TAB";        meanings[6] = "Mission 1.1: switch between the three representations";

    for (int i = 0; i < 7; i = i + 1) {
        // The key in a chamfered cap, so it looks like a key rather than a word.
        float capWidth = renderer->displayWidth(std::string(keys[i]), 13u, 1.6f) + 20.0f;
        renderer->drawChamfer(window, sf::Vector2f(200.0f, y - 2.0f),
                              sf::Vector2f(capWidth, 22.0f), 5.0f,
                              sf::Color(18, 30, 45, 230),
                              Theme::withAlpha(Theme::accent(), 0.55f), 1.0f);
        renderer->drawDisplay(window, std::string(keys[i]), 210.0f, y + 1.0f, 13u,
                              Theme::accent(), 1.6f);
        renderer->drawText(window, std::string(meanings[i]), 340.0f, y, 15u,
                           Theme::textPrimary());
        y = y + 28.0f;
    }

    y = y + 10.0f;
    y = drawSectionLabel(window, *renderer, "HEAT", 180.0f, y, 920.0f, Theme::accent());
    y = renderer->drawWrapped(window,
        "Heat is a gameplay budget and nothing to do with how fast an algorithm runs. On the "
        "one route mission with ordinary travel costs, crossing a street adds its cost to "
        "your heat, and the budget is ceil(1.5 x the best possible cost) + 2. Everywhere "
        "else - spanning trees, traversal, crew splitting, capacity - comparing those "
        "numbers would be meaningless, so heat comes from mistakes alone.",
        180.0f, y + 6.0f, 920.0f, 15u, Theme::textPrimary());

    renderer->drawLegend(window, 180.0f, y + 24.0f);

    drawKeyHint(window, *renderer, "ESC OR ENTER TO GO BACK", 742.0f);
}

} // namespace vh
