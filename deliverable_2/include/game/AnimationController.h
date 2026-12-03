#ifndef VH_GAME_ANIMATIONCONTROLLER_H
#define VH_GAME_ANIMATIONCONTROLLER_H

#include "core/AlgoTrace.h"

// Steps through the states an algorithm already produced. Section 4.2 marks this module
// "Simplified - a simple update loop is sufficient", and that is what it is: a cursor into
// an AlgoTrace plus a timer.
//
// It holds a pointer to a trace it does not own. The trace belongs to the level, which
// outlives every playthrough of that level, so the pointer stays valid; detach() exists so
// that a level change cannot leave a stale one behind.

namespace vh {

class AnimationController {
public:
    AnimationController()
        : source(0), cursor(-1), playing(false), accumulator(0.0f), interval(0.55f) {}

    void attach(const AlgoTrace* trace) {
        source = trace;
        restart();
    }

    void detach() {
        source = 0;
        restart();
    }

    void restart() {
        cursor = -1;            // -1 means "not started", which is what Restart returns to
        playing = false;
        accumulator = 0.0f;
    }

    int stepCount() const { return source == 0 ? 0 : source->size(); }
    int index() const { return cursor; }
    bool isPlaying() const { return playing; }
    bool hasStarted() const { return cursor >= 0; }
    bool atEnd() const { return source != 0 && cursor >= source->size() - 1; }

    const AlgoStep* current() const {
        if (source == 0 || cursor < 0 || cursor >= source->size()) { return 0; }
        return &source->at(cursor);
    }

    // One meaningful algorithm state forward.
    void step() {
        if (source == 0) { return; }
        if (cursor < source->size() - 1) { cursor = cursor + 1; }
        else { playing = false; }
    }

    void back() {
        if (cursor > 0) { cursor = cursor - 1; }
    }

    // Run: play on to completion. It animates rather than jumping, because a result that
    // appeared instantly would show the answer without showing the algorithm.
    void toggleRun() {
        if (source == 0) { return; }
        if (atEnd()) { restart(); }
        playing = !playing;
        accumulator = 0.0f;
    }

    void stop() { playing = false; }

    void update(float seconds) {
        if (!playing || source == 0) { return; }
        accumulator = accumulator + seconds;
        while (accumulator >= interval) {
            accumulator = accumulator - interval;
            if (atEnd()) { playing = false; return; }
            step();
        }
    }

    void setInterval(float seconds) { interval = seconds; }
    float currentInterval() const { return interval; }

private:
    const AlgoTrace* source;
    int cursor;
    bool playing;
    float accumulator;
    float interval;
};

} // namespace vh

#endif
