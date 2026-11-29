#pragma once
#include "Library.h"

namespace ar
{
// Writes patterns as standard MIDI files (pads on notes C1.. = 36.., 1/16 notes, tempo and meter of the style).
struct MidiExport
{
    static juce::MidiFile make (int style, int pattern, float humanize, double tempo);
    static juce::File writeTemp (int style, int pattern, float humanize, double tempo);   // for drag and drop
    static int writeStyle (int style, const juce::File& folder, float humanize, double tempo); // 13 files
    static juce::String fileName (int style, int pattern);
};
} // namespace ar
