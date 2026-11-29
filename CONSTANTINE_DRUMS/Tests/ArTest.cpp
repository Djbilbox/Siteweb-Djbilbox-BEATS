// CONSTANTINE DRUMS - offline test tool
//   ArTest                         checks the library and plays every style through the real processor
//   ArTest --demo <dir> [style]    renders arrangement demos (intro, mains, fills, ending) as WAV
//   ArTest --ui <dir>              captures the three pages of the interface as PNG
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MidiExport.h"
#include <cstdio>

namespace
{
int failures = 0;
void check (bool ok, const juce::String& what)
{
    if (! ok) { std::printf ("  [FAIL] %s\n", what.toRawUTF8()); ++failures; }
}

struct Stats { bool finite = true; float peak = 0; double rms = 0; };

// plays an arrangement: list of (pattern, bars); returns the stereo render
juce::AudioBuffer<float> arrange (ConstantineDrumsProcessor& p, int style, const std::vector<std::pair<int, int>>& song, double sr, int block)
{
    const auto& lib = ar::Library::get();
    const auto& st = lib.styles[(size_t) style];
    p.setStyle (style);
    p.followTransport = false;
    p.followTempo = false;
    p.ownTempo = st.bpm;
    p.setPlayConfigDetails (0, 2, sr, block);
    p.prepareToPlay (sr, block);
    const double barSec = st.barQuarters() * 60.0 / st.bpm;
    double total = 1.5;
    for (auto& s : song)
    {
        const double lenQ = st.patterns[(size_t) s.first].lengthTicks / (double) lib.ppq;
        total += s.second > 0 ? s.second * barSec : lenQ * 60.0 / st.bpm;
    }
    const int n = (int) (total * sr);
    juce::AudioBuffer<float> out (2, n);
    out.clear();
    juce::AudioBuffer<float> buf (2 * ConstantineDrumsProcessor::numOutputs, block);
    juce::MidiBuffer midi;
    p.selectPattern (song.front().first);
    p.player.play();
    size_t idx = 0;
    double inItem = 0;
    int lastPat = song.front().first;
    for (int pos = 0; pos < n; pos += block)
    {
        const int len = juce::jmin (block, n - pos);
        juce::AudioBuffer<float> b (buf.getArrayOfWritePointers(), 2, len);
        midi.clear();
        p.processBlock (b, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, b, ch, 0, len);
        const int cur = p.player.currentPattern();
        if (cur != lastPat) { lastPat = cur; inItem = 0; }
        inItem += len / sr;
        // move to the next item: mains after their bars, other patterns run out by themselves
        if (idx + 1 < song.size() && p.player.queuedPattern() < 0 && cur == song[idx].first)
        {
            const bool timed = song[idx].second > 0;
            if (timed && inItem >= (song[idx].second - 0.5) * barSec) { ++idx; p.selectPattern (song[idx].first); }
            else if (! timed && inItem > 0.05) { ++idx; p.selectPattern (song[idx].first); }
        }
    }
    return out;
}

Stats measure (const juce::AudioBuffer<float>& b)
{
    Stats s; double sq = 0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float x = b.getSample (ch, i);
            if (! std::isfinite (x)) s.finite = false;
            s.peak = juce::jmax (s.peak, std::abs (x));
            sq += (double) x * x;
        }
    s.rms = std::sqrt (sq / juce::jmax (1, b.getNumSamples() * b.getNumChannels()));
    return s;
}

