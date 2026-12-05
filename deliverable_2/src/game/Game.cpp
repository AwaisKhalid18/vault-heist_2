#include "game/Game.h"

namespace vh {

Game::Game()
    : window(), ownRenderer(), renderer(&ownRenderer), panel(), campaign(), mission(),
      screen(ScreenId::MENU), currentLevel(0), menuIndex(0), mapIndex(0),
      representationMode(0), lastSolved(false), lastStars(0), running(true),
      sound(), elapsed(0.0f), transition(0.0f), resultShown(0.0f), lastMistakes(0) {}

bool Game::prepare(Renderer* sharedRenderer) {
    if (sharedRenderer != 0) {
        renderer = sharedRenderer;
        return renderer->hasFont();
    }
    renderer = &ownRenderer;
    return ownRenderer.loadFont();
}

int Game::run() {
    // Multisampling has to be asked for when the context is made; it cannot be turned on
    // afterwards. Every district is a circle and every street a rotated rectangle, so
    // without it the whole city is drawn with staircased edges.
    sf::ContextSettings settings;
    settings.antiAliasingLevel = Theme::antiAliasing();

    // Full HD, unless the desktop is smaller than that - a 1920 x 1080 window on a 1366 x 768
    // laptop opens with its bottom half off screen and its buttons unreachable. Shrinking in
    // steps keeps the aspect ratio, and because the layout is mapped through a view rather
    // than measured in pixels, a smaller window shows the same picture, just smaller.
    sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    unsigned int pixelWidth  = Theme::windowWidth();
    unsigned int pixelHeight = Theme::windowHeight();
    while (pixelWidth > desktop.x || pixelHeight + 80u > desktop.y) {
        pixelWidth  = pixelWidth * 4u / 5u;
        pixelHeight = pixelHeight * 4u / 5u;
        if (pixelWidth < 640u) { break; }
    }

    window.create(sf::VideoMode({pixelWidth, pixelHeight}),
                  "Vault Heist: The Escape Network",
                  sf::Style::Default, sf::State::Windowed, settings);
    window.setFramerateLimit(60);
    window.setView(Theme::stageView(window.getSize()));

    if (!prepare(0)) {
        // Without a face nothing can be labelled, and an unlabelled graph teaches nothing.
        // Say so plainly instead of opening a window full of blank circles.
        return 2;
    }

    // Generating the music takes a moment, so it happens after the window is up rather
    // than before it, and a machine with no sound device simply stays quiet.
    sound.start();

    sf::Clock clock;
    while (window.isOpen() && running) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            handleEvent(*event);
        }

        float seconds = clock.restart().asSeconds();
        if (seconds > 0.1f) { seconds = 0.1f; }   // a dragged window must not jump
        elapsed = elapsed + seconds;
        renderer->setTime(elapsed);
        if (transition > 0.0f) { transition = transition - seconds * 4.0f; }
        if (transition < 0.0f) { transition = 0.0f; }
        if (screen == ScreenId::RESULT) { resultShown = resultShown + seconds; }
        if (screen == ScreenId::LEVEL) { mission.animation().update(seconds); }

        window.clear(Theme::background());
        drawCurrentScreen(window);
        drawTransition(window);
        window.display();
    }

    if (window.isOpen()) { window.close(); }
    return 0;
}

void Game::setAnimationTime(float seconds) {
    elapsed = seconds;
    resultShown = seconds;
    transition = 0.0f;
    renderer->setTime(seconds);
}

// Every screen change plays the same short wipe. It is not decoration: without it the
// jump from a dense graph to the result sheet is abrupt enough to lose the player's
// place on screen.
void Game::goToScreen(int screenId) {
    if (screen != screenId) { transition = 1.0f; }
    if (screenId == ScreenId::RESULT) { resultShown = 0.0f; }
    screen = screenId;
}

void Game::drawTransition(sf::RenderTarget& target) {
    if (transition <= 0.0f) { return; }
    sf::RectangleShape veil(sf::Vector2f(Theme::stageWidth(), Theme::layoutHeight()));
    veil.setPosition(sf::Vector2f(Theme::stageLeft(), 0.0f));
    veil.setFillColor(Theme::withAlpha(sf::Color(4, 5, 9), transition * 0.85f));
    target.draw(veil);
}

