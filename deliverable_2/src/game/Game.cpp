#include "game/Game.h"
#include "core/TextUtil.h"

namespace vh {

Game::Game()
    : window(), renderer(), panel(), campaign(), score(), animation(), overlay(), feedback(),
      blankStep(), screen(ScreenId::MENU), currentLevel(0), menuIndex(0), mapIndex(0),
      representationMode(0), lastSolved(false), lastStars(0), running(true) {}

int Game::run() {
    window.create(sf::VideoMode({Theme::windowWidth(), Theme::windowHeight()}),
                  "Vault Heist: The Escape Network");
    window.setFramerateLimit(60);

    if (!renderer.loadFont()) {
        // Without a face nothing can be labelled, and an unlabelled graph teaches nothing.
        // Say so plainly instead of opening a window full of blank circles.
        return 2;
    }

    sf::Clock clock;
    while (window.isOpen() && running) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            handleEvent(*event);
        }

        float seconds = clock.restart().asSeconds();
        if (screen == ScreenId::LEVEL) { animation.update(seconds); }

        window.clear(Theme::background());
        if (screen == ScreenId::MENU)        { drawMenu(); }
        else if (screen == ScreenId::MAP)    { drawMap(); }
        else if (screen == ScreenId::LEVEL)  { drawLevel(); }
        else if (screen == ScreenId::RESULT) { drawResult(); }
        else                                 { drawHelp(); }
        window.display();
    }

    if (window.isOpen()) { window.close(); }
    return 0;
}

// =====================================================================================
// input
// =====================================================================================

void Game::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        running = false;
        return;
    }
    if (const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>()) {
        handleKey(key->code);
        return;
    }
    if (const sf::Event::MouseButtonPressed* click
            = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            handleClick(sf::Vector2f((float)click->position.x, (float)click->position.y));
        }
        return;
    }
    if (const sf::Event::MouseMoved* move = event.getIf<sf::Event::MouseMoved>()) {
        handleHover(sf::Vector2f((float)move->position.x, (float)move->position.y));
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    if (screen == ScreenId::MENU) {
        if (key == sf::Keyboard::Key::Up)   { menuIndex = (menuIndex + 2) % 3; }
        if (key == sf::Keyboard::Key::Down) { menuIndex = (menuIndex + 1) % 3; }
        if (key == sf::Keyboard::Key::Enter) {
            if (menuIndex == 0) { screen = ScreenId::MAP; }
            else if (menuIndex == 1) { screen = ScreenId::HELP; }
            else { running = false; }
        }
        if (key == sf::Keyboard::Key::Escape) { running = false; }
        return;
    }

    if (screen == ScreenId::HELP) {
        if (key == sf::Keyboard::Key::Escape || key == sf::Keyboard::Key::Enter) {
            screen = ScreenId::MENU;
        }
        return;
    }

    if (screen == ScreenId::MAP) {
        int count = campaign.levelCount();
        if (key == sf::Keyboard::Key::Up)    { mapIndex = (mapIndex + count - 2) % count; }
        if (key == sf::Keyboard::Key::Down)  { mapIndex = (mapIndex + 2) % count; }
        if (key == sf::Keyboard::Key::Left)  { mapIndex = (mapIndex + count - 1) % count; }
        if (key == sf::Keyboard::Key::Right) { mapIndex = (mapIndex + 1) % count; }
        if (key == sf::Keyboard::Key::Enter && campaign.isUnlocked(mapIndex)) {
            enterLevel(mapIndex);
        }
        if (key == sf::Keyboard::Key::Escape) { screen = ScreenId::MENU; }
        return;
    }

    if (screen == ScreenId::RESULT) {
        if (key == sf::Keyboard::Key::Enter)  { screen = ScreenId::MAP; }
        if (key == sf::Keyboard::Key::R)      { enterLevel(currentLevel); }
        if (key == sf::Keyboard::Key::Escape) { screen = ScreenId::MAP; }
        return;
    }

    // --- the level screen: Section 6.2's required controls ---------------------------
    if (key == sf::Keyboard::Key::Space) {        // Step
        animation.stop();
        animation.step();
    }
    if (key == sf::Keyboard::Key::R) {            // Run
        animation.toggleRun();
    }
    if (key == sf::Keyboard::Key::Backspace) {    // Restart
        restartLevel();
    }
    if (key == sf::Keyboard::Key::Enter) {        // Submit, for the set-answer missions
        submitAnswer();
    }
    if (key == sf::Keyboard::Key::Left)  { animation.stop(); animation.back(); }
    if (key == sf::Keyboard::Key::Right) { animation.stop(); animation.step(); }
    if (key == sf::Keyboard::Key::Tab) {
        representationMode = (representationMode + 1) % 3;
    }
    if (key == sf::Keyboard::Key::Escape) {
        animation.stop();
        screen = ScreenId::MAP;
    }
}

