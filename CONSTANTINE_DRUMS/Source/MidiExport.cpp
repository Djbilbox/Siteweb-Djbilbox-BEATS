#include "MidiExport.h"

namespace ar
{
juce::String MidiExport::fileName (int style, int pattern)
{
    const auto& lib = Library::get();
    const auto& s = lib.styles[(size_t) style];
    auto name = lib.kits[(size_t) s.kit].name + " - " + s.name + " - " + s.patterns[(size_t) pattern].name
                + " (" + juce::String ((int) std::lround (s.bpm)) + " BPM)";
    return juce::File::createLegalFileName (name.replace ("/", "-")) + ".mid";
}

juce::MidiFile MidiExport::make (int style, int pattern, float humanize, double tempo)
{
    const auto& lib = Library::get();
    const auto& s = lib.styles[(size_t) style];
    const auto& p = s.patterns[(size_t) pattern];
    const int ppq = lib.ppq;
    juce::MidiMessageSequence seq;
    auto name = juce::MidiMessage::textMetaEvent (3, s.name + " - " + p.name);
    seq.addEvent (name, 0);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::lround (60000000.0 / juce::jlimit (30.0, 300.0, tempo))), 0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (s.num, s.den), 0);
    juce::Random rng ((juce::int64) (style * 131 + pattern));
    for (const auto& n : p.notes)
    {
        int vel = n.velocity;
        double t = n.tick;
        if (humanize > 0.f)
        {
            vel = juce::jlimit (1, 127, vel + (int) std::lround ((rng.nextFloat() * 2.f - 1.f) * 14.f * humanize));
            t = juce::jmax (0.0, t + (rng.nextFloat() * 2.f - 1.f) * humanize * ppq * 0.03);
        }
        const int note = firstPadNote + n.pad;
        seq.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) vel), t);
        seq.addEvent (juce::MidiMessage::noteOff (10, note), t + ppq / 4.0 - 1);
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), p.lengthTicks);
    seq.updateMatchedPairs();
    juce::MidiFile f;
    f.setTicksPerQuarterNote (ppq);
    f.addTrack (seq);
    return f;
}

static bool writeFile (const juce::MidiFile& mf, const juce::File& file)
{
    file.deleteFile();
    juce::FileOutputStream out (file);
    if (! out.openedOk()) return false;
    return mf.writeTo (out, 1);
}

juce::File MidiExport::writeTemp (int style, int pattern, float humanize, double tempo)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("CONSTANTINE DRUMS MIDI");
    dir.createDirectory();
    auto file = dir.getChildFile (fileName (style, pattern));
    writeFile (make (style, pattern, humanize, tempo), file);
    return file;
}

int MidiExport::writeStyle (int style, const juce::File& folder, float humanize, double tempo)
{
    const auto& s = Library::get().styles[(size_t) style];
    auto dir = folder.getChildFile (juce::File::createLegalFileName (Library::get().kits[(size_t) s.kit].name + " - " + s.name.replace ("/", "-")));
    dir.createDirectory();
    int n = 0;
    for (int p = 0; p < (int) s.patterns.size(); ++p)
        n += writeFile (make (style, p, humanize, tempo), dir.getChildFile (fileName (style, p))) ? 1 : 0;
    return n;
}
} // namespace ar
