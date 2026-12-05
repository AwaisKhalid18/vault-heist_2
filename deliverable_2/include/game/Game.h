#ifndef VH_GAME_GAME_H
#define VH_GAME_GAME_H

#include <string>
#include <SFML/Graphics.hpp>
#include "LevelManager.h"
#include "MissionSession.h"
#include "Renderer.h"
#include "StatePanel.h"
#include "AudioEngine.h"

// The four screens Section 6.1 requires - main menu, campaign map, level screen and result
// view - plus the input that drives them.
//
// Every mission rule lives in MissionSession, which has no SFML reference and is tested
// headlessly. This class turns a keypress or a click into a call on that session, asks the
// session what happened, and draws it. It decides nothing about a graph and implements no
// algorithm.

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

    // Renders one frame of the current screen into any target. run() draws to the window;
    // the screenshot mode draws to a texture. Keeping the drawing independent of where it
    // lands is what lets the screens be captured and inspected without a person at the
    // keyboard.
    void drawCurrentScreen(sf::RenderTarget& target);

    // Used by the screenshot mode to walk the game through its screens.
    bool prepare(Renderer* sharedRenderer);
    void showScreen(int screenId) { screen = screenId; }
    void setRepresentation(int mode) { representationMode = mode; }
    void openLevel(int index) { enterLevel(index); }
    MissionSession& session() { return mission; }
    LevelManager& levels() { return campaign; }
    void setResultFromSession();

    // The screenshot mode freezes the clock, so a captured screen is the same every
    // time it is captured and two runs can be compared.
    void setAnimationTime(float seconds);
    AudioEngine& audio() { return sound; }

private:
    void handleEvent(const sf::Event& event);
    void handleKey(sf::Keyboard::Key key);
    void handleClick(sf::Vector2f point);
    void handleHover(sf::Vector2f point);

    void drawMenu(sf::RenderTarget& target);
    void drawMap(sf::RenderTarget& target);
    void drawLevel(sf::RenderTarget& target);
    void drawResult(sf::RenderTarget& target);
    void drawHelp(sf::RenderTarget& target);

    void enterLevel(int index);
    void afterPlayerAction();

    // Starts the quarter-second wipe played whenever the screen changes.
    void goToScreen(int screenId);
    void drawTransition(sf::RenderTarget& target);

    sf::RenderWindow window;
    Renderer ownRenderer;
    Renderer* renderer;
    StatePanel panel;
    LevelManager campaign;
    MissionSession mission;

    int screen;
    int currentLevel;
    int menuIndex;
    int mapIndex;
    int representationMode;   // Mission 1.1: 0 list, 1 matrix, 2 edge list

    bool lastSolved;
    int lastStars;
    bool running;

    AudioEngine sound;
    float elapsed;          // seconds since the game started; drives every animation
    float transition;       // 1 at a screen change, falling to 0
    float resultShown;      // seconds the result screen has been up, for the star pops
    int lastMistakes;       // to notice a mistake happening and play the cue for it
};

} // namespace vh

#endif
