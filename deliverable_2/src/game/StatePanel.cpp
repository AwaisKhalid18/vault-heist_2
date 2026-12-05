#include "game/StatePanel.h"
#include "core/TextUtil.h"

namespace vh {

StatePanel::StatePanel() {}

float StatePanel::drawSectionTitle(sf::RenderTarget& window, Renderer& renderer,
                                   const std::string& title, float y) {
    renderer.drawText(window, title, Theme::panelLeft() + 16.0f, y, 13u, Theme::textMuted());
    sf::RectangleShape rule(sf::Vector2f(Theme::panelWidth() - 32.0f, 1.0f));
    rule.setPosition(sf::Vector2f(Theme::panelLeft() + 16.0f, y + 18.0f));
    rule.setFillColor(Theme::panelEdge());
    window.draw(rule);
    return y + 26.0f;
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

        float w = renderer.textWidth(text, 13u) + 14.0f;
        if (x + w > Theme::panelLeft() + Theme::panelWidth() - 16.0f) {
            x = left;
            cursorY = cursorY + 26.0f;
        }
        sf::RectangleShape box(sf::Vector2f(w, 22.0f));
        box.setPosition(sf::Vector2f(x, cursorY));
        box.setFillColor(sf::Color(32, 42, 60));
        box.setOutlineColor(i == 0 ? Theme::accent() : Theme::panelEdge());
        box.setOutlineThickness(1.0f);
        window.draw(box);
        renderer.drawTextCentred(window, text, x + w / 2.0f, cursorY + 3.0f, 13u,
                                 Theme::textPrimary());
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
        sf::RectangleShape box(sf::Vector2f(width, 26.0f));
        box.setPosition(sf::Vector2f(left, y - 2.0f));
        box.setFillColor(sf::Color(30, 34, 44));
        box.setOutlineColor(Theme::panelEdge());
        box.setOutlineThickness(1.0f);
        window.draw(box);

        // The number is the answer key the player types, so it is drawn, never implied.
        renderer.drawMono(window, TextUtil::fromInt(i + 1) + " )", left + 8.0f, y + 3.0f,
                          13u, Theme::accent());
        renderer.drawText(window, question.choices.at(i), left + 42.0f, y + 3.0f, 13u,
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

    sf::RectangleShape track(sf::Vector2f(width, 16.0f));
    track.setPosition(sf::Vector2f(left, cursorY));
    track.setFillColor(sf::Color(32, 36, 46));
    track.setOutlineColor(Theme::panelEdge());
    track.setOutlineThickness(1.0f);
    window.draw(track);

    float fraction = (float)score.heat() / (float)score.capacity();
    if (fraction > 1.0f) { fraction = 1.0f; }
    if (fraction > 0.0f) {
        sf::RectangleShape fill(sf::Vector2f(width * fraction, 16.0f));
        fill.setPosition(sf::Vector2f(left, cursorY));
        fill.setFillColor(fraction > 0.75f ? Theme::danger() : Theme::accent());
        window.draw(fill);
    }

    std::string readout = TextUtil::fromInt(score.heat()) + " / "
                        + TextUtil::fromInt(score.capacity()) + "    mistakes "
                        + TextUtil::fromInt(score.mistakes());
    renderer.drawText(window, readout, left, cursorY + 20.0f, 13u, Theme::textMuted());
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

    // A short gold bar in the margin, level with the mission title.
    sf::RectangleShape tab(sf::Vector2f(3.0f, 22.0f));
    tab.setPosition(sf::Vector2f(Theme::panelLeft() + 7.0f, y + 2.0f));
    tab.setFillColor(Theme::accent());
    window.draw(tab);

    renderer.drawText(window, level.code + "  " + level.name, left, y, 20u, Theme::accent());
    y = y + 28.0f;
    renderer.drawText(window, level.concepts, left, y, 13u, Theme::textMuted());
    y = y + 24.0f;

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
        renderer.drawText(window, position, left, y, 13u, Theme::textMuted());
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

    renderer.drawText(window,
        "SPACE step    R run    BACKSPACE restart    ENTER submit    ESC map",
        left, 766.0f, 12u, Theme::textMuted());
}

} // namespace vh
