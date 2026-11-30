#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <map>

#if defined(_MSC_VER)
 #pragma comment (linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

const juce::StringArray ConstantineDrumsProcessor::outputNames = [] {
    juce::StringArray s;
    s.add ("Main");
    for (int i = 2; i <= numOutputs; ++i) s.add ("Out " + juce::String (i));
    return s;
}();
const juce::StringArray ConstantineDrumsProcessor::chokeNames { "Off", "1", "2", "3", "4", "5", "6", "7", "8" };

namespace
{
enum PadParam { pVol, pPan, pTune, pAtt, pDec, pCut, pRev, pOut, pMute, pSolo, pGate, pChoke };

struct RoleDefault { float vol, pan, rev; int choke; };
const std::map<juce::String, RoleDefault>& roleDefaults()
{
    static const std::map<juce::String, RoleDefault> m {
        { "dum", { 0.f, 0.f, 0.15f, 0 } },          { "tek", { -2.f, 0.05f, 0.15f, 0 } },
        { "ka", { -4.f, 0.05f, 0.15f, 0 } },         { "slap", { -3.f, 0.f, 0.15f, 0 } },
        { "pop", { -3.f, -0.05f, 0.15f, 0 } },       { "bendir", { -1.f, -0.25f, 0.2f, 0 } },
        { "bendir_tak", { -2.f, -0.25f, 0.2f, 0 } }, { "bendir_mute", { -3.f, -0.25f, 0.15f, 0 } },
        { "bendir_edge", { -5.f, -0.25f, 0.15f, 0 } }, { "tar", { -6.f, 0.35f, 0.2f, 2 } },
        { "tar_jingle", { -9.f, 0.35f, 0.15f, 0 } }, { "tar_roll", { -10.f, 0.35f, 0.2f, 2 } },
        { "claps", { -5.f, -0.1f, 0.3f, 0 } },       { "clap", { -6.f, 0.2f, 0.25f, 0 } },
        { "tbel", { 0.f, 0.f, 0.15f, 0 } },          { "tbel_tak", { -4.f, 0.1f, 0.15f, 0 } },
        { "karkabou", { -7.f, 0.3f, 0.15f, 3 } },    { "karkabou_closed", { -8.f, 0.3f, 0.1f, 3 } },
        { "guellal", { 0.f, -0.1f, 0.2f, 0 } },      { "guellal_tak", { -3.f, -0.1f, 0.2f, 0 } },
        { "tinde", { -1.f, 0.1f, 0.2f, 0 } },        { "kick", { -1.f, 0.f, 0.f, 0 } },
        { "kick808", { -2.f, 0.f, 0.f, 0 } },        { "snare", { -3.f, 0.f, 0.15f, 0 } },
        { "rim", { -6.f, 0.1f, 0.1f, 0 } },          { "trapclap", { -4.f, 0.f, 0.15f, 0 } },
        { "crash", { -10.f, -0.2f, 0.1f, 0 } },      { "hat", { -9.f, 0.2f, 0.05f, 1 } },
        { "openhat", { -10.f, 0.2f, 0.05f, 1 } },    { "shaker", { -12.f, -0.3f, 0.1f, 0 } },
        { "conga", { -4.f, -0.3f, 0.15f, 0 } },      { "conga_high", { -5.f, -0.4f, 0.15f, 0 } },
        { "conga_slap", { -5.f, -0.4f, 0.15f, 0 } }, { "wood", { -10.f, 0.4f, 0.15f, 0 } },
        { "zil", { -12.f, 0.45f, 0.25f, 0 } },
    };
    return m;
}
} // namespace

