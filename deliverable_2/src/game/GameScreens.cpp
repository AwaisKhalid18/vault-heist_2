#include "game/Game.h"
#include "core/TextUtil.h"

// The four screens Section 6.1 requires. Kept apart from Game.cpp so the level controller's
// rules and the drawing of them stay readable on their own.

namespace vh {

void Game::drawMenu(sf::RenderTarget& window) {
    // The title keeps a slow glimmer on it. Nothing else on this screen moves, so a very
    // small amount of life goes a long way.
    float shine = 0.82f + 0.18f * Theme::pulse(elapsed, 0.16f);
    renderer->drawTextCentred(window, "VAULT HEIST", 640.0f, 180.0f, 64u,
                              Theme::mix(sf::Color(188, 142, 54), Theme::accent(), shine));
    renderer->drawTextCentred(window, "THE ESCAPE NETWORK", 640.0f, 256.0f, 26u,
                             Theme::textPrimary());
    renderer->drawTextCentred(window,
        "The thief is out of the vault and the city alarm is live.",
        640.0f, 304.0f, 16u, Theme::textMuted());
    renderer->drawTextCentred(window,
        "Districts are vertices. Streets are edges. Ten missions, five acts, one algorithm each.",
        640.0f, 330.0f, 16u, Theme::textMuted());

    const char* options[3];
    options[0] = "Start campaign";
    options[1] = "Instructions";
    options[2] = "Exit";

    for (int i = 0; i < 3; i = i + 1) {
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

        renderer->drawTextCentred(window, std::string(options[i]), 640.0f, y + 9.0f, 18u,
                                 selected ? Theme::accent() : Theme::textPrimary());
    }

    renderer->drawTextCentred(window,
        std::string("Stars collected: ") + TextUtil::fromInt(campaign.totalStars()) + " / 30"
        + "     Missions cleared: " + TextUtil::fromInt(campaign.clearedCount()) + " / 10",
        640.0f, 606.0f, 15u, Theme::textMuted());
    renderer->drawTextCentred(window, "arrow keys to choose, ENTER to confirm", 640.0f, 700.0f,
                             14u, Theme::textMuted());
}

void Game::drawMap(sf::RenderTarget& window) {
    renderer->drawTextCentred(window, "CAMPAIGN MAP", 640.0f, 54.0f, 30u, Theme::accent());
    renderer->drawTextCentred(window,
        "Five acts, ten missions. Clear a mission with at least one star to open the next.",
        640.0f, 98.0f, 15u, Theme::textMuted());

    std::string currentAct;
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        const Level& level = campaign.level(i);
        float x = 120.0f + (float)(i % 2) * 520.0f;
        float y = 170.0f + (float)(i / 2) * 112.0f;

        bool unlocked = campaign.isUnlocked(i);
        bool selected = (i == mapIndex);
        int stars = campaign.starsFor(i);

        // The selected mission lifts towards the player and breathes; a locked one sits
        // flat and dark. Shape and movement carry the state, not only the border colour.
        // The lift is sideways only. Growing the card vertically pushed it over the act
        // heading printed just below the row, which is a label the player needs.
        float lift = selected ? (5.0f + 2.0f * Theme::pulse(elapsed, 0.5f)) : 0.0f;
        renderer->drawCard(window, sf::Vector2f(x - lift, y),
                           sf::Vector2f(480.0f + lift * 2.0f, 92.0f),
                           unlocked ? Theme::panelRaised() : sf::Color(17, 19, 26, 236),
                           selected ? Theme::accent()
                                    : (unlocked ? Theme::panelEdge() : sf::Color(32, 35, 43)),
                           selected ? 2.5f : 1.0f,
                           selected ? (0.65f + 0.35f * Theme::pulse(elapsed, 0.5f)) : 0.0f);

        sf::Color titleColour = unlocked ? Theme::textPrimary() : sf::Color(84, 88, 98);
        renderer->drawText(window, level.code + "   " + level.name, x + 16.0f, y + 12.0f, 19u,
                          unlocked ? Theme::accent() : sf::Color(96, 100, 110));
        renderer->drawText(window, level.concepts, x + 16.0f, y + 40.0f, 13u,
                          unlocked ? Theme::textMuted() : sf::Color(72, 76, 86));

        // Stars are shown as filled pips and as a count, so the score reads without relying
        // on the shape alone.
        for (int s = 0; s < 3; s = s + 1) {
            sf::CircleShape pip(7.0f, 5);
            pip.setOrigin(sf::Vector2f(7.0f, 7.0f));
            pip.setPosition(sf::Vector2f(x + 400.0f + (float)s * 24.0f, y + 26.0f));
            pip.setFillColor(s < stars ? Theme::accent() : sf::Color(44, 48, 58));
            window.draw(pip);
        }
        renderer->drawText(window,
            unlocked ? (TextUtil::fromInt(stars) + " / 3") : std::string("locked"),
            x + 396.0f, y + 48.0f, 13u, titleColour);

        if (level.actName != currentAct) {
            currentAct = level.actName;
            renderer->drawText(window, currentAct, x + 16.0f, y - 22.0f, 13u, Theme::textMuted());
        }
    }