void Game::handleHover(sf::Vector2f point) {
    if (screen != ScreenId::LEVEL) { return; }
    if (point.x > Theme::canvasWidth()) {
        overlay.hoverVertex = -1;
        overlay.hoverEdge = -1;
        return;
    }
    const Graph& graph = activeLevel().graph;
    overlay.hoverVertex = Renderer::vertexAt(graph, point);
    overlay.hoverEdge = (overlay.hoverVertex >= 0) ? -1 : Renderer::edgeAt(graph, point);
}

void Game::handleClick(sf::Vector2f point) {
    if (screen == ScreenId::MENU) {
        // The three menu rows, as drawn by drawMenu.
        for (int i = 0; i < 3; i = i + 1) {
            float rowY = 420.0f + (float)i * 52.0f;
            if (point.y >= rowY && point.y <= rowY + 40.0f) {
                menuIndex = i;
                handleKey(sf::Keyboard::Key::Enter);
                return;
            }
        }
        return;
    }

    if (screen == ScreenId::MAP) {
        for (int i = 0; i < campaign.levelCount(); i = i + 1) {
            float x = 120.0f + (float)(i % 2) * 520.0f;
            float y = 170.0f + (float)(i / 2) * 112.0f;
            if (point.x >= x && point.x <= x + 480.0f && point.y >= y && point.y <= y + 92.0f) {
                mapIndex = i;
                if (campaign.isUnlocked(i)) { enterLevel(i); }
                return;
            }
        }
        return;
    }

    if (screen == ScreenId::RESULT) {
        screen = ScreenId::MAP;
        return;
    }

    if (screen != ScreenId::LEVEL) { return; }
    if (point.x > Theme::canvasWidth()) { return; }

    const Graph& graph = activeLevel().graph;
    int vertex = Renderer::vertexAt(graph, point);
    if (vertex >= 0) { onVertexClicked(vertex); return; }
    int edge = Renderer::edgeAt(graph, point);
    if (edge >= 0) { onEdgeClicked(edge); }
}

// =====================================================================================
// level flow
// =====================================================================================

void Game::enterLevel(int index) {
    currentLevel = index;
    screen = ScreenId::LEVEL;
    representationMode = 0;
    restartLevel();
}

void Game::restartLevel() {
    Level& level = activeLevel();

    score.beginLevel(level);
    overlay.reset(level.graph);
    overlay.edgeLabelMode = (level.algorithm == AlgorithmKind::MAXFLOW)
                          ? CanvasOverlay::LABEL_CAPACITY
                          : CanvasOverlay::LABEL_WEIGHT;
    if (level.algorithm == AlgorithmKind::KAHN
        || level.algorithm == AlgorithmKind::BIPARTITE
        || level.algorithm == AlgorithmKind::CRITICAL) {
        overlay.edgeLabelMode = CanvasOverlay::LABEL_NONE;
    }

    pickedVertices.clear();
    pickedEdges.clear();

    // A blank snapshot, so the canvas is drawable before the algorithm has been started.
    blankStep = AlgoStep();
    blankStep.vertexState.resize(level.graph.vertexCount(), VisState::UNUSED);
    blankStep.edgeState.resize(level.graph.edgeCount(), VisState::UNUSED);
    blankStep.vertexState.fill(VisState::UNUSED);
    blankStep.edgeState.fill(VisState::UNUSED);

    animation.attach(&level.referenceTrace);

    feedback.kind = PanelFeedback::NEUTRAL;
    feedback.text = level.question;
    lastSolved = false;
    lastStars = 0;
}

void Game::finishLevel(bool solved) {
    const Level& level = activeLevel();
    animation.stop();
    lastSolved = solved;
    lastStars = score.starsEarned(solved, level.reference.value, level.reference.value);
    campaign.recordStars(currentLevel, lastStars);
    screen = ScreenId::RESULT;
}

