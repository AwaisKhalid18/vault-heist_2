#ifndef VH_GAME_MISSIONSESSION_H
#define VH_GAME_MISSIONSESSION_H

#include <string>
#include "LevelManager.h"
#include "ScoreManager.h"
#include "AnimationController.h"
#include "CanvasOverlay.h"

// One attempt at one mission: the rules, and nothing else.
//
// This class holds every rule the game enforces — what a click means, when a click is a
// mistake, what the player is told, when the mission ends and how many stars it is worth —
// and it does so without a single SFML reference. Game owns a session, feeds it clicks and
// draws what it reports; it decides nothing itself.
//
// That split exists so the rules can be played without a window. tests/game/MissionTests
// drives sessions through all ten missions: a perfect run, a run with one mistake, a run
// that exhausts the budget, and the wrong answers each mission can be given. A rule that
// only ran inside an event loop could not be checked that way, and "we think it works"
// is not the same as a test.
//
// The session never computes an answer. It compares clicks against the reference the engine
// produced when the campaign was built.

namespace vh {

class MissionSession {
public:
    MissionSession();

    // The level must outlive the session; LevelManager owns them for the whole run.
    void begin(Level* level);
    void restart();

    // --- player actions ---------------------------------------------------------------
    void clickVertex(int vertex);
    void clickEdge(int edge);
    void submit();

    // --- what happened ----------------------------------------------------------------
    bool hasLevel() const { return active != 0; }
    bool isFinished() const { return finished; }
    bool isSolved() const { return solved; }
    int stars() const { return earnedStars; }
    int progress() const;
    int targetCount() const { return active == 0 ? 0 : active->targetCount(); }

    const Level& level() const { return *active; }
    const ScoreManager& score() const { return tally; }
    const PanelFeedback& feedback() const { return message; }
    const CanvasOverlay& overlay() const { return marks; }
    CanvasOverlay& editableOverlay() { return marks; }
    AnimationController& animation() { return playback; }
    const AnimationController& animation() const { return playback; }

    // The state the canvas should draw: the algorithm's current one, or an untouched city
    // before the algorithm has been started.
    const AlgoStep& displayedStep() const;
    const AlgoStep* currentStep() const { return playback.current(); }

    // Names the rule the player is applying. Never names the answer.
    std::string ruleReminder() const;
    std::string referenceAnswerText() const;

private:
    void registerCorrect(const std::string& detail);
    void registerWrong(const std::string& why);
    void finish(bool wasSolved);

    static bool sameSet(const IntArray& picked, const IntArray& expected, int& missing,
                        int& extra);

    Level* active;
    ScoreManager tally;
    AnimationController playback;
    CanvasOverlay marks;
    PanelFeedback message;
    AlgoStep blank;          // the canvas before the algorithm is started

    IntArray pickedVertices; // in click order
    IntArray pickedEdges;

    bool finished;
    bool solved;
    int earnedStars;
};

} // namespace vh

#endif
