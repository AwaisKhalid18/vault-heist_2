#include <iostream>
#include "game/Game.h"

// Vault Heist: The Escape Network.
//
// The engine under include/core is a separate program's worth of code that knows nothing
// about this file; see deliverable_2/docs/WORK_DIVISION.md. Everything here does is open a
// window and hand control to the level controller.

int main() {
    vh::Game game;
    int outcome = game.run();

    if (outcome == 2) {
        std::cout << "No usable font was found.\n"
                  << "The game labels every district and street, so it needs one.\n"
                  << "Put a .ttf file at deliverable_2/assets/font.ttf and run it again.\n";
    }
    return outcome;
}