int Game::playerProgress() const {
    const Level& level = activeLevel();
    if (level.interaction == InteractionKind::VERTEX_SEQUENCE) { return pickedVertices.size(); }
    if (level.interaction == InteractionKind::EDGE_SEQUENCE)   { return pickedEdges.size(); }
    if (level.interaction == InteractionKind::EDGE_SET)        { return pickedEdges.size(); }
    if (level.interaction == InteractionKind::VERTEX_SET)      { return pickedVertices.size(); }
    if (level.interaction == InteractionKind::CRITICAL_SET) {
        return pickedVertices.size() + pickedEdges.size();
    }
    int assigned = 0;
    for (int v = 0; v < overlay.vertexMark.size(); v = v + 1) {
        if (overlay.vertexMark.at(v) > 0) { assigned = assigned + 1; }
    }
    return assigned;
}

// A reminder of the rule the player is applying. It names the rule, never the answer: being
// told which district comes next would remove the only decision the mission contains.
std::string Game::ruleReminder() const {
    const Level& level = activeLevel();
    if (level.algorithm == AlgorithmKind::BFS) {
        return "BFS takes the district that has been waiting on the queue longest.";
    }
    if (level.algorithm == AlgorithmKind::DIJKSTRA) {
        return "Dijkstra settles the unsettled district with the smallest tentative distance.";
    }
    if (level.algorithm == AlgorithmKind::KRUSKAL) {
        return "Kruskal takes the cheapest street left whose two ends are still in different "
               "components.";
    }
    if (level.algorithm == AlgorithmKind::PRIM) {
        return "Prim takes the cheapest street with exactly one end already inside the tree.";
    }
    if (level.algorithm == AlgorithmKind::KAHN) {
        return "Kahn places a job only once nothing it depends on is still unplaced.";
    }
    return "Press SPACE to step the algorithm and watch what it does next.";
}

void Game::acceptSequenceStep(bool correct, const std::string& goodText,
                              const std::string& badText) {
    if (correct) {
        feedback.kind = PanelFeedback::GOOD;
        feedback.text = goodText;
        return;
    }
    score.registerMistake(badText);
    feedback.kind = PanelFeedback::BAD;
    feedback.text = badText + "  " + ruleReminder();
    if (score.budgetExhausted()) { finishLevel(false); }
}

void Game::onVertexClicked(int vertex) {
    Level& level = activeLevel();
    const Graph& graph = level.graph;

    if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
        int position = pickedVertices.size();
        if (position >= level.expectedVertexOrder.size()) { return; }
        int expected = level.expectedVertexOrder.at(position);

        if (vertex == expected) {
            pickedVertices.push(vertex);
            overlay.vertexMark[vertex] = 0;
            overlay.vertexOrder[vertex] = position;

            // Section 2.2: on a route mission, crossing a street costs heat equal to its
            // travel cost. The street used is the one the reference run arrived by.
            if (level.routeLevel) {
                int arrivedBy = level.reference.parentEdge.at(vertex);
                if (arrivedBy >= 0) { score.addTravelHeat(graph.edge(arrivedBy).weight); }
            }

            std::string detail = graph.labelOf(vertex) + " is next.";
            if (level.algorithm == AlgorithmKind::DIJKSTRA) {
                detail = graph.labelOf(vertex) + " settles at distance "
                       + TextUtil::fromDistance(level.reference.dist.at(vertex),
                                                Graph::infinity()) + ".";
            } else if (level.algorithm == AlgorithmKind::BFS) {
                detail = graph.labelOf(vertex) + " comes off the queue at distance "
                       + TextUtil::fromInt(level.reference.dist.at(vertex)) + " streets.";
            } else if (level.algorithm == AlgorithmKind::KAHN) {
                detail = graph.labelOf(vertex) + " has nothing left waiting on it.";
            }
            acceptSequenceStep(true, std::string("Correct. ") + detail, "");

            if (pickedVertices.size() == level.expectedVertexOrder.size()) {
                finishLevel(true);
            }
        } else {
            acceptSequenceStep(false, "",
                graph.labelOf(vertex) + " is not the one.");
        }
        return;
    }

    if (level.interaction == InteractionKind::VERTEX_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        int existing = pickedVertices.indexOf(vertex);
        if (existing >= 0) {
            // Clicking again takes it back: picking a set should be editable, since an
            // honest mistake while building a set is not the same as a wrong answer.
            IntArray kept;
            for (int i = 0; i < pickedVertices.size(); i = i + 1) {
                if (pickedVertices.at(i) != vertex) { kept.push(pickedVertices.at(i)); }
            }
            pickedVertices = kept;
            overlay.vertexMark[vertex] = -1;
        } else {
            pickedVertices.push(vertex);
            overlay.vertexMark[vertex] = 0;
        }
        feedback.kind = PanelFeedback::NEUTRAL;
        feedback.text = std::string("Selected ") + TextUtil::fromInt(playerProgress())
                      + ". Press ENTER when the selection is complete.";
        return;
    }

    if (level.interaction == InteractionKind::TWO_COLOUR) {
        int mark = overlay.vertexMark.at(vertex);
        overlay.vertexMark[vertex] = (mark == 1) ? 2 : 1;
        feedback.kind = PanelFeedback::NEUTRAL;
        feedback.text = graph.labelOf(vertex) + " moved to crew "
                      + (overlay.vertexMark.at(vertex) == 1 ? "A" : "B")
                      + ". Press ENTER when every street joins opposite crews.";
        return;
    }
}

