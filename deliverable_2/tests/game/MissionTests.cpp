#include <iostream>
#include "TestRunner.h"
#include "game/MissionSession.h"
#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"

// Plays every mission, without opening a window.
//
// MissionSession holds every rule the game enforces and has no SFML reference, so the whole
// campaign can be played here: a perfect run, a run with one mistake, a run that burns the
// budget away, and the particular wrong answers each mission can be given. Section 6 lists
// what the interface must do; this is where the claim that it does so is checked rather
// than asserted.
//
// What is NOT covered here, and is checked by the screenshot pass instead: that the drawing
// puts those states on the screen legibly.

namespace vh {

class MissionDriver {
public:
    // Answers whatever follow-up is on screen, right, until none is left.
    static void answerFollowUps(MissionSession& session) {
        int guard = 0;
        while (!session.isFinished() && session.activeQuestion() != 0 && guard < 100) {
            const Question* q = session.activeQuestion();
            if (q->kind == Question::CHOICE) {
                session.answerChoice(q->answer);
            } else {
                for (int i = 0; i < q->expectedOrder.size(); i = i + 1) {
                    session.clickVertex(q->expectedOrder.at(i));
                }
            }
            guard = guard + 1;
        }
    }

    // Plays a mission exactly right, from the reference answer the engine produced.
    static void playPerfectly(MissionSession& session) {
        playMainStage(session);
        answerFollowUps(session);
    }

    // The level's own click interaction, stage 0, on its own.
    static void playMainStage(MissionSession& session) {
        const Level& level = session.level();

        if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
            for (int i = 0; i < level.expectedVertexOrder.size(); i = i + 1) {
                session.clickVertex(level.expectedVertexOrder.at(i));
            }
            return;
        }
        if (level.interaction == InteractionKind::EDGE_SEQUENCE) {
            for (int i = 0; i < level.expectedEdgeOrder.size(); i = i + 1) {
                session.clickEdge(level.expectedEdgeOrder.at(i));
            }
            return;
        }
        if (level.interaction == InteractionKind::TWO_COLOUR) {
            // One click puts a district on crew A, a second moves it to crew B.
            for (int v = 0; v < level.graph.vertexCount(); v = v + 1) {
                session.clickVertex(v);
                if (level.expectedColour.at(v) == 1) { session.clickVertex(v); }
            }
            session.submit();
            return;
        }
        for (int i = 0; i < level.expectedVertexSet.size(); i = i + 1) {
            session.clickVertex(level.expectedVertexSet.at(i));
        }
        for (int i = 0; i < level.expectedEdgeSet.size(); i = i + 1) {
            session.clickEdge(level.expectedEdgeSet.at(i));
        }
        session.submit();
    }

