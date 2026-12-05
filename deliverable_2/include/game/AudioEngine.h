#ifndef VH_GAME_AUDIOENGINE_H
#define VH_GAME_AUDIOENGINE_H

#include <SFML/Audio.hpp>
#include "core/ds/DynArray.h"

// Sound for the heist: one looping music bed and a handful of short cues.
//
// Every sample in this project is generated at run time. Nothing is loaded from disk and no
// audio file ships with the source, which keeps the single-executable property the rest of
// the build works for, and avoids attaching someone else's music to a coursework submission.
// The music is a twenty-seven second loop built from oscillators: a pad on a four-chord
// progression in A minor, a plucked bass, a pentatonic arpeggio through a delay line, and
// filtered noise for the off-beats.
//
// SFML's loadFromSamples() wants a std::vector for its channel map, which the project rules
// do not allow, so the generated audio is packed into a RIFF/WAVE image in memory by hand
// and handed to loadFromMemory(), which takes a plain pointer and a length.
//
// Audio lives in the game layer only. The engine does not know this file exists, and neither
// does MissionSession - Game decides when a cue plays, by watching what the session reports.

namespace vh {

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine& other) = delete;
    AudioEngine& operator=(const AudioEngine& other) = delete;

    // Builds every buffer and starts the music. Safe to call once; later calls do nothing.
    void start();

    // Which cue to play. Named constants on a class, because enums are not allowed here.
    static constexpr int MOVE    = 0;   // moving through a menu
    static constexpr int SELECT  = 1;   // opening a mission, confirming
    static constexpr int CORRECT = 2;   // a right click or a right answer
    static constexpr int WRONG   = 3;   // a mistake
    static constexpr int STEP    = 4;   // the algorithm advancing one state
    static constexpr int CLEARED = 5;   // mission solved
    static constexpr int FAILED  = 6;   // out of budget
    static constexpr int CUE_COUNT = 7;

    void cue(int which);

    void setMusicOn(bool on);
    void toggleMusic() { setMusicOn(!musicWanted); }
    bool musicOn() const { return musicWanted; }

    void setSoundOn(bool on) { effectsWanted = on; }
    void toggleSound() { effectsWanted = !effectsWanted; }
    bool soundOn() const { return effectsWanted; }

    // False when the machine has no audio device at all. The game still runs; it is silent.
    bool available() const { return ready; }

    // Writes the generated music out as a .wav, so it can be listened to without playing
    // the game and so the synthesis can be checked rather than assumed. Used by
    // main.cpp's --audio-dump mode.
    static bool writeMusicWav(const char* path);

private:
    // --- synthesis ---------------------------------------------------------------------
    // All of these write mono 32-bit float frames in -1..1, which packWave turns into the
    // 16-bit RIFF image SFML reads.
    static void buildMusic(DynArray<float>& out, int rate);
    static void buildCue(DynArray<float>& out, int rate, int which);
    static void packWave(const DynArray<float>& frames, int rate, DynArray<unsigned char>& wav);

    bool ready;
    bool musicWanted;
    bool effectsWanted;

    // sf::Sound has no default constructor in SFML 3 - it must be given a buffer - so the
    // voices are made once the buffers exist and owned through pointers.
    sf::SoundBuffer musicBuffer;
    sf::Sound* musicVoice;

    sf::SoundBuffer cueBuffer[CUE_COUNT];
    sf::Sound* cueVoice[CUE_COUNT];
};

} // namespace vh

#endif