void Game::drawCurrentScreen(sf::RenderTarget& target) {
    renderer->drawBackdrop(target);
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
    // The layout is a fixed size in layout units, so a resize does not reflow anything - it
    // only changes how much of the stage is visible either side of it. Recomputing the view
    // from the new pixel size keeps the scale equal on both axes, so nothing is stretched.
    if (const sf::Event::Resized* resized = event.getIf<sf::Event::Resized>()) {
        window.setView(Theme::stageView(resized->size));
        return;
    }
    if (const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>()) {
        handleKey(key->code);
        return;
    }
    if (const sf::Event::MouseButtonPressed* click
            = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            handleClick(window.mapPixelToCoords(click->position));
        }
        return;
    }
    if (const sf::Event::MouseMoved* move = event.getIf<sf::Event::MouseMoved>()) {
        // mapPixelToCoords runs the view backwards, turning a pixel the player clicked into
        // the layout coordinate the city was drawn at. Without it every hit test would be
        // out by the full HD scale factor and nothing on the canvas would be clickable.
        handleHover(window.mapPixelToCoords(move->position));
    }
}

void Game::handleKey(sf::Keyboard::Key key) {
    // M and N work on every screen: a player who wants the music off should not have to
    // find a particular screen to turn it off from.
    if (key == sf::Keyboard::Key::M) { sound.toggleMusic(); return; }
    if (key == sf::Keyboard::Key::N) { sound.toggleSound(); return; }

    if (screen == ScreenId::MENU) {
        if (key == sf::Keyboard::Key::Up)   { menuIndex = (menuIndex + 2) % 3; sound.cue(AudioEngine::MOVE); }
        if (key == sf::Keyboard::Key::Down) { menuIndex = (menuIndex + 1) % 3; sound.cue(AudioEngine::MOVE); }
        if (key == sf::Keyboard::Key::Enter) {
            if (menuIndex == 0)      { goToScreen(ScreenId::MAP); }
            else if (menuIndex == 1) { goToScreen(ScreenId::HELP); }
            else                     { running = false; }
        }
        if (key == sf::Keyboard::Key::Escape) { running = false; }
        return;
    }

    if (screen == ScreenId::HELP) {
        if (key == sf::Keyboard::Key::Escape || key == sf::Keyboard::Key::Enter) {
            goToScreen(ScreenId::MENU);
        }
        return;
    }

    if (screen == ScreenId::MAP) {
        int count = campaign.levelCount();
        int wasAt = mapIndex;
        if (key == sf::Keyboard::Key::Up)    { mapIndex = (mapIndex + count - 2) % count; }
        if (key == sf::Keyboard::Key::Down)  { mapIndex = (mapIndex + 2) % count; }
        if (key == sf::Keyboard::Key::Left)  { mapIndex = (mapIndex + count - 1) % count; }
        if (key == sf::Keyboard::Key::Right) { mapIndex = (mapIndex + 1) % count; }
        if (mapIndex != wasAt) { sound.cue(AudioEngine::MOVE); }
        if (key == sf::Keyboard::Key::Enter && campaign.isUnlocked(mapIndex)) {
            enterLevel(mapIndex);
        }
        if (key == sf::Keyboard::Key::Escape) { goToScreen(ScreenId::MENU); }
        return;
    }

    if (screen == ScreenId::RESULT) {
        if (key == sf::Keyboard::Key::Enter)  { goToScreen(ScreenId::MAP); }
        if (key == sf::Keyboard::Key::R)      { enterLevel(currentLevel); }
        if (key == sf::Keyboard::Key::Escape) { goToScreen(ScreenId::MAP); }
        return;
    }

    // --- the level screen: Section 6.2's required controls ---------------------------
    AnimationController& playback = mission.animation();

    if (key == sf::Keyboard::Key::Space)     { playback.stop(); playback.step(); sound.cue(AudioEngine::STEP); }   // Step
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
        goToScreen(ScreenId::MAP);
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
        goToScreen(ScreenId::MAP);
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
    goToScreen(ScreenId::LEVEL);
    representationMode = 0;
    mission.begin(&campaign.level(index));
    lastSolved = false;
    lastStars = 0;
    lastMistakes = mission.score().mistakes();
    sound.cue(AudioEngine::SELECT);
}

// The session decides when a mission is over; the controller only reacts to that.
// Called after every click, key answer and submission. The session is the authority on
// what happened - this only reads it and picks a sound, so no rule lives here.
void Game::afterPlayerAction() {
    int mistakes = mission.score().mistakes();
    if (mistakes > lastMistakes) {
        sound.cue(AudioEngine::WRONG);
    } else if (mission.feedback().kind == PanelFeedback::GOOD) {
        sound.cue(AudioEngine::CORRECT);
    }
    lastMistakes = mistakes;

    if (!mission.isFinished()) { return; }
    setResultFromSession();
    sound.cue(mission.isSolved() ? AudioEngine::CLEARED : AudioEngine::FAILED);
    transition = 1.0f;
    resultShown = 0.0f;
}

void Game::setResultFromSession() {
    lastSolved = mission.isSolved();
    lastStars = mission.stars();
    campaign.recordStars(currentLevel, lastStars);
    screen = ScreenId::RESULT;
}

} // namespace vh
