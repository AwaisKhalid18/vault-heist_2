#include <iostream>
#include <string>
#include "game/Game.h"
#include "game/Screenshots.h"

// Vault Heist: The Escape Network.
//
// The engine under include/core is a separate program's worth of code that knows nothing
// about this file; see deliverable_2/docs/WORK_DIVISION.md.
//
//   vaultheist.exe                   play
//   vaultheist.exe --shots <dir>     draw every screen to a PNG in <dir> and exit

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i = i + 1) {
        if (std::string(argv[i]) == "--shots") {
            std::string directory = (i + 1 < argc) ? std::string(argv[i + 1])
                                                   : std::string("docs/screens");
            return vh::Screenshots::captureAll(directory);
        }
    }

    vh::Game game;
    int outcome = game.run();

    if (outcome == 2) {
        std::cout << "No usable font was found.\n"
                  << "The game labels every district and street, so it needs one.\n"
                  << "Put a .ttf file at deliverable_2/assets/font.ttf and run it again.\n";
    }
    return outcome;
}