    // Finds a click this mission would count as wrong at this moment.
    static int firstWrongVertex(const MissionSession& session) {
        const Level& level = session.level();
        for (int v = 0; v < level.graph.vertexCount(); v = v + 1) {
            if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
                if (v != level.expectedVertexOrder.at(0)) { return v; }
            } else if (!level.expectedVertexSet.contains(v)) {
                return v;
            }
        }
        return -1;
    }

    static int firstWrongEdge(const MissionSession& session) {
        const Level& level = session.level();
        for (int e = 0; e < level.graph.edgeCount(); e = e + 1) {
            if (level.interaction == InteractionKind::EDGE_SEQUENCE) {
                if (e != level.expectedEdgeOrder.at(0)) { return e; }
            } else if (!level.expectedEdgeSet.contains(e)) {
                return e;
            }
        }
        return -1;
    }

    // Makes exactly one mistake, in whatever way this mission allows.
    static void makeOneMistake(MissionSession& session) {
        const Level& level = session.level();

        if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
            session.clickVertex(firstWrongVertex(session));
            return;
        }
        if (level.interaction == InteractionKind::EDGE_SEQUENCE) {
            session.clickEdge(firstWrongEdge(session));
            return;
        }
        if (level.interaction == InteractionKind::TWO_COLOUR) {
            // Everyone on one crew: every street then joins two of the same crew.
            for (int v = 0; v < level.graph.vertexCount(); v = v + 1) {
                session.clickVertex(v);
            }
            session.submit();
            // Put them back to unassigned-equivalent by flipping to the right crews later.
            return;
        }
        // A set mission: submit a wrong set once.
        int wrong = firstWrongVertex(session);
        if (wrong >= 0 && (level.interaction == InteractionKind::VERTEX_SET
                           || level.interaction == InteractionKind::CRITICAL_SET)) {
            session.clickVertex(wrong);
        } else {
            int wrongEdge = firstWrongEdge(session);
            if (wrongEdge >= 0) { session.clickEdge(wrongEdge); }
        }
        session.submit();
        // Undo the wrong pick so the mission can then be finished correctly.
        if (wrong >= 0 && (level.interaction == InteractionKind::VERTEX_SET
                           || level.interaction == InteractionKind::CRITICAL_SET)) {
            session.clickVertex(wrong);
        } else {
            int wrongEdge = firstWrongEdge(session);
            if (wrongEdge >= 0) { session.clickEdge(wrongEdge); }
        }
    }

    // Keeps making mistakes until the mission ends.
    static void burnTheBudget(MissionSession& session) {
        for (int guard = 0; guard < 200 && !session.isFinished(); guard = guard + 1) {
            const Level& level = session.level();
            if (level.interaction == InteractionKind::EDGE_SEQUENCE
                || level.interaction == InteractionKind::EDGE_SET) {
                session.clickEdge(firstWrongEdge(session));
                if (level.interaction == InteractionKind::EDGE_SET) { session.submit(); }
            } else if (level.interaction == InteractionKind::TWO_COLOUR) {
                for (int v = 0; v < level.graph.vertexCount(); v = v + 1) {
                    if (session.overlay().vertexMark.at(v) != 1) { session.clickVertex(v); }
                }
                session.submit();
            } else if (level.interaction == InteractionKind::VERTEX_SEQUENCE) {
                session.clickVertex(firstWrongVertex(session));
            } else {
                int wrong = firstWrongVertex(session);
                if (wrong >= 0) { session.clickVertex(wrong); }
                session.submit();
                if (wrong >= 0) { session.clickVertex(wrong); }
            }
        }
    }
};

} // namespace vh

using namespace vh;

// Every mission has the text and the data Section 6.1 and Section 3 require of it.
static void checkMissionContent(TestRunner& runner, LevelManager& campaign) {
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        Level& level = campaign.level(i);
        runner.beginCase(std::string("Mission ") + level.code + " " + level.name
                         + " carries the content the specification asks for",
                         std::string("V=") + TextUtil::fromInt(level.graph.vertexCount())
                         + " E=" + TextUtil::fromInt(level.graph.edgeCount()));

        runner.expectTrue("has a mission briefing", level.briefing.size() > 40);
        runner.expectTrue("has a stated concept", level.concepts.size() > 3);
        runner.expectTrue("has a prompt telling the player what to do",
                          level.question.size() > 20);
        runner.expectTrue("has the short explanation the result view shows",
                          level.method.size() > 60);
        runner.expectTrue("belongs to a named act", level.actName.size() > 5);
        runner.expectTrue("has a heat or mistake budget of at least one",
                          level.heatCapacity >= 1);
        runner.expectTrue("has something for the player to answer", level.targetCount() > 0);

        // Section 6.3: fixed coordinates, inside the canvas, no layout pass needed.
        bool coordinatesInsideCanvas = true;
        for (int v = 0; v < level.graph.vertexCount(); v = v + 1) {
            const Vertex& vertex = level.graph.vertex(v);
            // Theme::canvasWidth() is 820; it is not referenced here because Theme.h
            // includes SFML and this program is built without it.
            if (vertex.x < 40.0f || vertex.x > 780.0f) {
                coordinatesInsideCanvas = false;
            }
            if (vertex.y < 110.0f || vertex.y > 720.0f) { coordinatesInsideCanvas = false; }
        }
        runner.expectTrue("every district sits at a fixed point inside the canvas",
                          coordinatesInsideCanvas);

        if (level.algorithm != AlgorithmKind::NONE) {
            runner.expectTrue("the engine produced displayable states for it",
                              level.referenceTrace.size() > 0);
            runner.expectTrue("the engine produced a reference answer",
                              level.reference.success);
            runner.absorb(Validator::checkTrace(level.graph, level.referenceTrace));
        } else {
            runner.note("Mission 1.1 compares representations and runs no algorithm");
        }
    }
}

