#ifndef VH_GAME_GAME_H
#define VH_GAME_GAME_H

#include <string>
#include <SFML/Graphics.hpp>
#include "LevelManager.h"
#include "ScoreManager.h"
#include "Renderer.h"
#include "StatePanel.h"
#include "AnimationController.h"

// The level controller and the four screens Section 6.1 requires: main menu, campaign map,
// level screen and result view.
//
// This class owns the loop and the player's input. It asks the engine for an answer once,
// when a level is built, and from then on it only compares clicks against that answer and
// plays back the trace. It never implements an algorithm itself — if it needs to know
// something about the graph, it asks Graph or reads the AlgoResult.

namespace vh {

class ScreenId {
public:
    static constexpr int MENU   = 0;
    static constexpr int MAP    = 1;
    static constexpr int LEVEL  = 2;
    static constexpr int RESULT = 3;
    static constexpr int HELP   = 4;
};

class Game {
public:
    Game();
    int run();

private:
    void handleEvent(const sf::Event& event);
    void handleKey(sf::Keyboard::Key key);
    void handleClick(sf::Vector2f point);
    void handleHover(sf::Vector2f point);

    void drawMenu();
    void drawMap();
    void drawLevel();
    void drawResult();
    void drawHelp();

    void enterLevel(int index);
    void restartLevel();
    void finishLevel(bool solved);

    void onVertexClicked(int vertex);
    void onEdgeClicked(int edge);
    void submitAnswer();

    // Shared by the two sequence modes: did this click come next, and what should the
    // player be told either way?
    void acceptSequenceStep(bool correct, const std::string& goodText,
                            const std::string& badText);

    std::string ruleReminder() const;
    std::string referenceAnswerText() const;
    int playerProgress() const;

    const Level& activeLevel() const { return campaign.level(currentLevel); }
    Level& activeLevel() { return campaign.level(currentLevel); }

    sf::RenderWindow window;
    Renderer renderer;
    StatePanel panel;
    LevelManager campaign;
    ScoreManager score;
    AnimationController animation;
    CanvasOverlay overlay;
    PanelFeedback feedback;

    AlgoStep blankStep;          // what the canvas shows before the algorithm is started

    int screen;
    int currentLevel;
    int menuIndex;
    int mapIndex;
    int representationMode;      // Mission 1.1: 0 list, 1 matrix, 2 edge list

    IntArray pickedVertices;     // in click order
    IntArray pickedEdges;

    bool lastSolved;
    int lastStars;
    bool running;
};

} // namespace vh

#endif