void Game::onEdgeClicked(int edge) {
    Level& level = activeLevel();
    const Graph& graph = level.graph;
    const Edge& street = graph.edge(edge);
    std::string name = graph.labelOf(street.from) + "-" + graph.labelOf(street.to);

    if (level.interaction == InteractionKind::EDGE_SEQUENCE) {
        int position = pickedEdges.size();
        if (position >= level.expectedEdgeOrder.size()) { return; }
        int expected = level.expectedEdgeOrder.at(position);

        if (edge == expected) {
            pickedEdges.push(edge);
            overlay.edgeMark[edge] = 0;
            overlay.edgeOrder[edge] = position;

            long long runningTotal = 0;
            for (int i = 0; i < pickedEdges.size(); i = i + 1) {
                runningTotal = runningTotal + graph.edge(pickedEdges.at(i)).weight;
            }
            acceptSequenceStep(true,
                std::string("Correct. ") + name + " at cost "
                + TextUtil::fromInt(street.weight) + " joins two parts that were separate; "
                "tree cost so far " + TextUtil::fromInt(runningTotal) + ".", "");

            if (pickedEdges.size() == level.expectedEdgeOrder.size()) { finishLevel(true); }
        } else {
            std::string why = name + " is not the one taken next.";
            if (level.expectedEdgeOrder.contains(edge)) {
                why = name + " does belong to the tree, but not yet - cost order decides "
                      "when.";
            } else {
                why = name + " is never taken: by the time it is reached, both of its ends "
                      "are already joined, so it would close a cycle.";
            }
            acceptSequenceStep(false, "", why);
        }
        return;
    }

    if (level.interaction == InteractionKind::EDGE_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        int existing = pickedEdges.indexOf(edge);
        if (existing >= 0) {
            IntArray kept;
            for (int i = 0; i < pickedEdges.size(); i = i + 1) {
                if (pickedEdges.at(i) != edge) { kept.push(pickedEdges.at(i)); }
            }
            pickedEdges = kept;
            overlay.edgeMark[edge] = -1;
        } else {
            pickedEdges.push(edge);
            overlay.edgeMark[edge] = 0;
        }
        feedback.kind = PanelFeedback::NEUTRAL;
        feedback.text = std::string("Selected ") + TextUtil::fromInt(playerProgress())
                      + ". Press ENTER when the selection is complete.";
    }
}

// Compares a set answer. Both directions matter: a selection that is missing something is
// as wrong as one with an extra, and the feedback says which it was.
static bool sameSet(const IntArray& picked, const IntArray& expected, int& missing,
                    int& extra) {
    missing = 0;
    extra = 0;
    for (int i = 0; i < expected.size(); i = i + 1) {
        if (!picked.contains(expected.at(i))) { missing = missing + 1; }
    }
    for (int i = 0; i < picked.size(); i = i + 1) {
        if (!expected.contains(picked.at(i))) { extra = extra + 1; }
    }
    return missing == 0 && extra == 0;
}