// Section 2.2: the heat formula belongs to route missions with non-negative costs, and must
// not be applied anywhere else.
static void checkHeatRules(TestRunner& runner, LevelManager& campaign) {
    runner.beginCase("Heat budgets follow Section 2.2, mission by mission",
                     "all ten missions");

    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        Level& level = campaign.level(i);
        if (level.routeLevel) {
            long long reference = level.reference.value;
            int expected = (int)((3 * reference + 1) / 2) + 2;   // ceil(1.5 x cost) + 2
            runner.expectText(level.code + " uses ceil(1.5 x " + TextUtil::fromInt(reference)
                              + ") + 2", TextUtil::fromInt(expected),
                              TextUtil::fromInt(level.heatCapacity));
            runner.expectFalse(level.code + " has a negative travel cost",
                               level.graph.hasNegativeWeight());
        } else {
            runner.expectText(level.code + " uses a mistake budget instead of the formula",
                              TextUtil::fromInt(level.mistakeBudget * level.mistakePenalty),
                              TextUtil::fromInt(level.heatCapacity));
        }
    }

    runner.note("2.2 Toll Trap carries negative tolls and is deliberately NOT a route "
                "mission, so its heat comes from a non-negative mistake penalty while its "
                "edge weights stay untouched - which is what Section 2.2 demands");

    // The weights really are untouched: the engine still sees them as negative.
    Level& tollTrap = campaign.level(3);
    runner.expectTrue("2.2's negative weights are still negative after the level is built",
                      tollTrap.graph.hasNegativeWeight());
    runner.expectTrue("2.2 still detects its negative cycle",
                      tollTrap.reference.hasNegativeCycle);
}

static void playEveryMission(TestRunner& runner, LevelManager& campaign) {
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        Level& level = campaign.level(i);

        // --- a perfect run ------------------------------------------------------------
        MissionSession session;
        session.begin(&level);
        MissionDriver::playPerfectly(session);

        runner.beginCase(std::string("Mission ") + level.code + " " + level.name
                         + " - played perfectly",
                         std::string("the reference answer, clicked back in: ")
                         + TextUtil::fromInt(level.targetCount()) + " action(s)");
        runner.expectTrue("the mission ends", session.isFinished());
        runner.expectTrue("it is solved", session.isSolved());
        runner.expectText("stars", "3", TextUtil::fromInt(session.stars()));
        runner.expectText("mistakes", "0", TextUtil::fromInt(session.score().mistakes()));
        runner.expectTrue("the budget was never exhausted",
                          !session.score().budgetExhausted());
        runner.expectTrue("the result view has a reference answer to show",
                          session.referenceAnswerText().size() > 10);
        if (level.routeLevel) {
            runner.note(std::string("heat from travel cost: ")
                        + TextUtil::fromInt(session.score().heat()) + " of "
                        + TextUtil::fromInt(session.score().capacity()));
        }

        // --- one mistake, then correct -------------------------------------------------
        MissionSession slipped;
        slipped.begin(&level);
        MissionDriver::makeOneMistake(slipped);
        MissionDriver::playPerfectly(slipped);

        runner.beginCase(std::string("Mission ") + level.code
                         + " - one mistake, then played correctly",
                         "Section 2.3: at most one mistake is worth two stars");
        runner.expectTrue("the mission still ends solved",
                          slipped.isFinished() && slipped.isSolved());
        runner.expectText("stars", "2", TextUtil::fromInt(slipped.stars()));
        runner.expectText("mistakes counted", "1",
                          TextUtil::fromInt(slipped.score().mistakes()));

        // --- the budget runs out --------------------------------------------------------
        MissionSession failed;
        failed.begin(&level);
        MissionDriver::burnTheBudget(failed);

        runner.beginCase(std::string("Mission ") + level.code + " - the budget runs out",
                         "Section 2.3: budget exhausted is zero stars, with a restart offered");
        runner.expectTrue("the mission ends", failed.isFinished());
        runner.expectFalse("it is solved", failed.isSolved());
        runner.expectText("stars", "0", TextUtil::fromInt(failed.stars()));
        runner.expectTrue("the heat meter is full", failed.score().budgetExhausted());

        // Section 6.2: Restart restores the initial level state.
        failed.restart();
        runner.expectText("after Restart, heat", "0",
                          TextUtil::fromInt(failed.score().heat()));
        runner.expectText("after Restart, mistakes", "0",
                          TextUtil::fromInt(failed.score().mistakes()));
        runner.expectText("after Restart, progress", "0",
                          TextUtil::fromInt(failed.progress()));
        runner.expectFalse("after Restart, the mission is finished again",
                           failed.isFinished());

        // And a restarted mission can still be won.
        MissionDriver::playPerfectly(failed);
        runner.expectTrue("a restarted mission can be solved", failed.isSolved());
    }
}

