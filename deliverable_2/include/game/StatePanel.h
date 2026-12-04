#ifndef VH_GAME_STATEPANEL_H
#define VH_GAME_STATEPANEL_H

#include <string>
#include "Renderer.h"
#include "LevelManager.h"
#include "ScoreManager.h"
#include "CanvasOverlay.h"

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

class StatePanel {
public:
    StatePanel();

    void draw(sf::RenderTarget& window, Renderer& renderer, const Level& level,
              const AlgoStep* step, int stepIndex, int stepCount,
              const ScoreManager& score, const PanelFeedback& feedback,
              int playerProgress, int playerTarget, bool autoPlaying,
              int representationMode, const Question* question);

private:
    float drawSectionTitle(sf::RenderTarget& window, Renderer& renderer,
                           const std::string& title, float y);
    float drawAuxTable(sf::RenderTarget& window, Renderer& renderer, const Level& level,
                       const AlgoStep& step, float y);
    float drawFrontier(sf::RenderTarget& window, Renderer& renderer, const Level& level,
                       const AlgoStep& step, float y);
    float drawHeat(sf::RenderTarget& window, Renderer& renderer, const ScoreManager& score,
                   float y);
    // The follow-up on screen, with a number beside each choice. Section 6.3's rule
    // still holds here: the numbers are what identifies a choice, not a colour.
    float drawQuestion(sf::RenderTarget& window, Renderer& renderer,
                       const Question& question, float y);
};

} // namespace vh

#endif