ConstantineDrumsProcessor::ConstantineDrumsProcessor()
    : AudioProcessor ([] {
          BusesProperties b;
          b = b.withOutput ("Main", juce::AudioChannelSet::stereo(), true);
          for (int i = 2; i <= numOutputs; ++i)
              b = b.withOutput ("Out " + juce::String (i), juce::AudioChannelSet::stereo(), false);
          return b;
      }()),
      apvts (*this, nullptr, "CONSTANTINE_DRUMS", createLayout())
{
    for (int p = 0; p < ar::numPads; ++p)
    {
        const char* ids[] = { "vol", "pan", "tune", "att", "dec", "cut", "rev", "out", "mute", "solo", "gate", "choke" };
        for (int k = 0; k < 12; ++k)
            padParams[(size_t) p].p[k] = apvts.getRawParameterValue (pid (p, ids[k]));
    }
    master = apvts.getRawParameterValue ("master");
    dyn = apvts.getRawParameterValue ("dynamics");
    revSize = apvts.getRawParameterValue ("rev_size");
    revDamp = apvts.getRawParameterValue ("rev_damp");
    revLo = apvts.getRawParameterValue ("rev_lowcut");
    revHi = apvts.getRawParameterValue ("rev_highcut");
    swing = apvts.getRawParameterValue ("swing");
    humanize = apvts.getRawParameterValue ("humanize");
    (void) ar::Library::get();
    setKit (0, true);
}

juce::AudioProcessorValueTreeState::ParameterLayout ConstantineDrumsProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < ar::numPads; ++p)
    {
        const String n = "Pad " + String (p + 1) + " ";
        auto grp = std::make_unique<AudioProcessorParameterGroup> ("pad" + String (p + 1), "Pad " + String (p + 1), "|");
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "vol"), 1 }, n + "Volume", NormalisableRange<float> (-60.f, 6.f, 0.1f, 2.5f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "pan"), 1 }, n + "Pan", NormalisableRange<float> (-1.f, 1.f, 0.01f), 0.f));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "tune"), 1 }, n + "Tune", NormalisableRange<float> (-12.f, 12.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("st")));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "att"), 1 }, n + "Attack", NormalisableRange<float> (0.f, 100.f, 0.1f, 0.5f), 0.f, AudioParameterFloatAttributes().withLabel ("ms")));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "dec"), 1 }, n + "Decay", NormalisableRange<float> (0.03f, 4.f, 0.001f, 0.4f), 4.f, AudioParameterFloatAttributes().withLabel ("s")));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "cut"), 1 }, n + "Filter", NormalisableRange<float> (200.f, 20000.f, 1.f, 0.3f), 20000.f, AudioParameterFloatAttributes().withLabel ("Hz")));
        grp->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (p, "rev"), 1 }, n + "Reverb", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.15f));
        grp->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (p, "out"), 1 }, n + "Output", outputNames, 0));
        grp->addChild (std::make_unique<AudioParameterBool> (ParameterID { pid (p, "mute"), 1 }, n + "Mute", false));
        grp->addChild (std::make_unique<AudioParameterBool> (ParameterID { pid (p, "solo"), 1 }, n + "Solo", false));
        grp->addChild (std::make_unique<AudioParameterBool> (ParameterID { pid (p, "gate"), 1 }, n + "Gate", false));
        grp->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (p, "choke"), 1 }, n + "Choke", chokeNames, 0));
        l.add (std::move (grp));
    }
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "master", 1 }, "Master", NormalisableRange<float> (-30.f, 6.f, 0.1f, 2.f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "dynamics", 1 }, "Dynamics", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.7f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rev_size", 1 }, "Reverb Size", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rev_damp", 1 }, "Reverb Damping", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rev_lowcut", 1 }, "Reverb Low Cut", NormalisableRange<float> (20.f, 2000.f, 1.f, 0.4f), 250.f, AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "rev_highcut", 1 }, "Reverb High Cut", NormalisableRange<float> (1000.f, 20000.f, 1.f, 0.4f), 8000.f, AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "humanize", 1 }, "Humanize", NormalisableRange<float> (0.f, 1.f, 0.01f), 0.25f));
    return l;
}

bool ConstantineDrumsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
    {
        const auto& set = layouts.outputBuses.getReference (i);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo())
            return false;
    }
    return layouts.inputBuses.isEmpty();
}

void ConstantineDrumsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sampleRate, juce::jmax (samplesPerBlock, 16));
    engine.setKit (kitIndex.load());
    player.prepare (sampleRate);
}