// Section 6.2's Run / Step / Restart, on every mission that has an algorithm.
static void checkPlaybackControls(TestRunner& runner, LevelManager& campaign) {
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        Level& level = campaign.level(i);
        if (level.algorithm == AlgorithmKind::NONE) { continue; }

        MissionSession session;
        session.begin(&level);
        AnimationController& playback = session.animation();

        runner.beginCase(std::string("Mission ") + level.code
                         + " - Step, Run and Restart walk the algorithm's states",
                         TextUtil::fromInt(level.referenceTrace.size()) + " recorded states");

        runner.expectFalse("before Step, the algorithm has not started", playback.hasStarted());
        runner.expectTrue("the canvas is still drawable before it starts",
                          session.displayedStep().vertexState.size()
                              == level.graph.vertexCount());

        playback.step();
        runner.expectText("one Step moves to the first state", "0",
                          TextUtil::fromInt(playback.index()));
        runner.expectTrue("the first state carries a message for the panel",
                          session.currentStep() != 0
                          && session.currentStep()->message.size() > 0);

        // Run, simulated as the update loop would drive it.
        playback.toggleRun();
        runner.expectTrue("Run starts playing", playback.isPlaying());
        for (int tick = 0; tick < level.referenceTrace.size() + 5; tick = tick + 1) {
            playback.update(playback.currentInterval() + 0.001f);
        }
        runner.expectTrue("Run reaches the last state", playback.atEnd());
        runner.expectFalse("Run stops once it is finished", playback.isPlaying());
        runner.expectText("the last state is the final one", 
                          TextUtil::fromInt(level.referenceTrace.size() - 1),
                          TextUtil::fromInt(playback.index()));

        playback.back();
        runner.expectText("LEFT walks back one state",
                          TextUtil::fromInt(level.referenceTrace.size() - 2),
                          TextUtil::fromInt(playback.index()));

        playback.restart();
        runner.expectFalse("Restart returns to before the first state",
                           playback.hasStarted());
    }
}

