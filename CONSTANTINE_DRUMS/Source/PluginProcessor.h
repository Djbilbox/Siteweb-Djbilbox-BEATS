#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DrumEngine.h"
#include "Player.h"

class ConstantineDrumsProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numOutputs = ar::numPads; // 16 stereo outputs (main + 15 aux)
    static const juce::StringArray outputNames;
    static const juce::StringArray chokeNames;

    ConstantineDrumsProcessor();
    ~ConstantineDrumsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "CONSTANTINE DRUMS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- controller API (message thread)
    int getKit() const { return kitIndex.load(); }
    void setKit (int kit, bool applyDefaults = true);   // also selects the first style of the kit
    int getStyle() const { return player.getStyle(); }
    void setStyle (int style);
    void selectPattern (int p) { player.selectPattern (p); }
    void auditionPad (int pad, int velocity) { padQueue.push (pad, velocity); }
    void applyKitDefaults (int kit);
    juce::String padName (int pad) const;
    int padCount() const;

    ar::Player player;
    ar::DrumEngine engine;
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<bool> followTransport { true }, followTempo { true };
    std::atomic<double> ownTempo { 100.0 };
    std::atomic<int> editorWidth { 940 }; // the interface opens at 78 % and can be resized
    std::atomic<float> outLevelL { 0.f }, outLevelR { 0.f };

    static juce::String pid (int pad, const char* what) { return "p" + juce::String (pad + 1) + "_" + what; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void readSettings();

    struct PadQueue
    {
        std::array<std::atomic<int>, 64> slots {};
        std::atomic<int> w { 0 }, r { 0 };
        void push (int pad, int vel) { const int i = w.load(); slots[(size_t) (i & 63)] = pad * 256 + vel; w = i + 1; }
        bool pop (int& pad, int& vel)
        {
            const int i = r.load();
            if (i == w.load()) return false;
            const int v = slots[(size_t) (i & 63)].load(); pad = v / 256; vel = v % 256; r = i + 1; return true;
        }
    } padQueue;

    std::atomic<int> kitIndex { 0 };
    ar::EngineSettings settings;
    struct PadParams { std::atomic<float>* p[12] {}; };
    std::array<PadParams, ar::numPads> padParams;
    std::atomic<float>* master = nullptr, *dyn = nullptr, *revSize = nullptr, *revDamp = nullptr, *revLo = nullptr,
                      *revHi = nullptr, *swing = nullptr, *humanize = nullptr;
    std::vector<int> noteOffAt; // pending pattern note lengths are handled by the engine (gate)
    double sr = 44100;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConstantineDrumsProcessor)
};
