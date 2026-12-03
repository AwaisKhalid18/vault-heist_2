#ifndef VH_GAME_SCREENSHOTS_H
#define VH_GAME_SCREENSHOTS_H

#include <string>
#include "Game.h"

// Draws every screen to a PNG instead of to a window, so the interface can be looked at
// and re-checked after a change without playing through ten missions by hand.
//
//   vaultheist.exe --shots docs/screens

namespace vh {

class Screenshots {
public:
    static int captureAll(const std::string& directory);
};

} // namespace vh

#endif
