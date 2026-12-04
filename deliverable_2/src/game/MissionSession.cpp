#include "game/MissionSession.h"
#include "core/TextUtil.h"

namespace vh {

void CanvasOverlay::reset(const Graph& graph) {
    int n = graph.vertexCount();
    int m = graph.edgeCount();
    vertexMark.resize(n, -1);  vertexMark.fill(-1);
    edgeMark.resize(m, -1);    edgeMark.fill(-1);
    vertexOrder.resize(n, -1); vertexOrder.fill(-1);
    edgeOrder.resize(m, -1);   edgeOrder.fill(-1);
    hoverVertex = -1;
    hoverEdge = -1;
}

MissionSession::MissionSession()
    : active(0), tally(), playback(), marks(), message(), blank(),
      stage(0), answeredClicks(0), finished(false), solved(false), earnedStars(0) {}

void MissionSession::begin(Level* level) {
    active = level;
    restart();
}

void MissionSession::restart() {
    if (active == 0) { return; }
    Level& level = *active;

    tally.beginLevel(level);
    marks.reset(level.graph);

    marks.edgeLabelMode = (level.algorithm == AlgorithmKind::MAXFLOW)
                        ? CanvasOverlay::LABEL_CAPACITY
                        : CanvasOverlay::LABEL_WEIGHT;
    if (level.algorithm == AlgorithmKind::KAHN
        || level.algorithm == AlgorithmKind::BIPARTITE
        || level.algorithm == AlgorithmKind::CRITICAL) {
        marks.edgeLabelMode = CanvasOverlay::LABEL_NONE;
    }

    pickedVertices.clear();
    pickedEdges.clear();
    pickedPath.clear();
    stage = 0;
    answeredClicks = 0;

    blank = AlgoStep();
    blank.vertexState.resize(level.graph.vertexCount(), VisState::UNUSED);
    blank.edgeState.resize(level.graph.edgeCount(), VisState::UNUSED);
    blank.vertexState.fill(VisState::UNUSED);
    blank.edgeState.fill(VisState::UNUSED);

    playback.attach(&level.referenceTrace);

    message.kind = PanelFeedback::NEUTRAL;
    message.text = level.question;
    finished = false;
    solved = false;
    earnedStars = 0;
}

const AlgoStep& MissionSession::displayedStep() const {
    const AlgoStep* step = playback.current();
    return (step != 0) ? *step : blank;
}

int MissionSession::progress() const {
    if (active == 0) { return 0; }
    // Inside a follow-up, stage 0 is already banked; add what this stage has taken.
    if (stage > 0) { return answeredClicks + pickedPath.size(); }
    int kind = active->interaction;
    if (kind == InteractionKind::VERTEX_SEQUENCE) { return pickedVertices.size(); }
    if (kind == InteractionKind::EDGE_SEQUENCE)   { return pickedEdges.size(); }
    if (kind == InteractionKind::EDGE_SET)        { return pickedEdges.size(); }
    if (kind == InteractionKind::VERTEX_SET)      { return pickedVertices.size(); }
    if (kind == InteractionKind::CRITICAL_SET) {
        return pickedVertices.size() + pickedEdges.size();
    }
    int assigned = 0;
    for (int v = 0; v < marks.vertexMark.size(); v = v + 1) {
        if (marks.vertexMark.at(v) > 0) { assigned = assigned + 1; }
    }
    return assigned;
}

// Names the rule the player is applying, never the answer: being told which district comes
// next would remove the only decision the mission contains.
std::string MissionSession::ruleReminder() const {
    if (active == 0) { return std::string(""); }
    int algorithm = active->algorithm;
    if (algorithm == AlgorithmKind::BFS) {
        return "BFS takes the district that has been waiting on the queue longest.";
    }
    if (algorithm == AlgorithmKind::DIJKSTRA) {
        return "Dijkstra settles the unsettled district with the smallest tentative distance.";
    }
    if (algorithm == AlgorithmKind::KRUSKAL) {
        return "Kruskal takes the cheapest street left whose two ends are still in different "
               "components.";
    }
    if (algorithm == AlgorithmKind::PRIM) {
        return "Prim takes the cheapest street with exactly one end already inside the tree.";
    }
    if (algorithm == AlgorithmKind::KAHN) {
        return "Kahn places a job only once nothing it depends on is still unplaced.";
    }
    return "Press SPACE to step the algorithm and watch what it does next.";
}

void MissionSession::registerCorrect(const std::string& detail) {
    message.kind = PanelFeedback::GOOD;
    message.text = std::string("Correct. ") + detail;
}

void MissionSession::registerWrong(const std::string& why) {
    tally.registerMistake(why);
    message.kind = PanelFeedback::BAD;
    message.text = why + "  " + ruleReminder();
    if (tally.budgetExhausted()) { finish(false); }
}

void MissionSession::finish(bool wasSolved) {
    playback.stop();
    finished = true;
    solved = wasSolved;
    earnedStars = tally.starsEarned(wasSolved, active->reference.value,
                                    active->reference.value);
}

const Question* MissionSession::activeQuestion() const {
    if (active == 0 || stage <= 0 || stage > active->followUps.size()) { return 0; }
    return &active->followUps.at(stage - 1);
}

std::string MissionSession::activePrompt() const {
    if (active == 0) { return std::string(""); }
    const Question* question = activeQuestion();
    return (question != 0) ? question->prompt : active->question;
}

// A mission runs in stages: stage 0 is the interaction the level was built around, and
// stages 1..n are its follow-ups. A mission with no follow-ups finishes the moment stage 0
// is answered, which is what every mission but 1.1, 1.2 and 2.1 does.
void MissionSession::advanceStage() {
    if (active == 0) { return; }

    // Bank what this stage cost, so the progress readout keeps counting upwards.
    if (stage == 0) {
        int kind = active->interaction;
        if (kind == InteractionKind::VERTEX_SEQUENCE)    { answeredClicks = pickedVertices.size(); }
        else if (kind == InteractionKind::EDGE_SEQUENCE) { answeredClicks = pickedEdges.size(); }
        else if (kind == InteractionKind::VERTEX_SET)    { answeredClicks = pickedVertices.size(); }
        else if (kind == InteractionKind::EDGE_SET)      { answeredClicks = pickedEdges.size(); }
        else if (kind == InteractionKind::CRITICAL_SET)  {
            answeredClicks = pickedVertices.size() + pickedEdges.size();
        } else {
            answeredClicks = active->graph.vertexCount();
        }
    } else {
        const Question& done = active->followUps.at(stage - 1);
        answeredClicks = answeredClicks
                       + ((done.kind == Question::VERTEX_SEQUENCE) ? done.expectedOrder.size() : 1);
    }

    stage = stage + 1;
    pickedPath.clear();

    if (stage > active->followUps.size()) {
        finish(true);
        return;
    }

    // A follow-up starts from a clean canvas. The marks left by the stage before it answer
    // a different question and would read as part of this one.
    marks.reset(active->graph);
    marks.edgeLabelMode = CanvasOverlay::LABEL_WEIGHT;

    // A follow-up that recorded its own run plays that run; the rest keep the level's.
    const Question& next = active->followUps.at(stage - 1);
    playback.attach(next.hasTrace ? &next.trace : &active->referenceTrace);

    message.kind = PanelFeedback::NEUTRAL;
    message.text = active->followUps.at(stage - 1).prompt;
}

void MissionSession::answerChoice(int index) {
    if (active == 0 || finished) { return; }
    const Question* question = activeQuestion();
    if (question == 0 || question->kind != Question::CHOICE) {
        message.kind = PanelFeedback::NEUTRAL;
        message.text = "There is nothing to pick here. " + activePrompt();
        return;
    }
    if (index < 0 || index >= question->choices.size()) { return; }

    if (index == question->answer) {
        registerCorrect(question->explain);
        advanceStage();
        return;
    }

    // Wrong answers name the rule, never the right choice - the same promise the click
    // interactions make.
    tally.registerMistake(question->rule);
    message.kind = PanelFeedback::BAD;
    message.text = question->choices.at(index) + " is not it. " + question->rule;
    if (tally.budgetExhausted()) { finish(false); }
}

void MissionSession::clickVertexInFollowUp(const Question& question, int vertex) {
    const Graph& graph = active->graph;
    if (question.kind != Question::VERTEX_SEQUENCE) {
        message.kind = PanelFeedback::NEUTRAL;
        message.text = "This one is answered with the number keys. " + question.prompt;
        return;
    }

    int position = pickedPath.size();
    if (position >= question.expectedOrder.size()) { return; }

    if (vertex != question.expectedOrder.at(position)) {
        tally.registerMistake(question.rule);
        message.kind = PanelFeedback::BAD;
        message.text = graph.labelOf(vertex) + " is not the one. " + question.rule;
        if (tally.budgetExhausted()) { finish(false); }
        return;
    }

    pickedPath.push(vertex);
    marks.vertexMark[vertex] = 0;
    marks.vertexOrder[vertex] = position;
    registerCorrect(graph.labelOf(vertex) + " is step " + TextUtil::fromInt(position + 1) + ".");

    if (pickedPath.size() == question.expectedOrder.size()) { advanceStage(); }
}

void MissionSession::clickVertex(int vertex) {
    if (active == 0 || finished) { return; }
    const Question* question = activeQuestion();
    if (question != 0) { clickVertexInFollowUp(*question, vertex); return; }

    Level& level = *active;
    const Graph& graph = level.graph;

    if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
        int position = pickedVertices.size();
        if (position >= level.expectedVertexOrder.size()) { return; }
        int expected = level.expectedVertexOrder.at(position);

        if (vertex != expected) {
            registerWrong(graph.labelOf(vertex) + " is not the one.");
            return;
        }

        pickedVertices.push(vertex);
        marks.vertexMark[vertex] = 0;
        marks.vertexOrder[vertex] = position;

        // Section 2.2: on a route mission, crossing a street costs heat equal to its travel
        // cost, and the budget is ceil(1.5 x the best route cost) + 2.
        //
        // Only streets on the escape route itself are charged. Charging every tree edge the
        // search settles would measure a whole single-source run against a budget sized for
        // one route - two different quantities, which is the comparison Section 2.3 warns
        // against, and it made this mission unwinnable: a flawless run cost 24 against a
        // capacity of 20. The route is the thing the thief drives, so the route is what
        // raises the heat.
        if (level.routeLevel) {
            int arrivedBy = level.reference.parentEdge.at(vertex);
            if (arrivedBy >= 0 && level.reference.selectedEdges.contains(arrivedBy)) {
                tally.addTravelHeat(graph.edge(arrivedBy).weight);
            }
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
        registerCorrect(detail);

        if (pickedVertices.size() == level.expectedVertexOrder.size()) { advanceStage(); }
        return;
    }

    if (level.interaction == InteractionKind::VERTEX_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        // Clicking again takes it back. Assembling a set should be editable, because an
        // honest change of mind is not the same as a wrong answer; only submitting counts.
        if (pickedVertices.indexOf(vertex) >= 0) {
            IntArray kept;
            for (int i = 0; i < pickedVertices.size(); i = i + 1) {
                if (pickedVertices.at(i) != vertex) { kept.push(pickedVertices.at(i)); }
            }
            pickedVertices = kept;
            marks.vertexMark[vertex] = -1;
        } else {
            pickedVertices.push(vertex);
            marks.vertexMark[vertex] = 0;
        }
        message.kind = PanelFeedback::NEUTRAL;
        message.text = std::string("Selected ") + TextUtil::fromInt(progress())
                     + ". Press ENTER when the selection is complete.";
        return;
    }

    if (level.interaction == InteractionKind::TWO_COLOUR) {
        int mark = marks.vertexMark.at(vertex);
        marks.vertexMark[vertex] = (mark == 1) ? 2 : 1;
        message.kind = PanelFeedback::NEUTRAL;
        message.text = graph.labelOf(vertex) + " moved to crew "
                     + (marks.vertexMark.at(vertex) == 1 ? "A" : "B")
                     + ". Press ENTER when every street joins opposite crews.";
    }
}

void MissionSession::clickEdge(int edge) {
    if (active == 0 || finished) { return; }
    if (activeQuestion() != 0) {
        message.kind = PanelFeedback::NEUTRAL;
        message.text = activePrompt();
        return;
    }
    Level& level = *active;
    const Graph& graph = level.graph;
    const Edge& street = graph.edge(edge);
    std::string name = graph.labelOf(street.from) + "-" + graph.labelOf(street.to);

    if (level.interaction == InteractionKind::EDGE_SEQUENCE) {
        int position = pickedEdges.size();
        if (position >= level.expectedEdgeOrder.size()) { return; }
        int expected = level.expectedEdgeOrder.at(position);

        if (edge != expected) {
            // The two ways of being wrong here are genuinely different, and the difference
            // is the whole algorithm, so the feedback distinguishes them.
            std::string why;
            if (level.expectedEdgeOrder.contains(edge)) {
                why = name + " does belong to the tree, but not yet - cost order decides "
                      "when.";
            } else {
                why = name + " is never taken: by the time it is reached, both of its ends "
                      "are already joined, so it would close a cycle.";
            }
            registerWrong(why);
            return;
        }

        pickedEdges.push(edge);
        marks.edgeMark[edge] = 0;
        marks.edgeOrder[edge] = position;

        long long runningTotal = 0;
        for (int i = 0; i < pickedEdges.size(); i = i + 1) {
            runningTotal = runningTotal + graph.edge(pickedEdges.at(i)).weight;
        }
        registerCorrect(name + " at cost " + TextUtil::fromInt(street.weight)
                        + " joins two parts that were separate; tree cost so far "
                        + TextUtil::fromInt(runningTotal) + ".");

        if (pickedEdges.size() == level.expectedEdgeOrder.size()) { advanceStage(); }
        return;
    }

    if (level.interaction == InteractionKind::EDGE_SET
        || level.interaction == InteractionKind::CRITICAL_SET) {
        if (pickedEdges.indexOf(edge) >= 0) {
            IntArray kept;
            for (int i = 0; i < pickedEdges.size(); i = i + 1) {
                if (pickedEdges.at(i) != edge) { kept.push(pickedEdges.at(i)); }
            }
            pickedEdges = kept;
            marks.edgeMark[edge] = -1;
        } else {
            pickedEdges.push(edge);
            marks.edgeMark[edge] = 0;
        }
        message.kind = PanelFeedback::NEUTRAL;
        message.text = std::string("Selected ") + TextUtil::fromInt(progress())
                     + ". Press ENTER when the selection is complete.";
    }
}

// Both directions matter: a selection missing something is as wrong as one with an extra,
// and the player is told which it was.
bool MissionSession::sameSet(const IntArray& picked, const IntArray& expected, int& missing,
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

void MissionSession::submit() {
    if (active == 0 || finished) { return; }
    Level& level = *active;
    const Graph& graph = level.graph;

    if (level.interaction == InteractionKind::VERTEX_SEQUENCE
        || level.interaction == InteractionKind::EDGE_SEQUENCE) {
        message.kind = PanelFeedback::NEUTRAL;
        message.text = "This mission is answered by clicking in order; there is nothing to "
                       "submit. " + ruleReminder();
        return;
    }

    if (level.interaction == InteractionKind::TWO_COLOUR) {
        int unassigned = 0;
        for (int v = 0; v < graph.vertexCount(); v = v + 1) {
            if (marks.vertexMark.at(v) <= 0) { unassigned = unassigned + 1; }
        }
        if (unassigned > 0) {
            // Not a mistake: an incomplete answer is not a wrong one.
            message.kind = PanelFeedback::BAD;
            message.text = TextUtil::fromInt(unassigned)
                         + " district(s) are still on no crew. Click each one to place it.";
            return;
        }

        int clash = -1;
        for (int e = 0; e < graph.edgeCount() && clash < 0; e = e + 1) {
            const Edge& street = graph.edge(e);
            if (marks.vertexMark.at(street.from) == marks.vertexMark.at(street.to)) {
                clash = e;
            }
        }
        if (clash >= 0) {
            const Edge& street = graph.edge(clash);
            registerWrong(graph.labelOf(street.from) + " and " + graph.labelOf(street.to)
                          + " are joined by a street but are on the same crew. Two districts "
                            "one street apart must be split.");
            return;
        }
        advanceStage();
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
        advanceStage();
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
    registerWrong(why + "Adjust the selection and submit again.");
}

std::string MissionSession::referenceAnswerText() const {
    if (active == 0) { return std::string(""); }
    const Level& level = *active;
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