    renderer->drawTextCentred(window,
        "arrow keys or mouse to choose, ENTER to play, ESC for the menu",
        640.0f, 752.0f, 14u, Theme::textMuted());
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
    renderer->drawLegend(window, 28.0f, 640.0f);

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
                       sf::Color(18, 22, 31, 243), outcome, 2.0f,
                       0.5f + 0.3f * Theme::pulse(elapsed, 0.3f));

    renderer->drawTextCentred(window, lastSolved ? "MISSION CLEARED" : "MISSION FAILED",
                             640.0f, 110.0f, 34u,
                             lastSolved ? Theme::good() : Theme::danger());
    renderer->drawTextCentred(window, level.code + "  " + level.name, 640.0f, 158.0f, 20u,
                             Theme::textPrimary());

    // The stars land one at a time, a fifth of a second apart, each overshooting its
    // size slightly before settling. Three stars arriving at once reads as a static
    // picture; three arriving in turn reads as a score being counted out.
    for (int s = 0; s < 3; s = s + 1) {
        bool earned = (s < lastStars);
        float since = resultShown - 0.20f * (float)s - 0.15f;
        float grown = earned ? Theme::easeOutBack(since / 0.45f) : 1.0f;
        if (earned && since <= 0.0f) { continue; }
        float size = 20.0f * grown;
        if (size < 0.5f) { continue; }

        if (earned) {
            renderer->drawGlowAt(window, sf::Vector2f(575.0f + (float)s * 65.0f, 225.0f),
                                 size, Theme::accent(), 0.65f);
        }
        sf::CircleShape pip(size, 5);
        pip.setOrigin(sf::Vector2f(size, size));
        pip.setPosition(sf::Vector2f(575.0f + (float)s * 65.0f, 225.0f));
        pip.setFillColor(earned ? Theme::accent() : sf::Color(40, 45, 58));
        pip.setOutlineColor(Theme::panelEdge());
        pip.setOutlineThickness(1.5f);
        window.draw(pip);
    }
    renderer->drawTextCentred(window,
        TextUtil::fromInt(lastStars) + " of 3 stars    heat "
        + TextUtil::fromInt(mission.score().heat()) + " / "
        + TextUtil::fromInt(mission.score().capacity())
        + "    mistakes " + TextUtil::fromInt(mission.score().mistakes()),
        640.0f, 262.0f, 16u, Theme::textMuted());

    float y = 316.0f;
    renderer->drawText(window, "REFERENCE ANSWER", 230.0f, y, 13u, Theme::textMuted());
    y = renderer->drawWrapped(window, mission.referenceAnswerText(), 230.0f, y + 24.0f, 820.0f, 15u,
                             Theme::textPrimary());

    y = y + 18.0f;
    renderer->drawText(window, "WHY IT WORKS", 230.0f, y, 13u, Theme::textMuted());
    renderer->drawWrapped(window, level.method, 230.0f, y + 24.0f, 820.0f, 15u,
                         Theme::textPrimary());

    if (!lastSolved) {
        renderer->drawTextCentred(window,
            "The budget ran out. Nothing is lost - press R and work the rule again.",
            640.0f, 646.0f, 15u, Theme::danger());
    }
    renderer->drawTextCentred(window, "ENTER for the campaign map     R to replay this mission",
                             640.0f, 686.0f, 15u, Theme::textMuted());
}

void Game::drawHelp(sf::RenderTarget& window) {
    renderer->drawTextCentred(window, "INSTRUCTIONS", 640.0f, 60.0f, 30u, Theme::accent());

    float y = 128.0f;
    y = renderer->drawWrapped(window,
        "Each mission hands you one graph algorithm and asks you to drive it. You are not "
        "watching it run - you are making the choice it would make, one step at a time. The "
        "panel on the right always shows the algorithm's own state: the queue it is holding, "
        "the stack it is on, the distances it has settled or the capacities it has left.",
        180.0f, y, 920.0f, 16u, Theme::textPrimary());

    y = y + 20.0f;
    renderer->drawText(window, "CONTROLS", 180.0f, y, 14u, Theme::textMuted());
    y = y + 26.0f;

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
        renderer->drawText(window, std::string(keys[i]), 200.0f, y, 15u, Theme::accent());
        renderer->drawText(window, std::string(meanings[i]), 340.0f, y, 15u,
                          Theme::textPrimary());
        y = y + 26.0f;
    }

    y = y + 14.0f;
    renderer->drawText(window, "HEAT", 180.0f, y, 14u, Theme::textMuted());
    y = renderer->drawWrapped(window,
        "Heat is a gameplay budget and nothing to do with how fast an algorithm runs. On the "
        "one route mission with ordinary travel costs, crossing a street adds its cost to "
        "your heat, and the budget is ceil(1.5 x the best possible cost) + 2. Everywhere "
        "else - spanning trees, traversal, crew splitting, capacity - comparing those "
        "numbers would be meaningless, so heat comes from mistakes alone.",
        180.0f, y + 24.0f, 920.0f, 15u, Theme::textPrimary());

    renderer->drawLegend(window, 180.0f, y + 24.0f);

    renderer->drawTextCentred(window, "ESC or ENTER to go back", 640.0f, 742.0f, 14u,
                             Theme::textMuted());
}

} // namespace vh