// The behaviours that are easy to get subtly wrong, checked one at a time.
static void checkInteractionRules(TestRunner& runner, LevelManager& campaign) {
    // Set answers are editable, and editing is not a mistake.
    {
        Level& weakPoint = campaign.level(8);          // 5.1, a critical set
        MissionSession session;
        session.begin(&weakPoint);

        runner.beginCase("Building a set answer is editable and costs nothing",
                         "5.1 Find the Weak Point");
        int wrong = MissionDriver::firstWrongVertex(session);
        session.clickVertex(wrong);
        runner.expectText("after picking one district, progress", "1",
                          TextUtil::fromInt(session.progress()));
        session.clickVertex(wrong);
        runner.expectText("clicking it again takes it back, progress", "0",
                          TextUtil::fromInt(session.progress()));
        runner.expectText("changing your mind is not a mistake", "0",
                          TextUtil::fromInt(session.score().mistakes()));
        runner.note("only submitting a wrong set counts against the player");
    }

    // A set is wrong in both directions, and the player is told which.
    {
        Level& weakPoint = campaign.level(8);
        MissionSession tooFew;
        tooFew.begin(&weakPoint);
        tooFew.clickVertex(weakPoint.expectedVertexSet.at(0));   // one of two districts
        tooFew.clickEdge(weakPoint.expectedEdgeSet.at(0));       // one of two streets
        tooFew.submit();

        runner.beginCase("An incomplete set is rejected, and says what is missing",
                         "5.1, submitted with one of two districts and one of two streets");
        runner.expectFalse("the mission was solved", tooFew.isSolved());
        runner.expectText("it counted as one mistake", "1",
                          TextUtil::fromInt(tooFew.score().mistakes()));
        runner.expectTrue("the feedback names what is missing",
                          tooFew.feedback().text.find("missing") != std::string::npos);
        runner.note(tooFew.feedback().text);

        MissionSession tooMany;
        tooMany.begin(&weakPoint);
        for (int i = 0; i < weakPoint.expectedVertexSet.size(); i = i + 1) {
            tooMany.clickVertex(weakPoint.expectedVertexSet.at(i));
        }
        for (int i = 0; i < weakPoint.expectedEdgeSet.size(); i = i + 1) {
            tooMany.clickEdge(weakPoint.expectedEdgeSet.at(i));
        }
        tooMany.clickVertex(MissionDriver::firstWrongVertex(tooMany));   // one too many
        tooMany.submit();

        runner.beginCase("An over-full set is rejected, and says so differently",
                         "5.1, submitted with one district too many");
        runner.expectFalse("the mission was solved", tooMany.isSolved());
        runner.expectTrue("the feedback names the surplus",
                          tooMany.feedback().text.find("should not be there")
                              != std::string::npos);
        runner.note(tooMany.feedback().text);
    }

    // Kruskal's two ways of being wrong are told apart.
    {
        Level& tunnel = campaign.level(4);             // 3.1 Build the Tunnel
        MissionSession early;
        early.begin(&tunnel);
        early.clickEdge(tunnel.expectedEdgeOrder.at(3));   // a tree street, but not yet

        runner.beginCase("Kruskal distinguishes 'not yet' from 'never'",
                         "3.1, clicking a street that is in the tree but due later");
        runner.expectTrue("the feedback says cost order decides when",
                          early.feedback().text.find("not yet") != std::string::npos);
        runner.note(early.feedback().text);

        MissionSession never;
        never.begin(&tunnel);
        int cycleClosing = -1;
        for (int e = 0; e < tunnel.graph.edgeCount() && cycleClosing < 0; e = e + 1) {
            if (!tunnel.expectedEdgeOrder.contains(e)) { cycleClosing = e; }
        }
        never.clickEdge(cycleClosing);
        runner.beginCase("Kruskal explains a rejected street by cycles, not by cost",
                         "3.1, clicking a street the algorithm never takes");
        runner.expectTrue("the feedback says it would close a cycle",
                          never.feedback().text.find("close a cycle") != std::string::npos);
        runner.note(never.feedback().text);
    }

    // Feedback never gives the answer away.
    {
        Level& escape = campaign.level(2);             // 2.1 Fastest Escape
        MissionSession session;
        session.begin(&escape);
        int wrong = MissionDriver::firstWrongVertex(session);
        session.clickVertex(wrong);

        runner.beginCase("A wrong click names the rule, never the answer",
                         "2.1 Fastest Escape");
        std::string said = session.feedback().text;
        int correctAnswer = escape.expectedVertexOrder.at(0);
        bool leaked = said.find(escape.graph.labelOf(correctAnswer)) != std::string::npos;
        runner.expectFalse("the correct district's name appears in the feedback", leaked);
        runner.expectTrue("the rule is stated instead",
                          said.find("smallest tentative distance") != std::string::npos);
        runner.note(said);
    }

    // An unfinished two-colouring is incomplete, not wrong.
    {
        Level& crew = campaign.level(7);               // 4.2 Crew Assignment
        MissionSession session;
        session.begin(&crew);
        session.clickVertex(0);
        session.submit();

        runner.beginCase("An unfinished crew split is incomplete, not a mistake",
                         "4.2, submitted with only one district placed");
        runner.expectFalse("the mission was solved", session.isSolved());
        runner.expectText("mistakes", "0", TextUtil::fromInt(session.score().mistakes()));
        runner.expectTrue("the feedback says how many are unplaced",
                          session.feedback().text.find("still on no crew")
                              != std::string::npos);
        runner.note(session.feedback().text);
    }

    // Submitting on a click-in-order mission is not a mistake either.
    {
        Level& scout = campaign.level(1);              // 1.2 Scout the Districts
        MissionSession session;
        session.begin(&scout);
        session.submit();

        runner.beginCase("Submitting on a click-in-order mission costs nothing",
                         "1.2 Scout the Districts");
        runner.expectText("mistakes", "0", TextUtil::fromInt(session.score().mistakes()));
        runner.expectTrue("the player is told how this mission is answered",
                          session.feedback().text.find("clicking in order")
                              != std::string::npos);
    }

    // A finished mission ignores further clicks.
    {
        Level& scout = campaign.level(1);
        MissionSession session;
        session.begin(&scout);
        MissionDriver::playPerfectly(session);
        int starsAtEnd = session.stars();
        session.clickVertex(0);
        session.clickVertex(1);
        session.submit();

        runner.beginCase("A finished mission ignores further input",
                         "1.2, clicked again after it was solved");
        runner.expectText("stars are unchanged", TextUtil::fromInt(starsAtEnd),
                          TextUtil::fromInt(session.stars()));
        runner.expectText("no mistakes were added", "0",
                          TextUtil::fromInt(session.score().mistakes()));
    }
}