void writeWav (const juce::AudioBuffer<float>& b, const juce::File& f, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

const std::vector<std::pair<int, int>> demoSong {
    { ar::intro1, 0 }, { ar::mainA, 4 }, { ar::fill1, 0 }, { ar::mainB, 4 }, { ar::fill2, 0 }, { ar::mainC, 4 },
    { ar::fill3, 0 }, { ar::mainD, 4 }, { ar::breakSlot, 0 }, { ar::mainC, 2 }, { ar::fill4, 0 }, { ar::ending, 0 } };
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (argv[i]);
    const auto& lib = ar::Library::get();

    if (args[0] == "--skin")
    {
        const auto& sk = ar::Skin::get();
        for (auto* im : { &sk.header, &sk.engrave, &sk.texture, &sk.knob, &sk.pad })
            std::printf ("%d x %d  centre %08x\n", im->getWidth(), im->getHeight(), (unsigned) im->getPixelAt (im->getWidth() / 2, im->getHeight() / 2).getARGB());
        juce::Image out (juce::Image::ARGB, 1200, 842, true);
        {
            juce::Graphics g (out);
            g.fillAll (juce::Colours::black);
            g.drawImage (sk.texture, out.getBounds().toFloat(), juce::RectanglePlacement::fillDestination);
        }
        std::printf ("drawn texture pixel (8,400) %08x\n", (unsigned) out.getPixelAt (8, 400).getARGB());
        return 0;
    }

    if (args[0] == "--ui")
    {
        juce::File dir (args[1]);
        dir.createDirectory();
        ConstantineDrumsProcessor p;
        p.setStyle (args.size() > 2 ? args[2].getIntValue() : 0);
        p.selectPattern (ar::mainC);
        std::unique_ptr<ConstantineDrumsEditor> ed (dynamic_cast<ConstantineDrumsEditor*> (p.createEditor()));
        for (int page = 0; page < 3; ++page)
        {
            ed->showPage (page);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::PNGImageFormat png;
            auto f = dir.getChildFile ("page" + juce::String (page) + ".png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            png.writeImageToStream (img, os);
        }
        std::printf ("UI captured in %s\n", dir.getFullPathName().toRawUTF8());
        return 0;
    }

    if (args[0] == "--demo")
    {
        juce::File dir (args[1]);
        dir.createDirectory();
        ConstantineDrumsProcessor p;
        for (int s = 0; s < (int) lib.styles.size(); ++s)
        {
            if (args.size() > 2 && s != args[2].getIntValue()) continue;
            auto b = arrange (p, s, demoSong, 44100.0, 512);
            const auto st = measure (b);
            const auto& S = lib.styles[(size_t) s];
            auto name = juce::String (s).paddedLeft ('0', 3) + " " + lib.kits[(size_t) S.kit].name + " - " + S.name.replace ("/", "-");
            writeWav (b, dir.getChildFile (juce::File::createLegalFileName (name) + ".wav"), 44100.0);
            std::printf ("%-40s peak %6.1f dB  rms %6.1f dB\n", name.toRawUTF8(), juce::Decibels::gainToDecibels (st.peak), juce::Decibels::gainToDecibels ((float) st.rms));
        }
        return 0;
    }

    // ---- library checks
    std::printf ("Library: %d sounds, %d kits, %d styles, %d patterns\n", (int) lib.sounds.size(), (int) lib.kits.size(),
                 (int) lib.styles.size(), lib.totalPatterns());
    check (lib.sounds.size() >= 30, "sound library loaded");
    for (auto& s : lib.sounds)
    {
        check (! s.layers.empty(), "sound " + s.name + " has samples");
        for (auto& l : s.layers)
            for (auto& b : l) check (b.getNumSamples() > 1000, "sample of " + s.name + " not empty");
    }
    check (lib.kits.size() == 8, "8 kits");
    for (auto& k : lib.kits)
    {
        check (k.pads.size() <= 16 && k.pads.size() >= 12, k.name + " has 12-16 pads");
        for (auto& p : k.pads) check (p.sound >= 0, k.name + " / " + p.name + " has a sound");
    }
    check (lib.styles.size() >= 100, "100+ styles");
    for (auto& s : lib.styles)
    {
        check (s.patterns.size() == 13, s.name + " has 13 patterns");
        for (auto& p : s.patterns)
        {
            check (! p.notes.empty(), s.name + " / " + p.name + " has notes");
            for (auto& n : p.notes)
                check (n.pad >= 0 && n.pad < (int) lib.kits[(size_t) s.kit].pads.size() && n.tick >= 0 && n.tick < p.lengthTicks
                           && n.velocity > 0 && n.velocity < 128,
                       s.name + " / " + p.name + " note in range");
        }
    }

    // ---- every style through the processor (short arrangement), several sample rates / block sizes
    ConstantineDrumsProcessor p;
    const std::vector<std::pair<int, int>> shortSong { { ar::intro1, 0 }, { ar::mainA, 2 }, { ar::fill2, 0 }, { ar::mainD, 2 }, { ar::ending, 0 } };
    float worstPeak = 0; double loud = 0, quiet = 1e9; juce::String loudN, quietN;
    for (int s = 0; s < (int) lib.styles.size(); ++s)
    {
        const double sr = s % 3 == 0 ? 48000.0 : s % 3 == 1 ? 44100.0 : 96000.0;
        const int block = s % 4 == 0 ? 64 : s % 4 == 1 ? 512 : s % 4 == 2 ? 1024 : 333;
        auto b = arrange (p, s, shortSong, sr, block);
        const auto st = measure (b);
        check (st.finite, lib.styles[(size_t) s].name + ": finite output");
        check (st.rms > 0.003, lib.styles[(size_t) s].name + ": not silent");
        check (st.peak < 1.0f, lib.styles[(size_t) s].name + ": no clipping");
        worstPeak = juce::jmax (worstPeak, st.peak);
        if (st.rms > loud) { loud = st.rms; loudN = lib.styles[(size_t) s].name; }
        if (st.rms < quiet) { quiet = st.rms; quietN = lib.styles[(size_t) s].name; }
    }
    std::printf ("Styles rendered: worst peak %.1f dBFS, loudest %s %.1f dB rms, quietest %s %.1f dB rms\n",
                 juce::Decibels::gainToDecibels (worstPeak), loudN.toRawUTF8(), juce::Decibels::gainToDecibels ((float) loud),
                 quietN.toRawUTF8(), juce::Decibels::gainToDecibels ((float) quiet));

    // ---- the ending stops the player
    {
        auto b = arrange (p, 0, { { ar::mainA, 1 }, { ar::ending, 0 } }, 44100.0, 256);
        check (! p.player.isRunning(), "ending stops the player");
    }
    // ---- MIDI export
    {
        auto f = ar::MidiExport::writeTemp (0, ar::mainA, 0.f, 108.0);
        juce::FileInputStream in (f);
        juce::MidiFile mf;
        check (in.openedOk() && mf.readFrom (in), "MIDI file written and readable");
        int notes = 0;
        if (mf.getNumTracks() > 0)
            for (auto* e : *mf.getTrack (0)) notes += e->message.isNoteOn() ? 1 : 0;
        check (notes == (int) lib.styles[0].patterns[ar::mainA].notes.size(), "MIDI file has every note");
    }
    // ---- state save / restore
    {
        p.setStyle (40);
        p.apvts.getParameter ("p3_vol")->setValueNotifyingHost (0.3f);
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        ConstantineDrumsProcessor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        check (q.getStyle() == 40 && q.getKit() == lib.styles[40].kit, "state restores style and kit");
        check (std::abs (q.apvts.getParameter ("p3_vol")->getValue() - 0.3f) < 0.01f, "state restores pad volume");
    }
    // ---- multi-output: a pad routed to output 3 leaves the main pair
    {
        ConstantineDrumsProcessor m;
        auto layout = m.getBusesLayout();
        for (int i = 1; i < layout.outputBuses.size(); ++i) layout.outputBuses.getReference (i) = juce::AudioChannelSet::stereo();
        check (m.setBusesLayout (layout), "16 stereo outputs accepted");
        m.setStyle (0);
        for (int pad = 0; pad < 16; ++pad)
            m.apvts.getParameter (ConstantineDrumsProcessor::pid (pad, "out"))->setValueNotifyingHost (pad == 0 ? 2.f / 15.f : 0.f);
        for (int pad = 0; pad < 16; ++pad)
            m.apvts.getParameter (ConstantineDrumsProcessor::pid (pad, "rev"))->setValueNotifyingHost (0.f);
        m.prepareToPlay (44100, 512);
        juce::AudioBuffer<float> buf (32, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 120), 0);
        float main = 0, out3 = 0;
        for (int k = 0; k < 20; ++k)
        {
            m.processBlock (buf, midi);
            midi.clear();
            main = juce::jmax (main, buf.getMagnitude (0, 0, 512), buf.getMagnitude (1, 0, 512));
            out3 = juce::jmax (out3, buf.getMagnitude (4, 0, 512), buf.getMagnitude (5, 0, 512));
        }
        check (out3 > 0.01f && main < 0.001f, "pad 1 on output 3 (main " + juce::String (main) + ", out3 " + juce::String (out3) + ")");
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
