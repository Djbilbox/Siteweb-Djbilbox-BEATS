#pragma once
#include "PluginProcessor.h"
#include "LookAndFeel.h"

class ConstantineDrumsEditor;

namespace ar::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

struct Knob : juce::Component
{
    Knob (const juce::String& label, int size = 56);
    void resized() override;
    void paint (juce::Graphics&) override;
    void attach (APVTS&, const juce::String& id);
    juce::Slider slider;
    juce::String label;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

struct KitList : juce::Component
{
    explicit KitList (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onChange;
    ConstantineDrumsProcessor& proc;
    int rowH = 54;
};

struct StyleList : juce::Component, juce::ListBoxModel
{
    explicit StyleList (ConstantineDrumsProcessor& p);
    void refresh();
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void paint (juce::Graphics&) override;
    void resized() override;
    ConstantineDrumsProcessor& proc;
    juce::ListBox list;
    std::vector<int> rows;
    int shownKit = -1;
};

struct PatternBank : juce::Component
{
    explicit PatternBank (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::Rectangle<int> buttonRect (int i) const;
    int hit (juce::Point<int>) const;
    ConstantineDrumsProcessor& proc;
    int blink = 0;
};

struct Visualizer : juce::Component
{
    explicit Visualizer (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    ConstantineDrumsProcessor& proc;
};

struct DragMidi : juce::Component
{
    explicit DragMidi (ConstantineDrumsProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    ConstantineDrumsProcessor& proc;
    bool dragging = false;
};

struct TempoBox : juce::Component
{
    explicit TempoBox (ConstantineDrumsProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { start = proc.ownTempo.load(); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    ConstantineDrumsProcessor& proc;
    double start = 100;
};

struct PadGrid : juce::Component
{
    PadGrid (ConstantineDrumsProcessor& p, int columns) : proc (p), cols (columns) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Rectangle<float> padRect (int i) const;
    std::function<void (int)> onSelect;
    ConstantineDrumsProcessor& proc;
    int cols, selected = 0;
    std::array<float, numPads> glow {};
    std::array<int, numPads> lastHits {};
    void tick();
};

// Piano keyboard at the bottom (like a hardware arranger): C-1..C0 choose the patterns, C1..D#2 play the pads.
struct Keyboard : juce::Component
{
    explicit Keyboard (ConstantineDrumsProcessor& p) : proc (p) {}
    static constexpr int lo = 12, hi = 52;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick (int blink);
    int keyAt (juce::Point<float>) const;
    juce::Rectangle<float> keyRect (int note) const;
    static bool isBlack (int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
    ConstantineDrumsProcessor& proc;
    std::array<float, numPads> glow {};
    std::array<int, numPads> lastHits {};
    int blinkCount = 0;
};

struct Waveform : juce::Component
{
    explicit Waveform (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    ConstantineDrumsProcessor& proc;
    int pad = 0;
};

struct PadPanel : juce::Component
{
    explicit PadPanel (ConstantineDrumsProcessor& p);
    void setPad (int pad);
    void paint (juce::Graphics&) override;
    void resized() override;
    ConstantineDrumsProcessor& proc;
    int pad = 0;
    Waveform wave;
    Knob vol { "VOLUME" }, pan { "PAN" }, tune { "TUNE" }, att { "ATTACK" }, dec { "DECAY" }, cut { "FILTER" }, rev { "REVERB" };
    juce::TextButton mute { "MUTE" }, solo { "SOLO" }, gate { "GATE" };
    juce::ComboBox output, choke;
    std::unique_ptr<APVTS::ButtonAttachment> muteA, soloA, gateA;
    std::unique_ptr<APVTS::ComboBoxAttachment> outA, chokeA;
    Knob rSize { "SIZE" }, rDamp { "DAMPING" }, rLo { "LOW CUT" }, rHi { "HIGH CUT" }, dynamics { "DYNAMICS" };
};

struct MixerStrip : juce::Component
{
    MixerStrip (ConstantineDrumsProcessor& p, int pad);
    void paint (juce::Graphics&) override;
    void resized() override;
    ConstantineDrumsProcessor& proc;
    int pad;
    juce::Slider fader, pan, send;
    juce::TextButton mute { "M" }, solo { "S" };
    juce::ComboBox output;
    std::unique_ptr<APVTS::SliderAttachment> faderA, panA, sendA;
    std::unique_ptr<APVTS::ButtonAttachment> muteA, soloA;
    std::unique_ptr<APVTS::ComboBoxAttachment> outA;
    float meter = 0.f;
};
} // namespace ar::ui

class ConstantineDrumsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ConstantineDrumsEditor (ConstantineDrumsProcessor&);
    ~ConstantineDrumsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int page);
    int getPage() const { return page; }

private:
    void timerCallback() override;
    void refreshAll();

    ConstantineDrumsProcessor& proc;
    ar::LookAndFeel lnf;
    int page = 0;
    static constexpr int headerH = 118;
    juce::TextButton tabPlayer { "PLAYER" }, tabKit { "KIT" }, tabMixer { "MIXER" };
    ar::ui::Knob masterKnob { "MASTER", 46 };

    // player page
    ar::ui::KitList kits { proc };
    ar::ui::StyleList styles { proc };
    ar::ui::PatternBank bank { proc };
    ar::ui::Visualizer vis { proc };
    ar::ui::DragMidi drag { proc };
    ar::ui::TempoBox tempo { proc };
    juce::TextButton playBtn { "PLAY" }, syncDaw { "SYNC DAW" }, dawTempo { "DAW TEMPO" }, exportBtn { "EXPORT STYLE" };
    ar::ui::Knob swing { "SWING", 50 }, humanize { "HUMANIZE", 50 }, dynamics { "DYNAMICS", 50 };
    ar::ui::Keyboard keys { proc };

    // kit page
    ar::ui::PadGrid pads { proc, 4 };
    ar::ui::PadPanel padPanel { proc };

    // mixer page
    juce::OwnedArray<ar::ui::MixerStrip> mixer;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::Image logo;
    int shownKit = -1, shownStyle = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ConstantineDrumsEditor)
};
