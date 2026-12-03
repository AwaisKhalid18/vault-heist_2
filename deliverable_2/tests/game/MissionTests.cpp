#include <iostream>
#include "TestRunner.h"
#include "game/MissionSession.h"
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
    // Plays a mission exactly right, from the reference answer the engine produced.
    static void playPerfectly(MissionSession& session) {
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
static void checkCampaignProgression(TestRunner& runner) {
    LevelManager campaign;

    runner.beginCase("The campaign opens with Act 1 and nothing else",
                     "a fresh campaign, no missions cleared");
    runner.expectTrue("1.1 is open", campaign.isUnlocked(0));
    runner.expectTrue("1.2 is open", campaign.isUnlocked(1));
    runner.expectFalse("2.1 is locked", campaign.isUnlocked(2));
    runner.expectText("stars collected", "0", TextUtil::fromInt(campaign.totalStars()));
    runner.expectText("missions cleared", "0", TextUtil::fromInt(campaign.clearedCount()));

    runner.beginCase("Clearing every mission in turn opens the whole campaign",
                     "each mission played perfectly, in order");
    bool everyOneOpenedInTurn = true;
    for (int i = 0; i < campaign.levelCount(); i = i + 1) {
        if (!campaign.isUnlocked(i)) { everyOneOpenedInTurn = false; break; }
        MissionSession session;
        session.begin(&campaign.level(i));
        MissionDriver::playPerfectly(session);
        campaign.recordStars(i, session.stars());
    }
    runner.expectTrue("every mission was open by the time it was reached",
                      everyOneOpenedInTurn);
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
    checkCampaignProgression(runner);

    runner.finish();
    return runner.exitCode();
}
