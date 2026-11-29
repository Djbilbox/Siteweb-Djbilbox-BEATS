#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>

namespace ar
{
constexpr int numPads = 16;
constexpr int firstPadNote = 36;     // C1 .. D#2 play the 16 pads
constexpr int firstPatternNote = 12; // C-1 .. C0 choose the 13 patterns (Intro 1 .. Ending)
constexpr int numPatterns = 13;
constexpr double libraryRate = 44100.0;

// One recorded sound: velocity layers (soft -> loud) of round robins, mono 44.1 kHz.
struct Sound
{
    juce::String name;
    std::vector<std::vector<juce::AudioBuffer<float>>> layers;
};

struct PadDef
{
    juce::String role, name;
    int sound = -1; // index in Library::sounds
};

struct Kit
{
    juce::String name, description;
    std::vector<PadDef> pads; // up to 16
};

struct Note
{
    int tick, pad, velocity;
};

struct Pattern
{
    juce::String name;
    int lengthTicks = 0;
    std::vector<Note> notes; // sorted by tick
};

struct Style
{
    int kit = 0;
    juce::String name;
    double bpm = 100.0;
    int num = 4, den = 4;
    std::vector<Pattern> patterns; // 13: Intro 1-3, Main A-D, Fill 1-4, Break, Ending

    double barQuarters() const { return num * 4.0 / den; }
};

enum PatternSlot { intro1, intro2, intro3, mainA, mainB, mainC, mainD, fill1, fill2, fill3, fill4, breakSlot, ending };
inline bool isMain (int p) { return p >= mainA && p <= mainD; }
inline bool isIntro (int p) { return p >= intro1 && p <= intro3; }
inline bool isFill (int p) { return p >= fill1 && p <= breakSlot; }

// Everything is embedded in the plug-in binary and loaded once (shared by all instances).
class Library
{
public:
    static const Library& get();

    int ppq = 96;
    std::vector<Sound> sounds;
    std::vector<Kit> kits;
    std::vector<Style> styles;

    std::vector<int> stylesOfKit (int kit) const;
    int totalPatterns() const;

private:
    Library();
    void loadSounds();
    void loadStyles();
};
} // namespace ar
