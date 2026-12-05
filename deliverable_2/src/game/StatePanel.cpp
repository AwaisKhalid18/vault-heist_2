#include "game/StatePanel.h"
#include "core/TextUtil.h"

namespace vh {

StatePanel::StatePanel() {}

// Every heading inside this panel is drawn the same way: a short cyan tick, the title
// tracked out in capitals, and a rule running to the right edge. The same shape appears
// on the campaign map and the result sheet, which is most of what makes the three screens
// read as one interface.
float StatePanel::drawSectionTitle(sf::RenderTarget& window, Renderer& renderer,
                                   const std::string& title, float y) {
    float left = Theme::panelLeft() + 16.0f;
    float width = Theme::panelWidth() - 32.0f;

    sf::RectangleShape tick(sf::Vector2f(2.0f, 10.0f));
    tick.setPosition(sf::Vector2f(left, y + 2.0f));
    tick.setFillColor(Theme::withAlpha(Theme::accent(), 0.85f));
    window.draw(tick);

    renderer.drawDisplay(window, title, left + 9.0f, y, 12u, Theme::textMuted(), 2.0f);

    float used = renderer.displayWidth(title, 12u, 2.0f) + 19.0f;
    if (used < width) {
        sf::RectangleShape rule(sf::Vector2f(width - used, 1.0f));
        rule.setPosition(sf::Vector2f(left + used, y + 7.0f));
        rule.setFillColor(Theme::withAlpha(Theme::panelEdge(), 0.9f));
        window.draw(rule);
    }
    return y + 24.0f;
}

// The algorithm's own table. The step says what kind it is, so the heading and the
// formatting follow from the data rather than from the mission's name.
float StatePanel::drawAuxTable(sf::RenderTarget& window, Renderer& renderer,
                               const Level& level, const AlgoStep& step, float y) {
    if (step.auxKind == AuxKind::NONE || step.auxValues.size() == 0) { return y; }

    std::string title;
    bool perEdge = false;
    bool asDistance = false;

    if (step.auxKind == AuxKind::DISTANCE)       { title = "TENTATIVE DISTANCES"; asDistance = true; }
    else if (step.auxKind == AuxKind::KEY)       { title = "CHEAPEST CROSSING STREET"; asDistance = true; }
    else if (step.auxKind == AuxKind::COLOUR)    { title = "CREW COLOURING"; }
    else if (step.auxKind == AuxKind::COMPONENT) { title = "COMPONENT OF EACH DISTRICT"; }
    else if (step.auxKind == AuxKind::INDEGREE)  { title = "JOBS STILL WAITED ON"; }
    else if (step.auxKind == AuxKind::LOWLINK)   { title = "DISCOVERY / LOW-LINK"; }
    else if (step.auxKind == AuxKind::RESIDUAL)  { title = "RESIDUAL CAPACITY"; perEdge = true; }
    else { return y; }

    float cursorY = drawSectionTitle(window, renderer, title, y);
    float left = Theme::panelLeft() + 16.0f;

    if (perEdge) {
        for (int e = 0; e < step.auxValues.size() && e < level.graph.edgeCount(); e = e + 1) {
            const Edge& edge = level.graph.edge(e);
            std::string row = TextUtil::padRight(level.graph.labelOf(edge.from) + " -> "
                                                 + level.graph.labelOf(edge.to), 22)
                            + TextUtil::padLeft(TextUtil::fromInt(step.auxValues.at(e)), 4)
                            + " / " + TextUtil::fromInt(edge.capacity);
            sf::Color colour = Theme::stateColour(step.edgeState.at(e));
            renderer.drawMono(window, row, left, cursorY, 13u, colour);
            cursorY = cursorY + 17.0f;
        }
        return cursorY + 8.0f;
    }

    for (int v = 0; v < step.auxValues.size() && v < level.graph.vertexCount(); v = v + 1) {
        std::string value;
        if (asDistance) {
            value = TextUtil::fromDistance(step.auxValues.at(v), Graph::infinity());
        } else if (step.auxKind == AuxKind::COLOUR) {
            long long c = step.auxValues.at(v);
            value = (c == 0) ? "crew A" : (c == 1 ? "crew B" : "-");
        } else {
            value = TextUtil::fromInt(step.auxValues.at(v));
        }

        if (step.auxKind == AuxKind::LOWLINK && v < step.auxSecond.size()) {
            value = TextUtil::padLeft(value, 3) + "  /"
                  + TextUtil::padLeft(TextUtil::fromInt(step.auxSecond.at(v)), 4);
        }

        std::string row = TextUtil::padRight(level.graph.labelOf(v), 14)
                        + TextUtil::padLeft(value, 10);
        sf::Color colour = Theme::stateColour(step.vertexState.at(v));
        renderer.drawMono(window, row, left, cursorY, 13u, colour);
        cursorY = cursorY + 17.0f;
    }
    return cursorY + 8.0f;
}

// The queue, the stack, or whatever container the algorithm is currently holding. This is
// the single most important thing on the panel for Missions 1.2 through 4.1.
float StatePanel::drawFrontier(sf::RenderTarget& window, Renderer& renderer,
                               const Level& level, const AlgoStep& step, float y) {
    if (step.auxName.size() == 0) { return y; }

    float cursorY = drawSectionTitle(window, renderer, step.auxName, y);
    float left = Theme::panelLeft() + 16.0f;

    if (step.auxList.size() == 0) {
        renderer.drawText(window, "(empty)", left, cursorY, 13u, Theme::textMuted());
        return cursorY + 24.0f;
    }

    // Laid out as boxes in order, so a queue reads front-to-back and a stack reads
    // bottom-to-top the way the player drew it on paper.
    float x = left;
    for (int i = 0; i < step.auxList.size(); i = i + 1) {
        int id = step.auxList.at(i);
        std::string text;
        if (step.auxKind == AuxKind::RESIDUAL && id < level.graph.edgeCount()) {
            const Edge& edge = level.graph.edge(id);
            text = level.graph.labelOf(edge.from) + ">" + level.graph.labelOf(edge.to);
        } else {
            text = level.graph.labelOf(id);
        }

        // Measured in the face it is drawn in. These chips hold district labels set in the
        // fixed-width face, which is wider than the proportional one at the same size, so
        // measuring with the wrong face left the text hanging out of its own box.
        float w = renderer.monoWidth(text, 13u) + 16.0f;
        if (x + w > Theme::panelLeft() + Theme::panelWidth() - 16.0f) {
            x = left;
            cursorY = cursorY + 26.0f;
        }
        // The item at the front of the container is the one the algorithm will take next,
        // so it is lit and the rest are not. That is the whole of the neon budget here.
        bool front = (i == 0);
        renderer.drawChamfer(window, sf::Vector2f(x, cursorY), sf::Vector2f(w, 22.0f), 5.0f,
                             front ? sf::Color(16, 54, 70, 240) : sf::Color(20, 32, 48, 235),
                             front ? Theme::accent()
                                   : Theme::withAlpha(Theme::panelEdge(), 0.95f),
                             front ? 1.6f : 1.0f);
        renderer.drawMono(window, text, x + 7.0f, cursorY + 3.0f, 13u,
                          front ? Theme::accent() : Theme::textPrimary());
        x = x + w + 6.0f;
    }
    return cursorY + 34.0f;
}

float StatePanel::drawQuestion(sf::RenderTarget& window, Renderer& renderer,
                               const Question& question, float y) {
    float left = Theme::panelLeft() + 16.0f;
    float width = Theme::panelWidth() - 32.0f;

    y = drawSectionTitle(window, renderer, "QUESTION", y);
    y = renderer.drawWrapped(window, question.prompt, left, y, width, 13u,
                             Theme::textPrimary());
    y = y + 6.0f;

    if (question.kind != Question::CHOICE) {
        renderer.drawText(window, "Answer by clicking districts on the map, in order.",
                          left, y, 12u, Theme::textMuted());
        return y + 24.0f;
    }

    for (int i = 0; i < question.choices.size(); i = i + 1) {
        renderer.drawChamfer(window, sf::Vector2f(left, y - 2.0f),
                             sf::Vector2f(width, 26.0f), 6.0f,
                             sf::Color(18, 30, 45, 238),
                             Theme::withAlpha(Theme::panelEdge(), 0.95f), 1.0f);

        // The number is the key the player presses, so it is drawn as a key - a lit cap
        // at the left of the row - and never merely implied by the ordering.
        renderer.drawChamfer(window, sf::Vector2f(left + 5.0f, y + 2.0f),
                             sf::Vector2f(20.0f, 18.0f), 4.0f,
                             Theme::withAlpha(Theme::accent(), 0.16f),
                             Theme::withAlpha(Theme::accent(), 0.7f), 1.0f);
        renderer.drawMono(window, TextUtil::fromInt(i + 1), left + 11.0f, y + 3.0f,
                          13u, Theme::accent());
        renderer.drawText(window, question.choices.at(i), left + 36.0f, y + 3.0f, 13u,
                          Theme::textPrimary());
        y = y + 30.0f;
    }
    renderer.drawText(window, "press the number of your answer", left, y + 2.0f, 12u,
                      Theme::textMuted());
    return y + 24.0f;
}

float StatePanel::drawHeat(sf::RenderTarget& window, Renderer& renderer,
                           const ScoreManager& score, float y) {
    std::string title = score.isRouteLevel() ? "HEAT (travel cost + mistakes)"
                                             : "HEAT (mistakes only)";
    float cursorY = drawSectionTitle(window, renderer, title, y);
    float left = Theme::panelLeft() + 16.0f;
    float width = Theme::panelWidth() - 32.0f;

    renderer.drawChamfer(window, sf::Vector2f(left, cursorY), sf::Vector2f(width, 16.0f),
                         4.0f, sf::Color(13, 22, 34, 240),
                         Theme::withAlpha(Theme::panelEdge(), 0.95f), 1.0f);

    float fraction = (float)score.heat() / (float)score.capacity();
    if (fraction > 1.0f) { fraction = 1.0f; }

    // The bar warms as it fills: cyan while there is room, gold past half, red past three
    // quarters. The colour is a second reading of the same number the text gives, so the
    // player never has to work it out from the bar's length alone.
    if (fraction > 0.0f) {
        sf::Color level = Theme::accent();
        if (fraction > 0.75f)      { level = Theme::danger(); }
        else if (fraction > 0.50f) { level = Theme::gold(); }

        float filled = width * fraction;
        if (filled < 3.0f) { filled = 3.0f; }
        renderer.drawChamfer(window, sf::Vector2f(left, cursorY),
                             sf::Vector2f(filled, 16.0f), 4.0f,
                             Theme::withAlpha(level, 0.92f), sf::Color::Transparent, 0.0f);
    }

    // Tick marks across the track, one per unit of capacity where that is few enough to
    // be countable. A player watching the bar can then see how much a street cost them.
    if (score.capacity() > 0 && score.capacity() <= 30) {
        for (int i = 1; i < score.capacity(); i = i + 1) {
            sf::RectangleShape notch(sf::Vector2f(1.0f, 16.0f));
            notch.setPosition(
                sf::Vector2f(left + width * (float)i / (float)score.capacity(), cursorY));
            notch.setFillColor(Theme::withAlpha(sf::Color(0, 0, 0), 0.35f));
            window.draw(notch);
        }
    }

    renderer.drawMono(window,
                      TextUtil::fromInt(score.heat()) + " / "
                      + TextUtil::fromInt(score.capacity()),
                      left, cursorY + 20.0f, 13u,
                      fraction > 0.75f ? Theme::danger() : Theme::textPrimary());
    renderer.drawText(window,
                      std::string("mistakes ") + TextUtil::fromInt(score.mistakes()),
                      left + 86.0f, cursorY + 20.0f, 13u,
                      score.mistakes() > 0 ? Theme::danger() : Theme::textMuted());
    return cursorY + 44.0f;
}

void StatePanel::draw(sf::RenderTarget& window, Renderer& renderer, const Level& level,
                      const AlgoStep* step, int stepIndex, int stepCount,
                      const ScoreManager& score, const PanelFeedback& feedback,
                      int playerProgress, int playerTarget, bool autoPlaying,
                      int representationMode, const Question* question) {
    renderer.drawCard(window, sf::Vector2f(Theme::panelLeft(), 32.0f),
                      sf::Vector2f(Theme::panelWidth(), 756.0f),
                      sf::Color(18, 22, 31, 236), Theme::panelEdge(), 1.0f, 0.0f);

    float left = Theme::panelLeft() + 16.0f;
    float width = Theme::panelWidth() - 32.0f;
    float y = 44.0f;

    // A lit bar in the margin, level with the mission title, and the mission's number in
    // a tag beside it - the same tag the campaign map uses, so the player recognises the
    // mission they picked.
    sf::RectangleShape tab(sf::Vector2f(3.0f, 24.0f));
    tab.setPosition(sf::Vector2f(Theme::panelLeft() + 7.0f, y + 1.0f));
    tab.setFillColor(Theme::accent());
    window.draw(tab);

    renderer.drawChamfer(window, sf::Vector2f(left, y), sf::Vector2f(44.0f, 22.0f), 5.0f,
                         Theme::withAlpha(Theme::accent(), 0.14f),
                         Theme::withAlpha(Theme::accent(), 0.65f), 1.0f);
    renderer.drawMono(window, level.code, left + 8.0f, y + 3.0f, 14u, Theme::accent());

    renderer.drawDisplay(window, level.name, left + 54.0f, y + 1.0f, 19u,
                         Theme::textPrimary(), 1.6f);
    y = y + 28.0f;
    renderer.drawText(window, level.concepts, left, y, 13u, Theme::textMuted());
    y = y + 22.0f;

    // A rule closing the header off from the briefing below it.
    sf::RectangleShape headRule(sf::Vector2f(width, 1.0f));
    headRule.setPosition(sf::Vector2f(left, y - 6.0f));
    headRule.setFillColor(Theme::withAlpha(Theme::panelEdge(), 0.9f));
    window.draw(headRule);

    y = renderer.drawWrapped(window, level.briefing, left, y, width, 13u,
                             Theme::textPrimary());
    y = y + 10.0f;

    if (question != 0) { y = drawQuestion(window, renderer, *question, y); }

    // Mission 1.1 shows the three representations here instead of an algorithm trace,
    // because comparing them is the mission.
    if (level.algorithm == AlgorithmKind::NONE) {
        std::string title = "ADJACENCY LIST   (TAB to switch)";
        std::string body = level.graph.adjacencyListText();
        if (representationMode == 1) {
            title = "ADJACENCY MATRIX   (TAB to switch)";
            body = level.graph.adjacencyMatrixText();
        } else if (representationMode == 2) {
            title = "EDGE LIST   (TAB to switch)";
            body = level.graph.edgeListText();
        }
        y = drawSectionTitle(window, renderer, title, y);

        std::string line;
        for (int i = 0; i <= (int)body.size(); i = i + 1) {
            char c = (i < (int)body.size()) ? body[i] : '\n';
            if (c == '\n') {
                renderer.drawMono(window, line, left, y, 12u, Theme::textPrimary());
                y = y + 16.0f;
                line.clear();
            } else {
                line += c;
            }
        }
        y = y + 8.0f;
    } else {
        y = drawSectionTitle(window, renderer, "ALGORITHM STATE", y);
        std::string position = (stepCount > 0)
            ? (std::string("step ") + TextUtil::fromInt(stepIndex + 1) + " of "
               + TextUtil::fromInt(stepCount) + (autoPlaying ? "   [running]" : ""))
            : std::string("not started");
        renderer.drawMono(window, position, left, y, 13u,
                          autoPlaying ? Theme::accent() : Theme::textMuted());
        y = y + 20.0f;

        if (step != 0) {
            y = renderer.drawWrapped(window, step->message, left, y, width, 13u,
                                     Theme::textPrimary());
            y = y + 8.0f;
            y = drawFrontier(window, renderer, level, *step, y);
            y = drawAuxTable(window, renderer, level, *step, y);
        } else {
            renderer.drawText(window, "Press STEP or RUN to start the algorithm.", left, y,
                              13u, Theme::textMuted());
            y = y + 24.0f;
        }
    }

    // --- fixed footer: progress, heat, feedback, controls -----------------------------
    float footer = 560.0f;
    if (y > footer) { footer = y; }

    std::string progress = std::string("your answer: ") + TextUtil::fromInt(playerProgress)
                         + " of " + TextUtil::fromInt(playerTarget);
    renderer.drawText(window, progress, left, footer, 13u, Theme::textMuted());
    footer = footer + 22.0f;

    footer = drawHeat(window, renderer, score, footer);

    if (feedback.text.size() > 0) {
        sf::Color colour = Theme::textPrimary();
        if (feedback.kind == PanelFeedback::GOOD) { colour = Theme::good(); }
        if (feedback.kind == PanelFeedback::BAD)  { colour = Theme::danger(); }
        footer = renderer.drawWrapped(window, feedback.text, left, footer, width, 13u, colour);
    }

    // The controls, drawn as caps rather than as a sentence, so the operational keys of
    // this screen look like part of the machine. The strings are unchanged; only their
    // presentation is.
    {
        const char* keys[5];
        const char* what[5];
        keys[0] = "SPACE";     what[0] = "step";
        keys[1] = "R";         what[1] = "run";
        keys[2] = "BKSP";      what[2] = "restart";
        keys[3] = "ENTER";     what[3] = "submit";
        keys[4] = "ESC";       what[4] = "map";

        sf::RectangleShape footRule(sf::Vector2f(width, 1.0f));
        footRule.setPosition(sf::Vector2f(left, 758.0f));
        footRule.setFillColor(Theme::withAlpha(Theme::panelEdge(), 0.9f));
        window.draw(footRule);

        float x = left;
        for (int i = 0; i < 5; i = i + 1) {
            float capWidth = renderer.displayWidth(std::string(keys[i]), 10u, 1.2f) + 12.0f;
            renderer.drawChamfer(window, sf::Vector2f(x, 768.0f),
                                 sf::Vector2f(capWidth, 16.0f), 3.5f,
                                 sf::Color(18, 30, 45, 235),
                                 Theme::withAlpha(Theme::accent(), 0.45f), 1.0f);
            renderer.drawDisplay(window, std::string(keys[i]), x + 6.0f, 769.0f, 10u,
                                 Theme::accent(), 1.2f);
            x = x + capWidth + 4.0f;
            renderer.drawText(window, std::string(what[i]), x, 768.0f, 12u,
                              Theme::textMuted());
            x = x + renderer.textWidth(std::string(what[i]), 12u) + 11.0f;
        }
    }
}

} // namespace vh
