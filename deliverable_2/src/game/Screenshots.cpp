#include "game/Screenshots.h"
#include "game/Theme.h"
#include <iostream>

// Renders each screen to an image file instead of to a window.
//
// The mission rules are checked by tests/game/MissionTests, which never opens a window.
// That leaves one thing those tests cannot speak for: whether the drawing actually puts
// the state on screen legibly - whether the labels fit, whether the panel overflows,
// whether a highlight lands where it should. This mode exists so that can be looked at
// rather than assumed, and so the same look can be re-checked after any change to the
// renderer without a person sitting through ten missions.
//
// It drives the real Game through its real screens; nothing here is a mock-up.

namespace vh {

static bool capture(Game& game, const std::string& path, unsigned int width,
                    unsigned int height) {
    // Why this is supersampled rather than multisampled.
    //
    // The window asks its context for 8x multisampling, which is what keeps the circles and
    // the rotated street rectangles from being drawn with staircased edges. Asking a render
    // texture for the same thing works and looks the same - but it stopped these captures
    // being reproducible. Two runs of --shots, same frozen clock, same everything, produced
    // files with different checksums, because resolving a multisampled buffer on this driver
    // does not round every sample the same way twice.
    //
    // So the captures take the other road to the same place: draw at twice the width and
    // twice the height with no multisampling at all, then average each 2x2 block down. That
    // is deterministic - it is just integer arithmetic on pixels - and it anti-aliases
    // everything in the frame including the insides of the glyphs, which multisampling does
    // not touch. It costs a larger buffer and one pass over it, which no player ever waits
    // on because this mode does not run during play.
    const unsigned int factor = 2u;

    sf::RenderTexture target;
    if (!target.resize(sf::Vector2u(width * factor, height * factor))) {
        std::cout << "could not create a render target\n";
        return false;
    }

    // The view is set from the final aspect ratio, which the oversized buffer shares, so the
    // picture is identical to the window's - only sampled more finely.
    target.setView(Theme::stageView(sf::Vector2u(width, height)));
    target.clear(Theme::background());
    game.drawCurrentScreen(target);
    target.display();

    sf::Image large = target.getTexture().copyToImage();
    sf::Image small(sf::Vector2u(width, height), sf::Color::Black);

    const unsigned int block = factor * factor;
    for (unsigned int y = 0; y < height; y = y + 1) {
        for (unsigned int x = 0; x < width; x = x + 1) {
            unsigned int r = 0;
            unsigned int g = 0;
            unsigned int b = 0;
            unsigned int a = 0;
            for (unsigned int dy = 0; dy < factor; dy = dy + 1) {
                for (unsigned int dx = 0; dx < factor; dx = dx + 1) {
                    sf::Color sample =
                        large.getPixel(sf::Vector2u(x * factor + dx, y * factor + dy));
                    r = r + (unsigned int)sample.r;
                    g = g + (unsigned int)sample.g;
                    b = b + (unsigned int)sample.b;
                    a = a + (unsigned int)sample.a;
                }
            }
            small.setPixel(sf::Vector2u(x, y),
                           sf::Color((std::uint8_t)(r / block), (std::uint8_t)(g / block),
                                     (std::uint8_t)(b / block), (std::uint8_t)(a / block)));
        }
    }

    if (!small.saveToFile(path)) {
        std::cout << "could not write " << path << "\n";
        return false;
    }
    std::cout << "wrote " << path << "\n";
    return true;
}

int Screenshots::captureAll(const std::string& directory) {
    Game game;
    if (!game.prepare(0)) {
        std::cout << "no usable font, so there is nothing worth capturing\n";
        return 2;
    }

    // The interface animates off a clock. Freezing that clock at a fixed moment is what
    // keeps these captures reproducible: without it, every run would differ in the phase
    // of a pulse or the position of a drifting light, and comparing a screen with the
    // one captured before a change would tell you nothing.
    game.setAnimationTime(7.25f);

    unsigned int w = Theme::windowWidth();
    unsigned int h = Theme::windowHeight();
    std::string base = directory + "/";

    // 1. The main menu and the instructions.
    game.showScreen(ScreenId::MENU);
    capture(game, base + "01-main-menu.png", w, h);

    game.showScreen(ScreenId::HELP);
    capture(game, base + "02-instructions.png", w, h);

    // 2. The campaign map, fresh.
    game.showScreen(ScreenId::MAP);
    capture(game, base + "03-campaign-map-fresh.png", w, h);

    // 3. Mission 1.1, which shows the three representations rather than a trace.
    game.openLevel(0);
    capture(game, base + "04-level-1-1-adjacency-list.png", w, h);
    game.setRepresentation(1);
    capture(game, base + "05-level-1-1-adjacency-matrix.png", w, h);
    game.setRepresentation(2);
    capture(game, base + "06-level-1-1-edge-list.png", w, h);

    // 3b. Mission 1.1's representation question, asked once the degrees are in.
    {
        game.openLevel(0);
        const Level& level = game.session().level();
        for (int i = 0; i < level.expectedVertexSet.size(); i = i + 1) {
            game.session().clickVertex(level.expectedVertexSet.at(i));
        }
        game.session().submit();
        capture(game, base + "20-level-1-1-neighbour-question.png", w, h);
    }

    // 4. Mission 1.2, BFS, part way through both the algorithm and the player's answer.
    game.openLevel(1);
    for (int i = 0; i < 9; i = i + 1) { game.session().animation().step(); }
    {
        const Level& level = game.session().level();
        for (int i = 0; i < 3; i = i + 1) {
            game.session().clickVertex(level.expectedVertexOrder.at(i));
        }
    }
    capture(game, base + "07-level-1-2-bfs-queue.png", w, h);

    // 4b. The same mission after BFS is answered: the DFS follow-up, with its own stack.
    //     Section 3 asks Mission 1.2 to visualise a queue or a stack; it shows both.
    {
        game.openLevel(1);
        const Level& level = game.session().level();
        for (int i = 0; i < level.expectedVertexOrder.size(); i = i + 1) {
            game.session().clickVertex(level.expectedVertexOrder.at(i));
        }
        for (int i = 0; i < 7; i = i + 1) { game.session().animation().step(); }
        const Question* q = game.session().activeQuestion();
        if (q != 0 && q->kind == Question::VERTEX_SEQUENCE) {
            for (int i = 0; i < 2 && i < q->expectedOrder.size(); i = i + 1) {
                game.session().clickVertex(q->expectedOrder.at(i));
            }
        }
        capture(game, base + "17-level-1-2-dfs-stack.png", w, h);
    }

    // 4c. The component and cycle questions, which is where connectedComponents and
    //     detectUndirectedCycle reach the player rather than only the test suite.
    // Replayed from the start, so the shot shows a clean run rather than one carrying
    // the half-finished sequence the shot above was posed with.
    {
        game.openLevel(1);
        const Level& level = game.session().level();
        for (int i = 0; i < level.expectedVertexOrder.size(); i = i + 1) {
            game.session().clickVertex(level.expectedVertexOrder.at(i));
        }
        const Question* q = game.session().activeQuestion();
        while (q != 0 && q->kind != Question::CHOICE && !game.session().isFinished()) {
            for (int i = 0; i < q->expectedOrder.size(); i = i + 1) {
                game.session().clickVertex(q->expectedOrder.at(i));
            }
            q = game.session().activeQuestion();
        }
        capture(game, base + "18-level-1-2-components-question.png", w, h);
    }

    // 5. Mission 2.1, Dijkstra, with the distance table filled in.
    game.openLevel(2);
    for (int i = 0; i < 16; i = i + 1) { game.session().animation().step(); }
    {
        const Level& level = game.session().level();
        for (int i = 0; i < 3; i = i + 1) {
            game.session().clickVertex(level.expectedVertexOrder.at(i));
        }
    }
    capture(game, base + "08-level-2-1-dijkstra.png", w, h);

    // 5b. Dijkstra answered, and the player now has to produce the route itself.
    {
        game.openLevel(2);
        const Level& level = game.session().level();
        for (int i = 0; i < level.expectedVertexOrder.size(); i = i + 1) {
            game.session().clickVertex(level.expectedVertexOrder.at(i));
        }
        const Question* q = game.session().activeQuestion();
        if (q != 0 && q->kind == Question::VERTEX_SEQUENCE) {
            for (int i = 0; i < 2 && i < q->expectedOrder.size(); i = i + 1) {
                game.session().clickVertex(q->expectedOrder.at(i));
            }
        }
        capture(game, base + "19-level-2-1-route-readback.png", w, h);
    }

    // 6. Mission 2.2, Bellman-Ford, run to the end so the negative loop is on screen.
    game.openLevel(3);
    while (!game.session().animation().atEnd()) { game.session().animation().step(); }
    capture(game, base + "09-level-2-2-negative-cycle.png", w, h);

    // 7. Mission 3.1, Kruskal, with a wrong click so the rejection message is visible.
    game.openLevel(4);
    for (int i = 0; i < 8; i = i + 1) { game.session().animation().step(); }
    {
        const Level& level = game.session().level();
        game.session().clickEdge(level.expectedEdgeOrder.at(0));
        game.session().clickEdge(level.expectedEdgeOrder.at(1));
        int cycleClosing = -1;
        for (int e = 0; e < level.graph.edgeCount() && cycleClosing < 0; e = e + 1) {
            if (!level.expectedEdgeOrder.contains(e)) { cycleClosing = e; }
        }
        if (cycleClosing >= 0) { game.session().clickEdge(cycleClosing); }
    }
    capture(game, base + "10-level-3-1-kruskal-rejection.png", w, h);

    // 8. Mission 4.2, the crew split, part assigned.
    game.openLevel(7);
    {
        const Level& level = game.session().level();
        for (int v = 0; v < 4; v = v + 1) {
            game.session().clickVertex(v);
            if (level.expectedColour.at(v) == 1) { game.session().clickVertex(v); }
        }
    }
    capture(game, base + "11-level-4-2-two-colouring.png", w, h);

    // 9. Mission 5.1, the weak points, run to the end.
    game.openLevel(8);
    while (!game.session().animation().atEnd()) { game.session().animation().step(); }
    capture(game, base + "12-level-5-1-bridges.png", w, h);

    // 10. Mission 5.2, maximum flow, run to the end so the cut is drawn.
    game.openLevel(9);
    while (!game.session().animation().atEnd()) { game.session().animation().step(); }
    capture(game, base + "13-level-5-2-maxflow-mincut.png", w, h);

    // 11. The result view, after a mission is cleared.
    game.openLevel(4);
    {
        const Level& level = game.session().level();
        for (int i = 0; i < level.expectedEdgeOrder.size(); i = i + 1) {
            game.session().clickEdge(level.expectedEdgeOrder.at(i));
        }
    }
    game.setResultFromSession();
    capture(game, base + "14-result-cleared.png", w, h);

    // 12. The result view after the budget runs out.
    game.openLevel(6);
    {
        const Level& level = game.session().level();
        int wrong = -1;
        for (int v = 0; v < level.graph.vertexCount() && wrong < 0; v = v + 1) {
            if (v != level.expectedVertexOrder.at(0)) { wrong = v; }
        }
        for (int i = 0; i < 40 && !game.session().isFinished(); i = i + 1) {
            game.session().clickVertex(wrong);
        }
    }
    game.setResultFromSession();
    capture(game, base + "15-result-failed.png", w, h);

    // 13. The campaign map again, now showing progress.
    game.showScreen(ScreenId::MAP);
    capture(game, base + "16-campaign-map-progress.png", w, h);

    return 0;
}

} // namespace vh
