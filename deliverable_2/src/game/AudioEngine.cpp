#include "game/AudioEngine.h"
#include <cmath>
#include <cstdio>

namespace vh {

// ---------------------------------------------------------------------------------------
// Small synthesis helpers.
//
// These are file-static free functions rather than members: the project forbids global
// variables, not local helpers, and none of them keeps state between calls except through
// arguments passed by reference.
// ---------------------------------------------------------------------------------------

// Phase is in turns (0..1), not radians, so wrapping is a subtraction of whole numbers.
static float wrapTurn(float phase) {
    return phase - std::floor(phase);
}

static float oscSine(float phase) {
    return std::sin(6.2831853f * wrapTurn(phase));
}

static float oscTriangle(float phase) {
    float t = wrapTurn(phase);
    return (t < 0.5f) ? (4.0f * t - 1.0f) : (3.0f - 4.0f * t);
}

static float oscSaw(float phase) {
    return 2.0f * wrapTurn(phase) - 1.0f;
}

// A deliberately plain generator. The seed travels by reference so no state is global, and
// the same seed always produces the same noise, which keeps the music byte-identical run to
// run - the screenshots and the tests both benefit from that.
static float noise(unsigned int& seed) {
    seed = seed * 1664525u + 1013904223u;
    return (float)((int)((seed >> 9) & 0xFFFFu) - 32768) / 32768.0f;
}

// MIDI note number to hertz. 69 is A4 = 440 Hz.
static float noteHz(float midi) {
    return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
}

// Percussive envelope: rises over attack, then decays exponentially.
static float pluck(float t, float attack, float decay) {
    if (t < 0.0f) { return 0.0f; }
    if (t < attack) { return t / attack; }
    return std::exp(-(t - attack) / decay);
}

// Smooth swell, for pads: in over the first quarter, out over the last third.
static float swell(float t, float length) {
    if (t < 0.0f || t > length) { return 0.0f; }
    float rise = length * 0.25f;
    float fall = length * 0.35f;
    if (t < rise) { return t / rise; }
    if (t > length - fall) { return (length - t) / fall; }
    return 1.0f;
}

// One-pole low-pass. The previous output travels by reference, so a caller can run several
// independent filters without any shared state.
static float lowPass(float input, float& memory, float cutoff) {
    if (cutoff < 0.0005f) { cutoff = 0.0005f; }
    if (cutoff > 0.9f) { cutoff = 0.9f; }
    memory = memory + cutoff * (input - memory);
    return memory;
}

// Keeps the mix inside -1..1 without the hard edges clipping would add.
static float softClip(float x) {
    if (x > 2.5f) { return 1.0f; }
    if (x < -2.5f) { return -1.0f; }
    return x - (x * x * x) / 12.0f;
}

// ---------------------------------------------------------------------------------------
// The music bed
// ---------------------------------------------------------------------------------------

void AudioEngine::buildMusic(DynArray<float>& out, int rate) {
    // 72 beats per minute, four beats to the bar, eight bars. The loop length is a whole
    // number of beats so the end meets the beginning without a click.
    const double bpm = 72.0;
    const double beat = 60.0 / bpm;
    const int barCount = 8;
    const double barLength = beat * 4.0;
    const int frames = (int)(barLength * (double)barCount * (double)rate + 0.5);

    out.resize(frames, 0.0f);
    out.fill(0.0f);

    // A minor, then F, C, G - twice. Voiced close together so the pad moves by step
    // rather than leaping, which is what stops a four-chord loop sounding like an exercise.
    const float padVoice[8][3] = {
        { 57.0f, 60.0f, 64.0f },   // Am  A  C  E
        { 57.0f, 60.0f, 65.0f },   // F   A  C  F
        { 55.0f, 60.0f, 64.0f },   // C   G  C  E
        { 55.0f, 59.0f, 62.0f },   // G   G  B  D
        { 57.0f, 60.0f, 64.0f },
        { 57.0f, 60.0f, 65.0f },
        { 55.0f, 60.0f, 64.0f },
        { 55.0f, 59.0f, 62.0f }
    };
    const float bassNote[8] = { 33.0f, 29.0f, 36.0f, 31.0f, 33.0f, 29.0f, 36.0f, 31.0f };

    // A minor pentatonic, which is why the arpeggio never collides with the chords.
    const float arpNote[10] = { 69.0f, 72.0f, 74.0f, 76.0f, 79.0f,
                                76.0f, 74.0f, 72.0f, 69.0f, 67.0f };

    unsigned int seed = 20240917u;
    float padFilter = 0.0f;
    float hatFilter = 0.0f;

    // The arpeggio runs through a delay line, which is what gives the loop its space.
    const int delayFrames = (int)(beat * 0.75 * (double)rate);
    DynArray<float> delayLine;
    delayLine.resize(delayFrames > 0 ? delayFrames : 1, 0.0f);
    delayLine.fill(0.0f);
    int delayCursor = 0;

    for (int i = 0; i < frames; i = i + 1) {
        double time = (double)i / (double)rate;
        int bar = (int)(time / barLength);
        if (bar > barCount - 1) { bar = barCount - 1; }
        double inBar = time - (double)bar * barLength;

        // --- pad: three voices, slightly detuned against each other ---------------------
        float pad = 0.0f;
        for (int v = 0; v < 3; v = v + 1) {
            float hz = noteHz(padVoice[bar][v]);
            float detune = 1.0f + ((float)v - 1.0f) * 0.0016f;
            pad = pad + oscSaw((float)(time * (double)(hz * detune))) * 0.33f;
            pad = pad + oscSine((float)(time * (double)(hz * 0.5f))) * 0.18f;
        }
        pad = pad * swell((float)inBar, (float)barLength) * 0.20f;

        // The cutoff breathes over the whole loop, so the pad opens and closes rather than
        // sitting still for twenty-seven seconds.
        float sweep = 0.055f + 0.045f * (0.5f + 0.5f * oscSine((float)(time / 13.3333)));
        pad = lowPass(pad, padFilter, sweep);

        // --- bass: root on beat one and beat three, plus a push before the bar turns -----
        float bass = 0.0f;
        float bassHz = noteHz(bassNote[bar]);
        const double hits[3] = { 0.0, beat * 2.0, beat * 3.5 };
        const float gains[3] = { 1.0f, 0.75f, 0.45f };
        for (int h = 0; h < 3; h = h + 1) {
            float since = (float)(inBar - hits[h]);
            if (since < 0.0f) { continue; }
            float env = pluck(since, 0.006f, 0.26f) * gains[h];
            bass = bass + (oscTriangle((float)(time * (double)bassHz)) * 0.7f
                         + oscSine((float)(time * (double)(bassHz * 0.5f))) * 0.5f) * env;
        }
        bass = bass * 0.34f;

        // --- arpeggio: eighth notes, entering only in the second half of the loop --------
        float arp = 0.0f;
        if (bar >= 2) {
            double step = beat * 0.5;
            int index = (int)(time / step);
            float since = (float)(time - (double)index * step);
            float hz = noteHz(arpNote[index % 10] - 12.0f);
            float env = pluck(since, 0.004f, 0.11f);
            float voiceGain = (bar >= 4) ? 0.16f : 0.09f;
            arp = (oscTriangle((float)(time * (double)hz)) * 0.8f
                 + oscSine((float)(time * (double)(hz * 2.0f))) * 0.2f) * env * voiceGain;
        }

        // Feed the delay, then read it back a dotted eighth later.
        float echoed = delayLine.at(delayCursor);
        delayLine[delayCursor] = arp + echoed * 0.42f;
        delayCursor = delayCursor + 1;
        if (delayCursor >= delayLine.size()) { delayCursor = 0; }
        arp = arp + echoed * 0.55f;

        // --- hats: filtered noise on the off-beats, quiet enough to be felt not heard ----
        float hat = 0.0f;
        {
            double step = beat * 0.5;
            int index = (int)(time / step);
            float since = (float)(time - (double)index * step);
            if ((index % 2) == 1) {
                float env = pluck(since, 0.001f, 0.022f);
                float n = noise(seed);
                float bright = n - lowPass(n, hatFilter, 0.45f);   // crude high-pass
                hat = bright * env * 0.05f;
            } else {
                lowPass(0.0f, hatFilter, 0.45f);
            }
        }

        // --- sub: a slow swell under everything, for weight -----------------------------
        float sub = oscSine((float)(time * (double)noteHz(bassNote[bar] - 12.0f)))
                  * 0.10f * (0.6f + 0.4f * oscSine((float)(time / 6.6667)));

        out[i] = softClip(pad + bass + arp + hat + sub);
    }

    // Cross-fade the very end into the very beginning so the loop point is inaudible.
    int blend = (int)(0.012 * (double)rate);
    if (blend > 0 && blend * 2 < frames) {
        for (int i = 0; i < blend; i = i + 1) {
            float mix = (float)i / (float)blend;
            int tail = frames - blend + i;
            out[tail] = out.at(tail) * (1.0f - mix) + out.at(i) * mix;
        }
    }
}

// ---------------------------------------------------------------------------------------
// Interface cues
// ---------------------------------------------------------------------------------------

void AudioEngine::buildCue(DynArray<float>& out, int rate, int which) {
    // Each cue says something different, so each has its own shape rather than one blip at
    // different pitches: a rising pair for correct, a falling rasp for wrong, a chord for
    // the mission clearing.
    float seconds = 0.14f;
    if (which == AudioEngine::CLEARED) { seconds = 1.10f; }
    if (which == AudioEngine::FAILED)  { seconds = 0.85f; }
    if (which == AudioEngine::WRONG)   { seconds = 0.30f; }
    if (which == AudioEngine::CORRECT) { seconds = 0.26f; }
    if (which == AudioEngine::STEP)    { seconds = 0.09f; }
    if (which == AudioEngine::MOVE)    { seconds = 0.07f; }

    int frames = (int)(seconds * (float)rate);
    out.resize(frames, 0.0f);
    out.fill(0.0f);

    unsigned int seed = 7771u + (unsigned int)which * 131u;
    float filter = 0.0f;

    for (int i = 0; i < frames; i = i + 1) {
        float t = (float)i / (float)rate;
        float value = 0.0f;

        if (which == AudioEngine::MOVE) {
            value = oscTriangle(t * 880.0f) * pluck(t, 0.002f, 0.020f) * 0.22f;

        } else if (which == AudioEngine::SELECT) {
            value = (oscTriangle(t * 587.33f) + oscSine(t * 880.0f) * 0.6f)
                  * pluck(t, 0.003f, 0.045f) * 0.22f;

        } else if (which == AudioEngine::STEP) {
            value = oscSine(t * 1320.0f) * pluck(t, 0.001f, 0.018f) * 0.13f;

        } else if (which == AudioEngine::CORRECT) {
            // Two notes a fifth apart, the second arriving slightly late.
            value = oscTriangle(t * 659.26f) * pluck(t, 0.003f, 0.09f) * 0.20f;
            float late = t - 0.075f;
            if (late > 0.0f) {
                value = value + oscTriangle(late * 987.77f) * pluck(late, 0.003f, 0.10f) * 0.20f;
            }

        } else if (which == AudioEngine::WRONG) {
            // A falling, slightly noisy buzz. Unpleasant on purpose, but short.
            float slide = 196.0f - 58.0f * (t / 0.30f);
            float body = oscSaw(t * slide) * 0.5f + noise(seed) * 0.18f;
            value = lowPass(body, filter, 0.14f) * pluck(t, 0.004f, 0.13f) * 0.30f;

        } else if (which == AudioEngine::CLEARED) {
            // A minor seventh arpeggio, one note every 90 ms, each ringing on.
            const float notes[4] = { 440.0f, 523.25f, 659.26f, 880.0f };
            for (int n = 0; n < 4; n = n + 1) {
                float since = t - 0.09f * (float)n;
                if (since <= 0.0f) { continue; }
                value = value + (oscTriangle(since * notes[n]) * 0.7f
                               + oscSine(since * notes[n] * 2.0f) * 0.22f)
                              * pluck(since, 0.005f, 0.42f) * 0.17f;
            }

        } else if (which == AudioEngine::FAILED) {
            // The same shape downwards, and flattened, so it reads as the opposite.
            const float notes[3] = { 523.25f, 415.30f, 311.13f };
            for (int n = 0; n < 3; n = n + 1) {
                float since = t - 0.14f * (float)n;
                if (since <= 0.0f) { continue; }
                value = value + (oscTriangle(since * notes[n]) * 0.6f
                               + oscSaw(since * notes[n] * 0.5f) * 0.25f)
                              * pluck(since, 0.008f, 0.34f) * 0.17f;
            }
            value = lowPass(value, filter, 0.30f);
        }

        out[i] = softClip(value);
    }

    // Every cue fades to silence at its end, so stopping one never clicks.
    int tail = (int)(0.008f * (float)rate);
    if (tail > 0 && tail < frames) {
        for (int i = 0; i < tail; i = i + 1) {
            float gain = (float)(tail - i) / (float)tail;
            out[frames - tail + i] = out.at(frames - tail + i) * gain;
        }
    }
}

// ---------------------------------------------------------------------------------------
// RIFF/WAVE packing
// ---------------------------------------------------------------------------------------

static void pushByte(DynArray<unsigned char>& out, unsigned char value) {
    out.push(value);
}

static void pushTag(DynArray<unsigned char>& out, const char* tag) {
    for (int i = 0; i < 4; i = i + 1) { pushByte(out, (unsigned char)tag[i]); }
}

// WAVE is little-endian, so the low byte goes first.
static void pushU32(DynArray<unsigned char>& out, unsigned int value) {
    pushByte(out, (unsigned char)(value & 0xFFu));
    pushByte(out, (unsigned char)((value >> 8) & 0xFFu));
    pushByte(out, (unsigned char)((value >> 16) & 0xFFu));
    pushByte(out, (unsigned char)((value >> 24) & 0xFFu));
}

static void pushU16(DynArray<unsigned char>& out, unsigned int value) {
    pushByte(out, (unsigned char)(value & 0xFFu));
    pushByte(out, (unsigned char)((value >> 8) & 0xFFu));
}

void AudioEngine::packWave(const DynArray<float>& frames, int rate,
                           DynArray<unsigned char>& wav) {
    const unsigned int channels = 1u;
    const unsigned int bits = 16u;
    unsigned int dataBytes = (unsigned int)frames.size() * (bits / 8u) * channels;

    wav.clear();
    wav.reserve((int)dataBytes + 64);

    pushTag(wav, "RIFF");
    pushU32(wav, 36u + dataBytes);
    pushTag(wav, "WAVE");

    pushTag(wav, "fmt ");
    pushU32(wav, 16u);                                   // PCM header length
    pushU16(wav, 1u);                                    // format 1 = uncompressed PCM
    pushU16(wav, channels);
    pushU32(wav, (unsigned int)rate);
    pushU32(wav, (unsigned int)rate * channels * bits / 8u);   // bytes per second
    pushU16(wav, channels * bits / 8u);                  // bytes per frame
    pushU16(wav, bits);

    pushTag(wav, "data");
    pushU32(wav, dataBytes);

    for (int i = 0; i < frames.size(); i = i + 1) {
        float value = frames.at(i);
        if (value > 1.0f) { value = 1.0f; }
        if (value < -1.0f) { value = -1.0f; }
        int sample = (int)(value * 32767.0f);
        pushU16(wav, (unsigned int)(sample & 0xFFFF));
    }
}

// ---------------------------------------------------------------------------------------

AudioEngine::AudioEngine()
    : ready(false), musicWanted(true), effectsWanted(true), musicBuffer(), musicVoice(0) {
    for (int i = 0; i < CUE_COUNT; i = i + 1) { cueVoice[i] = 0; }
}

AudioEngine::~AudioEngine() {
    // The voices must go before the buffers they read from.
    if (musicVoice != 0) { musicVoice->stop(); }
    delete musicVoice;
    musicVoice = 0;
    for (int i = 0; i < CUE_COUNT; i = i + 1) {
        if (cueVoice[i] != 0) { cueVoice[i]->stop(); }
        delete cueVoice[i];
        cueVoice[i] = 0;
    }
}

void AudioEngine::start() {
    if (ready) { return; }

    // The music is generated at a lower rate than the cues. A pad and a bass have nothing
    // above 11 kHz worth keeping, and halving the rate halves a buffer that is otherwise
    // the largest single allocation the program makes.
    const int musicRate = 22050;
    const int cueRate = 44100;

    {
        DynArray<float> frames;
        DynArray<unsigned char> wav;
        buildMusic(frames, musicRate);
        packWave(frames, musicRate, wav);
        if (wav.size() == 0) { return; }
        if (!musicBuffer.loadFromMemory(&wav.at(0), (std::size_t)wav.size())) { return; }
    }

    for (int i = 0; i < CUE_COUNT; i = i + 1) {
        DynArray<float> frames;
        DynArray<unsigned char> wav;
        buildCue(frames, cueRate, i);
        packWave(frames, cueRate, wav);
        if (wav.size() == 0) { return; }
        if (!cueBuffer[i].loadFromMemory(&wav.at(0), (std::size_t)wav.size())) { return; }
    }

    // A machine with no audio device throws here rather than returning a failure, and a
    // silent game is much better than one that will not start.
    try {
        musicVoice = new sf::Sound(musicBuffer);
        musicVoice->setLooping(true);
        musicVoice->setVolume(42.0f);
        for (int i = 0; i < CUE_COUNT; i = i + 1) {
            cueVoice[i] = new sf::Sound(cueBuffer[i]);
            cueVoice[i]->setVolume(70.0f);
        }
    } catch (...) {
        return;
    }

    ready = true;
    if (musicWanted) { musicVoice->play(); }
}

bool AudioEngine::writeMusicWav(const char* path) {
    DynArray<float> frames;
    DynArray<unsigned char> wav;
    buildMusic(frames, 22050);
    packWave(frames, 22050, wav);
    if (wav.size() == 0) { return false; }

    std::FILE* file = std::fopen(path, "wb");
    if (file == 0) { return false; }
    std::fwrite(&wav.at(0), 1, (std::size_t)wav.size(), file);
    std::fclose(file);
    return true;
}

void AudioEngine::cue(int which) {
    if (!ready || !effectsWanted) { return; }
    if (which < 0 || which >= CUE_COUNT) { return; }
    if (cueVoice[which] == 0) { return; }
    // Restart rather than overlap: these are interface clicks, and a player holding a key
    // down should hear a steady tick, not a pile-up.
    cueVoice[which]->stop();
    cueVoice[which]->play();
}

void AudioEngine::setMusicOn(bool on) {
    musicWanted = on;
    if (!ready || musicVoice == 0) { return; }
    if (on) { musicVoice->play(); } else { musicVoice->pause(); }
}

} // namespace vh
