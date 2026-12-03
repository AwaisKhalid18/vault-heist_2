#ifndef VH_GAME_STATEPANEL_H
#define VH_GAME_STATEPANEL_H

#include <string>
#include "Renderer.h"
#include "LevelManager.h"
#include "ScoreManager.h"

// The right-hand column: mission text, the live algorithm state, the heat and mistake
// readout, and the controls.
//
// Section 6.1 says the interface must display the relevant algorithm state, not just the
// final answer, and Section 4.2 names what that means — the queue, the stack, the distance
// table, the selected edges, the flow values. The panel reads all of it from the current
// AlgoStep, which already carries the right table and the right label for it: the engine
// said what kind of table it was emitting, so the panel never has to guess from the
// algorithm's name.

namespace vh {

class PanelFeedback {
public:
    PanelFeedback() : kind(0), text("") {}

    static constexpr int NEUTRAL = 0;
    static constexpr int GOOD    = 1;
    static constexpr int BAD     = 2;

    int kind;
    std::string text;
};

class StatePanel {
public:
    StatePanel();

    void draw(sf::RenderWindow& window, Renderer& renderer, const Level& level,
              const AlgoStep* step, int stepIndex, int stepCount,
              const ScoreManager& score, const PanelFeedback& feedback,
              int playerProgress, int playerTarget, bool autoPlaying,
              int representationMode);

private:
    float drawSectionTitle(sf::RenderWindow& window, Renderer& renderer,
                           const std::string& title, float y);
    float drawAuxTable(sf::RenderWindow& window, Renderer& renderer, const Level& level,
                       const AlgoStep& step, float y);
    float drawFrontier(sf::RenderWindow& window, Renderer& renderer, const Level& level,
                       const AlgoStep& step, float y);
    float drawHeat(sf::RenderWindow& window, Renderer& renderer, const ScoreManager& score,
                   float y);
};

} // namespace vh

#endif