// Section 6.1: the campaign map shows completion, and progression opens as missions clear.
// Section 3 asks Mission 1.1 for degree, neighbour and representation questions, and
// Mission 1.2 for a traversal, the connected components and a cycle test. One click shape
// cannot carry that, so those missions carry follow-up questions. These checks exist
// because the gap they close was real: before them, dfs, connectedComponents and
// detectUndirectedCycle were implemented, tested, and never once called by the game.
static void checkFollowUpQuestions(TestRunner& runner, LevelManager& campaign) {
    // --- the engine entry points the game actually reaches ------------------------------
    {
        runner.beginCase("Act 1 reaches DFS, the component count and the cycle test",
                         "Mission 1.2 Scout the Districts");
        Level& scouting = campaign.level(1);

        runner.expectTrue("Mission 1.2 asks more than the BFS order",
                          scouting.followUps.size() >= 3);

        bool hasStackRun = false;
        bool hasComponentQuestion = false;
        bool hasCycleQuestion = false;
        for (int i = 0; i < scouting.followUps.size(); i = i + 1) {
            const Question& q = scouting.followUps.at(i);
            if (q.kind == Question::VERTEX_SEQUENCE && q.hasTrace) { hasStackRun = true; }
            if (q.prompt.find("groups of districts") != std::string::npos) {
                hasComponentQuestion = true;
            }
            if (q.prompt.find("round trip") != std::string::npos) { hasCycleQuestion = true; }
        }
        runner.expectTrue("a depth-first run is recorded, so the panel can show its stack",
                          hasStackRun);
        runner.expectTrue("the player is asked how many components there are",
                          hasComponentQuestion);
        runner.expectTrue("the player is asked whether a cycle exists", hasCycleQuestion);

        // The city is deliberately in two pieces, so the component question has a real
        // answer rather than the only answer a connected city could give.
        AlgoTrace scratch;
        AlgoResult comps = GraphAlgorithms::connectedComponents(scouting.graph, scratch);
        runner.expectText("the city really is in two pieces", "2",
                          TextUtil::fromInt(comps.componentCount));

        AlgoTrace scratch2;
        AlgoResult reach = GraphAlgorithms::bfs(scouting.graph, scouting.source, scratch2);
        runner.expectTrue("a sweep from the Vault cannot reach the whole city, which is the "
                          "point of counting components",
                          reach.order.size() < scouting.graph.vertexCount());

        // If the DFS follow-up simply replayed the BFS answer it would be decoration.
        AlgoTrace scratch3;
        AlgoResult depth = GraphAlgorithms::dfs(scouting.graph, scouting.source, scratch3);
        bool ordersDiffer = false;
        for (int i = 0; i < depth.order.size() && i < reach.order.size(); i = i + 1) {
            if (depth.order.at(i) != reach.order.at(i)) { ordersDiffer = true; }
        }
        runner.expectTrue("DFS genuinely visits in a different order from BFS", ordersDiffer);
    }

    // --- Mission 1.1 asks more than one kind of question ---------------------------------
    {
        runner.beginCase("Mission 1.1 asks a neighbour and a representation question",
                         "Mission 1.1 Map the City");
        Level& reading = campaign.level(0);
        runner.expectTrue("the degree question is not the only one",
                          reading.followUps.size() >= 2);

        bool matrixSizeCorrect = false;
        int v = reading.graph.vertexCount();
        for (int i = 0; i < reading.followUps.size(); i = i + 1) {
            const Question& q = reading.followUps.at(i);
            if (q.prompt.find("cells") == std::string::npos) { continue; }
            if (q.answer >= 0 && q.answer < q.choices.size()
                && q.choices.at(q.answer) == TextUtil::fromInt(v * v)) {
                matrixSizeCorrect = true;
            }
        }
        runner.expectTrue("the matrix question's answer really is V x V", matrixSizeCorrect);
    }

    // --- Mission 2.1 makes the player produce the route, not just the settle order --------
    {
        runner.beginCase("Mission 2.1 asks for the route itself",
                         "Mission 2.1 Fastest Escape");
        Level& escape = campaign.level(2);
        runner.expectTrue("a follow-up exists", escape.followUps.size() >= 1);

        bool routeOk = false;
        for (int i = 0; i < escape.followUps.size(); i = i + 1) {
            const Question& q = escape.followUps.at(i);
            if (q.kind != Question::VERTEX_SEQUENCE || q.expectedOrder.size() < 2) { continue; }
            // A route must start where the thief starts and end where they are going, and
            // every consecutive pair must be joined by a street that really exists.
            bool joined = true;
            for (int k = 0; k + 1 < q.expectedOrder.size(); k = k + 1) {
                bool found = false;
                const IntArray& leaving = escape.graph.outgoing(q.expectedOrder.at(k));
                for (int j = 0; j < leaving.size(); j = j + 1) {
                    if (escape.graph.other(leaving.at(j), q.expectedOrder.at(k))
                        == q.expectedOrder.at(k + 1)) { found = true; }
                }
                if (!found) { joined = false; }
            }
            if (joined && q.expectedOrder.at(0) == escape.source
                && q.expectedOrder.at(q.expectedOrder.size() - 1) == escape.target) {
                routeOk = true;
            }
        }
        runner.expectTrue("the route runs from the Vault to the Airfield along real streets",
                          routeOk);
    }

    // --- the rules a follow-up has to obey, the same ones a click obeys -------------------
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        Level& level = campaign.level(i);
        if (level.followUps.size() == 0) { continue; }

        runner.beginCase(std::string("Mission ") + level.code
                         + " follow-ups are answerable and never leak the answer",
                         TextUtil::fromInt(level.followUps.size())
                         + " follow-up question(s)");

        bool everyQuestionWellFormed = true;
        bool neverNamesAnswer = true;
        for (int q = 0; q < level.followUps.size(); q = q + 1) {
            const Question& question = level.followUps.at(q);
            if (question.prompt.size() < 20 || question.rule.size() < 20) {
                everyQuestionWellFormed = false;
            }
            if (question.kind == Question::CHOICE) {
                if (question.choices.size() < 2) { everyQuestionWellFormed = false; }
                if (question.answer < 0 || question.answer >= question.choices.size()) {
                    everyQuestionWellFormed = false;
                }
                // The rule reminder is shown when the answer is wrong. If it contained the
                // correct choice, being wrong once would hand the mission over.
                if (question.answer >= 0 && question.answer < question.choices.size()) {
                    const std::string& right = question.choices.at(question.answer);
                    if (right.size() > 1 && question.rule.find(right) != std::string::npos) {
                        neverNamesAnswer = false;
                    }
                }
            } else if (question.expectedOrder.size() < 2) {
                everyQuestionWellFormed = false;
            }
        }
        runner.expectTrue("every follow-up has a prompt, a rule and a usable answer",
                          everyQuestionWellFormed);
        runner.expectTrue("no rule reminder contains the correct choice", neverNamesAnswer);

        // A perfect run must clear every stage, not just the first.
        MissionSession session;
        session.begin(&level);
        MissionDriver::playMainStage(session);
        runner.expectFalse("answering the main interaction does not end the mission yet",
                           session.isFinished());
        runner.expectTrue("a follow-up is now on screen", session.activeQuestion() != 0);
        runner.expectTrue("the prompt changes to the follow-up's",
                          session.activePrompt() != level.question);

        MissionDriver::answerFollowUps(session);
        runner.expectTrue("answering every follow-up ends the mission", session.isFinished());
        runner.expectTrue("and it is solved", session.isSolved());
        runner.expectText("with three stars", "3", TextUtil::fromInt(session.stars()));

        // A wrong answer costs a mistake and leaves the question up.
        MissionSession slipped;
        slipped.begin(&level);
        MissionDriver::playMainStage(slipped);
        const Question* first = slipped.activeQuestion();
        if (first != 0 && first->kind == Question::CHOICE) {
            int wrong = (first->answer == 0) ? 1 : 0;
            int before = slipped.score().mistakes();
            slipped.answerChoice(wrong);
            runner.expectTrue("a wrong choice is counted as a mistake",
                              slipped.score().mistakes() == before + 1);
            runner.expectTrue("and the question is still the one to answer",
                              slipped.activeQuestion() == first);
            runner.expectTrue("and the feedback does not name the right choice",
                              slipped.feedback().text.find(
                                  first->choices.at(first->answer)) == std::string::npos);
        } else if (first != 0) {
            int wrong = -1;
            for (int v = 0; v < level.graph.vertexCount() && wrong < 0; v = v + 1) {
                if (v != first->expectedOrder.at(0)) { wrong = v; }
            }
            int before = slipped.score().mistakes();
            slipped.clickVertex(wrong);
            runner.expectTrue("a wrong click inside a follow-up is counted as a mistake",
                              slipped.score().mistakes() == before + 1);
        }
    }
}

