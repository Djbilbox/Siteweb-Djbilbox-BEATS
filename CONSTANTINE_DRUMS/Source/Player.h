#pragma once
#include "Library.h"
#include <atomic>
#include <functional>

namespace ar
{
// The arranger: plays the patterns of one style, follows the host or its own clock, switches pattern at the
// next bar like an arranger keyboard (fills and breaks return to the last main groove, intros lead into it,
// the ending stops the player).
class Player
{
public:
    struct HostInfo
    {
        bool hasPosition = false, playing = false;
        double ppq = 0, bpm = 120;
    };
    struct Options
    {
        bool followHostTransport = true;  // start/stop with the DAW
        bool followHostTempo = true;
        double tempo = 100;               // own tempo when not following the host
        float swing = 0.f;                // extra 16th swing 0..1
        float humanize = 0.f;             // 0..1
    };
    using Trigger = std::function<void (int pad, int velocity, int sampleOffset, int lengthSamples)>;

    void prepare (double sampleRate);
    void setStyle (int styleIndex);      // message thread or audio thread
    int getStyle() const { return style.load(); }

    // UI requests (thread safe)
    void selectPattern (int p);         // queued at the next bar when playing
    void play();
    void stop();
    void togglePlay() { if (isRunning()) stop(); else play(); }

    void process (int numSamples, const HostInfo&, const Options&, const Trigger&);

    // state for the UI
    bool isRunning() const { return running.load(); }
    int currentPattern() const { return current.load(); }
    int queuedPattern() const { return queued.load(); }
    double positionTicks() const { return posTicks.load(); } // inside the current pattern
    double currentTempo() const { return tempoNow.load(); }

private:
    void startPattern (int p, double ppqAtStart);
    void advanceTo (double ppqEnd, double ppqStart, int numSamples, double samplesPerQuarter, const Options&, const Trigger&);

    double sr = 44100;
    std::atomic<int> style { 0 }, current { mainA }, queued { -1 }, lastMain { mainA };
    std::atomic<bool> running { false }, wantPlay { false }, wantStop { false };
    std::atomic<double> posTicks { 0 }, tempoNow { 100 };
    int playingStyle = -1;
    double patStartPpq = 0;   // ppq where the current pattern started
    double clockPpq = 0;      // own clock
    bool hostWasPlaying = false, endedUnderHost = false;
    double lastHostEnd = -1;
    juce::Random rng { 7 };
};
} // namespace ar