void Game::submitAnswer() {
    Level& level = activeLevel();
    const Graph& graph = level.graph;

    if (level.interaction == InteractionKind::VERTEX_SEQUENCE
        || level.interaction == InteractionKind::EDGE_SEQUENCE) {
        feedback.kind = PanelFeedback::NEUTRAL;
        feedback.text = "This mission is answered by clicking in order; there is nothing to "
                        "submit. " + ruleReminder();
        return;
    }

    if (level.interaction == InteractionKind::TWO_COLOUR) {
        int unassigned = 0;
        for (int v = 0; v < graph.vertexCount(); v = v + 1) {
            if (overlay.vertexMark.at(v) <= 0) { unassigned = unassigned + 1; }
        }
        if (unassigned > 0) {
            feedback.kind = PanelFeedback::BAD;
            feedback.text = TextUtil::fromInt(unassigned)
                          + " district(s) are still on no crew. Click each one to place it.";
            return;
        }

        int clash = -1;
        for (int e = 0; e < graph.edgeCount() && clash < 0; e = e + 1) {
            const Edge& street = graph.edge(e);
            if (overlay.vertexMark.at(street.from) == overlay.vertexMark.at(street.to)) {
                clash = e;
            }
        }
        if (clash >= 0) {
            const Edge& street = graph.edge(clash);
            score.registerMistake("same-crew street");
            feedback.kind = PanelFeedback::BAD;
            feedback.text = graph.labelOf(street.from) + " and " + graph.labelOf(street.to)
                          + " are joined by a street but are on the same crew. Two districts "
                            "one street apart must be split.";
            if (score.budgetExhausted()) { finishLevel(false); }
            return;
        }
        finishLevel(true);
        return;
    }

    int missingVertices = 0;
    int extraVertices = 0;
    int missingEdges = 0;
    int extraEdges = 0;
    bool verticesOk = true;
    bool edgesOk = true;

    if (level.interaction == InteractionKind::VERTEX_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        verticesOk = sameSet(pickedVertices, level.expectedVertexSet, missingVertices,
                             extraVertices);
    }
    if (level.interaction == InteractionKind::EDGE_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        edgesOk = sameSet(pickedEdges, level.expectedEdgeSet, missingEdges, extraEdges);
    }

    if (verticesOk && edgesOk) {
        finishLevel(true);
        return;
    }

    std::string why;
    if (missingVertices > 0) {
        why += TextUtil::fromInt(missingVertices) + " district(s) missing. ";
    }
    if (extraVertices > 0) {
        why += TextUtil::fromInt(extraVertices) + " district(s) should not be there. ";
    }
    if (missingEdges > 0) {
        why += TextUtil::fromInt(missingEdges) + " street(s) missing. ";
    }
    if (extraEdges > 0) {
        why += TextUtil::fromInt(extraEdges) + " street(s) should not be there. ";
    }

    score.registerMistake(why);
    feedback.kind = PanelFeedback::BAD;
    feedback.text = why + "Adjust the selection and submit again.";
    if (score.budgetExhausted()) { finishLevel(false); }
}

std::string Game::referenceAnswerText() const {
    const Level& level = activeLevel();
    const Graph& graph = level.graph;
    std::string out = level.reference.summary;
    if (out.size() == 0) {
        out = "Districts with three or more streets: ";
        for (int i = 0; i < level.expectedVertexSet.size(); i = i + 1) {
            if (i > 0) { out += ", "; }
            out += graph.labelOf(level.expectedVertexSet.at(i));
        }
        out += ".";
    }

    if (level.expectedVertexOrder.size() > 0) {
        out += "\nOrder: ";
        for (int i = 0; i < level.expectedVertexOrder.size(); i = i + 1) {
            if (i > 0) { out += " -> "; }
            out += graph.labelOf(level.expectedVertexOrder.at(i));
        }
    }
    if (level.expectedEdgeOrder.size() > 0) {
        out += "\nStreets taken: ";
        for (int i = 0; i < level.expectedEdgeOrder.size(); i = i + 1) {
            const Edge& e = graph.edge(level.expectedEdgeOrder.at(i));
            if (i > 0) { out += ", "; }
            out += graph.labelOf(e.from) + "-" + graph.labelOf(e.to) + "("
                 + TextUtil::fromInt(e.weight) + ")";
        }
    }
    if (level.expectedVertexSet.size() > 0 && level.algorithm != AlgorithmKind::NONE) {
        out += "\nDistricts: ";
        for (int i = 0; i < level.expectedVertexSet.size(); i = i + 1) {
            if (i > 0) { out += ", "; }
            out += graph.labelOf(level.expectedVertexSet.at(i));
        }
    }
    if (level.expectedEdgeSet.size() > 0) {
        out += "\nStreets: ";
        for (int i = 0; i < level.expectedEdgeSet.size(); i = i + 1) {
            const Edge& e = graph.edge(level.expectedEdgeSet.at(i));
            if (i > 0) { out += ", "; }
            out += graph.labelOf(e.from) + "-" + graph.labelOf(e.to);
        }
    }
    return out;
}

} // namespace vh
