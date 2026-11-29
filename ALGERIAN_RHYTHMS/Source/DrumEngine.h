#pragma once
#include "Library.h"
#include <array>
#include <atomic>

namespace ar
{
// Settings of one pad, read from the parameters once per block.
struct PadSettings
{
    float gain = 1.f;    // linear
    float pan = 0.f;     // -1..1
    float tune = 0.f;    // semitones
    float attack = 0.f;  // seconds
    float decay = 4.f;   // seconds (>= 4 = natural length)
    float cutoff = 20000.f;
    float reverb = 0.f;  // send 0..1
    int output = 0;      // 0..15
    bool mute = false, solo = false, gate = false;
    int choke = 0;       // 0 = none
};

struct EngineSettings
{
    std::array<PadSettings, numPads> pads;
    float masterGain = 1.f;
    float dynamics = 0.7f;  // how much velocity changes the level
    float revSize = 0.45f, revDamp = 0.5f, revLowCut = 200.f, revHighCut = 9000.f;
};

class DrumEngine
{
public:
    DrumEngine();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setKit (int kitIndex);
    int getKit() const { return kit; }

    // sample-accurate: call before render for the block, offset in samples inside the block
    void noteOn (int pad, int velocity, int offset, int lengthSamples = -1);
    void noteOff (int pad, int offset);
    void allNotesOff();

    // outputs: numOutputs stereo pairs (pointers may alias the main pair for disabled buses)
    void render (float* const* outL, float* const* outR, int numOutputs, int numSamples, const EngineSettings&);

    // UI feedback
    std::array<std::atomic<float>, numPads> padLevel {};
    std::array<std::atomic<int>, numPads> padHits {};

private:
    struct Event { int offset, pad, velocity, length; bool on; };
    struct Voice
    {
        bool active = false;
        int pad = 0;
        const juce::AudioBuffer<float>* sample = nullptr;
        double pos = 0, inc = 1;
        float gain = 1.f, env = 0.f, attackInc = 1.f, decayMul = 1.f, release = 1.f, releaseMul = 1.f;
        bool releasing = false;
        int gateLeft = -1;  // samples left before a gate release (-1 = none)
        int delay = 0;      // samples before it starts (inside the block)
        float lp1 = 0.f, lp2 = 0.f;
        uint32_t age = 0;
    };

    void startVoice (const Event&, const EngineSettings&);
    void renderVoice (Voice&, float* l, float* r, float* revL, float* revR, int start, int n, const EngineSettings&);

    double sr = 44100.0;
    int kit = 0;
    std::array<Voice, 96> voices;
    std::vector<Event> pending;
    std::array<std::array<int, 4>, numPads> rrCounter {};
    juce::Random rng { 1962 };
    uint32_t ageCounter = 0;
    juce::AudioBuffer<float> revBuf;
    juce::Reverb reverb;
    float revHpL = 0, revHpR = 0, revLpL = 0, revLpR = 0;
    std::array<float, numPads> peak {};
};
} // namespace ar