void ConstantineDrumsProcessor::readSettings()
{
    for (int p = 0; p < ar::numPads; ++p)
    {
        auto& s = settings.pads[(size_t) p];
        auto& pp = padParams[(size_t) p].p;
        s.gain = juce::Decibels::decibelsToGain (pp[pVol]->load(), -59.9f);
        s.pan = pp[pPan]->load();
        s.tune = pp[pTune]->load();
        s.attack = pp[pAtt]->load() * 0.001f;
        s.decay = pp[pDec]->load();
        s.cutoff = pp[pCut]->load();
        s.reverb = pp[pRev]->load();
        s.output = (int) pp[pOut]->load();
        s.mute = pp[pMute]->load() > 0.5f;
        s.solo = pp[pSolo]->load() > 0.5f;
        s.gate = pp[pGate]->load() > 0.5f;
        s.choke = (int) pp[pChoke]->load();
    }
    settings.masterGain = juce::Decibels::decibelsToGain (master->load()) * 0.8f;
    settings.dynamics = dyn->load();
    settings.revSize = revSize->load();
    settings.revDamp = revDamp->load();
    settings.revLowCut = revLo->load();
    settings.revHighCut = revHi->load();
}

void ConstantineDrumsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    readSettings();
    engine.setKit (kitIndex.load());

    // host position
    ar::Player::HostInfo host;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            host.playing = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) { host.ppq = *ppq; host.hasPosition = true; }
            if (auto bpm = pos->getBpm()) host.bpm = *bpm;
        }
    ar::Player::Options opt;
    opt.followHostTransport = followTransport.load();
    opt.followHostTempo = followTempo.load();
    opt.tempo = ownTempo.load();
    opt.swing = swing->load();
    opt.humanize = humanize->load();

    // incoming MIDI: pads C1..D#2, pattern keys C-1..C0 (C-1 Intro 1 ... C0 Ending)
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int note = m.getNoteNumber();
            if (note >= ar::firstPadNote && note < ar::firstPadNote + ar::numPads)
                engine.noteOn (note - ar::firstPadNote, m.getVelocity(), meta.samplePosition);
            else if (note >= ar::firstPatternNote && note < ar::firstPatternNote + ar::numPatterns)
                player.selectPattern (note - ar::firstPatternNote);
        }
        else if (m.isNoteOff())
        {
            const int note = m.getNoteNumber();
            if (note >= ar::firstPadNote && note < ar::firstPadNote + ar::numPads)
                engine.noteOff (note - ar::firstPadNote, meta.samplePosition);
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff();
    }
    midi.clear();

    int pad, vel;
    while (padQueue.pop (pad, vel))
        engine.noteOn (pad, vel, 0);

    player.process (n, host, opt, [this] (int p, int v, int off, int len) { engine.noteOn (p, v, off, len); });

    // outputs: disabled buses fall back to the main pair
    float* outL[numOutputs];
    float* outR[numOutputs];
    auto mainBus = getBusBuffer (buffer, false, 0);
    for (int i = 0; i < numOutputs; ++i)
    {
        outL[i] = mainBus.getWritePointer (0);
        outR[i] = mainBus.getWritePointer (1);
        if (i > 0 && i < getBusCount (false))
            if (auto* bus = getBus (false, i); bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() == 2)
            {
                auto b = getBusBuffer (buffer, false, i);
                outL[i] = b.getWritePointer (0);
                outR[i] = b.getWritePointer (1);
            }
    }
    engine.render (outL, outR, numOutputs, n, settings);

    // safety: soft clip the main pair only above 0 dBFS
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = mainBus.getWritePointer (ch);
        float pk = 0.f;
        for (int i = 0; i < n; ++i)
        {
            float x = d[i];
            if (std::abs (x) > 0.95f) x = std::copysign (0.95f + 0.05f * std::tanh ((std::abs (x) - 0.95f) / 0.05f), x);
            d[i] = x;
            pk = juce::jmax (pk, std::abs (x));
        }
        auto& lvl = ch == 0 ? outLevelL : outLevelR;
        lvl = juce::jmax (pk, lvl.load() * 0.85f);
    }
}

