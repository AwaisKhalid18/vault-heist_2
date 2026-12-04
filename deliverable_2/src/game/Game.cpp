#include "game/Game.h"

namespace vh {

Game::Game()
    : window(), ownRenderer(), renderer(&ownRenderer), panel(), campaign(), mission(),
      screen(ScreenId::MENU), currentLevel(0), menuIndex(0), mapIndex(0),
      representationMode(0), lastSolved(false), lastStars(0), running(true) {}

bool Game::prepare(Renderer* sharedRenderer) {
    if (sharedRenderer != 0) {
        renderer = sharedRenderer;
        return renderer->hasFont();
    }
    renderer = &ownRenderer;
    return ownRenderer.loadFont();
}

int Game::run() {
    window.create(sf::VideoMode({Theme::windowWidth(), Theme::windowHeight()}),
                  "Vault Heist: The Escape Network");
    window.setFramerateLimit(60);

    if (!prepare(0)) {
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
        if (screen == ScreenId::LEVEL) { mission.animation().update(seconds); }

        window.clear(Theme::background());
        drawCurrentScreen(window);
        window.display();
    }

    if (window.isOpen()) { window.close(); }
    return 0;
}

void Game::drawCurrentScreen(sf::RenderTarget& target) {
    if (screen == ScreenId::MENU)        { drawMenu(target); }
    else if (screen == ScreenId::MAP)    { drawMap(target); }
    else if (screen == ScreenId::LEVEL)  { drawLevel(target); }
    else if (screen == ScreenId::RESULT) { drawResult(target); }
    else                                 { drawHelp(target); }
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
            if (menuIndex == 0)      { screen = ScreenId::MAP; }
            else if (menuIndex == 1) { screen = ScreenId::HELP; }
            else                     { running = false; }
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
    AnimationController& playback = mission.animation();

    if (key == sf::Keyboard::Key::Space)     { playback.stop(); playback.step(); }   // Step
    if (key == sf::Keyboard::Key::R)         { playback.toggleRun(); }               // Run
    if (key == sf::Keyboard::Key::Backspace) { mission.restart(); }                  // Restart
    if (key == sf::Keyboard::Key::Enter)     { mission.submit(); afterPlayerAction(); }

    // Follow-up questions are answered with the number printed beside each choice.
    if (mission.activeQuestion() != 0) {
        int pick = -1;
        if (key == sf::Keyboard::Key::Num1) { pick = 0; }
        if (key == sf::Keyboard::Key::Num2) { pick = 1; }
        if (key == sf::Keyboard::Key::Num3) { pick = 2; }
        if (key == sf::Keyboard::Key::Num4) { pick = 3; }
        if (pick >= 0) { mission.answerChoice(pick); afterPlayerAction(); }
    }
    if (key == sf::Keyboard::Key::Left)      { playback.stop(); playback.back(); }
    if (key == sf::Keyboard::Key::Right)     { playback.stop(); playback.step(); }
    if (key == sf::Keyboard::Key::Tab) {
        representationMode = (representationMode + 1) % 3;
    }
    if (key == sf::Keyboard::Key::Escape) {
        playback.stop();
        screen = ScreenId::MAP;
    }
}

void Game::handleHover(sf::Vector2f point) {
    if (screen != ScreenId::LEVEL || !mission.hasLevel()) { return; }
    CanvasOverlay& marks = mission.editableOverlay();
    if (point.x > Theme::canvasWidth()) {
        marks.hoverVertex = -1;
        marks.hoverEdge = -1;
        return;
    }
    const Graph& graph = mission.level().graph;
    marks.hoverVertex = Renderer::vertexAt(graph, point);
    marks.hoverEdge = (marks.hoverVertex >= 0) ? -1 : Renderer::edgeAt(graph, point);
}

void Game::handleClick(sf::Vector2f point) {
    if (screen == ScreenId::MENU) {
        for (int i = 0; i < 3; i = i + 1) {               // the rows drawMenu lays out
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

    if (screen != ScreenId::LEVEL || !mission.hasLevel()) { return; }
    if (point.x > Theme::canvasWidth()) { return; }

    const Graph& graph = mission.level().graph;
    int vertex = Renderer::vertexAt(graph, point);
    if (vertex >= 0) {
        mission.clickVertex(vertex);
    } else {
        int edge = Renderer::edgeAt(graph, point);
        if (edge < 0) { return; }
        mission.clickEdge(edge);
    }
    afterPlayerAction();
}

// =====================================================================================
// level flow
// =====================================================================================

void Game::enterLevel(int index) {
    currentLevel = index;
    screen = ScreenId::LEVEL;
    representationMode = 0;
    mission.begin(&campaign.level(index));
    lastSolved = false;
    lastStars = 0;
}

// The session decides when a mission is over; the controller only reacts to that.
void Game::afterPlayerAction() {
    if (!mission.isFinished()) { return; }
    setResultFromSession();
}

void Game::setResultFromSession() {
    lastSolved = mission.isSolved();
    lastStars = mission.stars();
    campaign.recordStars(currentLevel, lastStars);
    screen = ScreenId::RESULT;
}

} // namespace vh