static void checkCampaignProgression(TestRunner& runner) {
    LevelManager campaign;

    runner.beginCase("The campaign opens with every mission available",
                     "a fresh campaign, no missions cleared");
    // The gate was removed deliberately: the ten missions are ten separate pieces of
    // coursework, and reaching 5.2 should not require playing nine others first. This
    // case is what holds that decision in place, so a later change cannot quietly
    // reintroduce the lock without a test going red.
    bool allOpenFromTheStart = true;
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        if (!campaign.isUnlocked(i)) { allOpenFromTheStart = false; break; }
    }
    runner.expectTrue("1.1 is open", campaign.isUnlocked(0));
    runner.expectTrue("5.2, the last mission, is open too", campaign.isUnlocked(9));
    runner.expectTrue("every one of the ten is open", allOpenFromTheStart);

    // Opening the missions is not the same as awarding their stars, and this is the pair
    // of checks that says so.
    runner.expectText("stars collected", "0", TextUtil::fromInt(campaign.totalStars()));
    runner.expectText("missions cleared", "0", TextUtil::fromInt(campaign.clearedCount()));

    runner.beginCase("Playing every mission in turn collects all thirty stars",
                     "each mission played perfectly, in order");
    bool everyOneOpenedInTurn = true;
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        if (!campaign.isUnlocked(i)) { everyOneOpenedInTurn = false; break; }
        MissionSession session;
        session.begin(&campaign.level(i));
        MissionDriver::playPerfectly(session);
        campaign.recordStars(i, session.stars());
    }
    runner.expectTrue("every mission was open when it was reached", everyOneOpenedInTurn);
    runner.expectText("stars collected", "30", TextUtil::fromInt(campaign.totalStars()));
    runner.expectText("missions cleared", "10",
                      TextUtil::fromInt(campaign.clearedCount()));

    runner.beginCase("A better score replaces a worse one, and a worse one does not",
                     "recording 1 star then 3, then 1 again, on mission 1.1");
    LevelManager fresh;
    fresh.recordStars(0, 1);
    runner.expectText("after one star", "1", TextUtil::fromInt(fresh.starsFor(0)));
    fresh.recordStars(0, 3);
    runner.expectText("after beating it with three", "3",
                      TextUtil::fromInt(fresh.starsFor(0)));
    fresh.recordStars(0, 1);
    runner.expectText("a later worse run does not take it away", "3",
                      TextUtil::fromInt(fresh.starsFor(0)));
}

int main() {
    std::cout << "=========================================================\n";
    std::cout << "  VAULT HEIST - MISSION PLAYTHROUGH REPORT\n";
    std::cout << "  Every mission played through: perfectly, with one\n";
    std::cout << "  mistake, and until the budget ran out. No window is\n";
    std::cout << "  opened; MissionSession holds the rules and has no\n";
    std::cout << "  SFML reference at all.\n";
    std::cout << "=========================================================\n";

    LevelManager campaign;
    TestRunner runner;

    checkMissionContent(runner, campaign);
    checkHeatRules(runner, campaign);
    playEveryMission(runner, campaign);
    checkPlaybackControls(runner, campaign);
    checkInteractionRules(runner, campaign);
    checkFollowUpQuestions(runner, campaign);
    checkCampaignProgression(runner);

    runner.finish();
    return runner.exitCode();
}