void ConstantineDrumsProcessor::setKit (int kit, bool applyDefaults)
{
    const auto& lib = ar::Library::get();
    kit = juce::jlimit (0, juce::jmax (0, (int) lib.kits.size() - 1), kit);
    const bool changed = kit != kitIndex.load();
    kitIndex = kit;
    if (applyDefaults)
        applyKitDefaults (kit);
    if (changed || applyDefaults)
    {
        const auto ss = lib.stylesOfKit (kit);
        if (! ss.empty() && lib.styles[(size_t) player.getStyle()].kit != kit)
        {
            player.setStyle (ss.front());
            ownTempo = lib.styles[(size_t) ss.front()].bpm;
        }
    }
}

void ConstantineDrumsProcessor::setStyle (int style)
{
    const auto& lib = ar::Library::get();
    if (style < 0 || style >= (int) lib.styles.size()) return;
    const int k = lib.styles[(size_t) style].kit;
    if (k != kitIndex.load())
    {
        kitIndex = k;
        applyKitDefaults (k);
    }
    player.setStyle (style);
    ownTempo = lib.styles[(size_t) style].bpm;
}

void ConstantineDrumsProcessor::applyKitDefaults (int kit)
{
    const auto& lib = ar::Library::get();
    if (kit < 0 || kit >= (int) lib.kits.size()) return;
    const auto& k = lib.kits[(size_t) kit];
    auto set = [this] (const juce::String& id, float value) {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
    };
    for (int p = 0; p < ar::numPads; ++p)
    {
        RoleDefault d { -60.f, 0.f, 0.f, 0 };
        if (p < (int) k.pads.size())
        {
            auto it = roleDefaults().find (k.pads[(size_t) p].role);
            if (it != roleDefaults().end()) d = it->second;
            else d = { -3.f, 0.f, 0.15f, 0 };
        }
        set (pid (p, "vol"), d.vol);
        set (pid (p, "pan"), d.pan);
        set (pid (p, "tune"), 0.f);
        set (pid (p, "att"), 0.f);
        set (pid (p, "dec"), 4.f);
        set (pid (p, "cut"), 20000.f);
        set (pid (p, "rev"), d.rev);
        set (pid (p, "choke"), (float) d.choke);
        set (pid (p, "mute"), 0.f);
        set (pid (p, "solo"), 0.f);
        set (pid (p, "gate"), 0.f);
    }
}

juce::String ConstantineDrumsProcessor::padName (int pad) const
{
    const auto& lib = ar::Library::get();
    const auto& k = lib.kits[(size_t) kitIndex.load()];
    return pad < (int) k.pads.size() ? k.pads[(size_t) pad].name : juce::String();
}

int ConstantineDrumsProcessor::padCount() const
{
    return (int) ar::Library::get().kits[(size_t) kitIndex.load()].pads.size();
}

void ConstantineDrumsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("kit", kitIndex.load(), nullptr);
    state.setProperty ("style", player.getStyle(), nullptr);
    state.setProperty ("pattern", player.currentPattern(), nullptr);
    state.setProperty ("followTransport", followTransport.load(), nullptr);
    state.setProperty ("followTempo", followTempo.load(), nullptr);
    state.setProperty ("tempo", ownTempo.load(), nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void ConstantineDrumsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.isValid() || ! state.hasType (apvts.state.getType())) return;
        apvts.replaceState (state);
        const auto& lib = ar::Library::get();
        kitIndex = juce::jlimit (0, (int) lib.kits.size() - 1, (int) state.getProperty ("kit", 0));
        player.setStyle ((int) state.getProperty ("style", 0));
        player.selectPattern ((int) state.getProperty ("pattern", ar::mainA));
        followTransport = (bool) state.getProperty ("followTransport", true);
        followTempo = (bool) state.getProperty ("followTempo", true);
        ownTempo = (double) state.getProperty ("tempo", 100.0);
        editorWidth = (int) state.getProperty ("editorWidth", 940);
    }
}

juce::AudioProcessorEditor* ConstantineDrumsProcessor::createEditor()
{
    return new ConstantineDrumsEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ConstantineDrumsProcessor();
}
