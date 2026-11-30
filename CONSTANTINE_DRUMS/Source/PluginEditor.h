#pragma once
#include "PluginProcessor.h"
#include "LookAndFeel.h"

class ConstantineDrumsEditor;

namespace ar::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

struct Knob : juce::Component
{
    Knob (const juce::String& label, int size = 46);
    void resized() override;
    void paint (juce::Graphics&) override;
    void attach (APVTS&, const juce::String& id);
    juce::Slider slider;
    juce::String label;
    int knobSize;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

// "KIT  Chaabi Kit  v" selector of the top bar
struct KitBox : juce::Component
{
    explicit KitBox (ConstantineDrumsProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onChange;
    ConstantineDrumsProcessor& proc;
};

struct TabBar : juce::Component
{
    TabBar() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::Rectangle<float> tabRect (int i) const;
    std::function<void (int)> onSelect;
    int current = 0;
    juce::StringArray names { "PLAYER", "KIT", "MIXER" };
};

struct Banner : juce::Component
{
    explicit Banner (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    ConstantineDrumsProcessor& proc;
};

struct StyleList : juce::Component, juce::ListBoxModel
{
    explicit StyleList (ConstantineDrumsProcessor& p);
    void refresh();
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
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
    juce::Rectangle<float> buttonRect (int i) const;
    int hit (juce::Point<float>) const;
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

struct Waveform : juce::Component
{
    explicit Waveform (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    ConstantineDrumsProcessor& proc;
    int pad = 0;
    float flash = 0.f;
};

// SOUND display: amplitude envelope (attack / decay) and the low-pass filter curve of the pad
struct EnvelopeView : juce::Component
{
    explicit EnvelopeView (ConstantineDrumsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    ConstantineDrumsProcessor& proc;
    int pad = 0;
};

// Piano keyboard: C-1..C0 choose the patterns, C1..D#2 play the pads
struct Keyboard : juce::Component
{
    explicit Keyboard (ConstantineDrumsProcessor& p) : proc (p) {}
    static constexpr int lo = 12, hi = 71;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { pressed = -1; repaint(); }
    void tick();
    int keyAt (juce::Point<float>) const;
    juce::Rectangle<float> keyRect (int note) const;
    static bool isBlack (int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }
    std::function<void (int)> onPad;
    ConstantineDrumsProcessor& proc;
    std::array<float, numPads> glow {};
    std::array<int, numPads> lastHits {};
    int pressed = -1;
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

// Whole interface at its design size (1200 x 760); the editor scales it.
class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView (ConstantineDrumsProcessor&);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int page);
    int getPage() const { return page; }
    void selectPad (int pad);

private:
    void timerCallback() override;
    void refreshAll();
    void refillPads();
    juce::Rectangle<int> section (int i) const;

    ConstantineDrumsProcessor& proc;
    ar::LookAndFeel lnf;
    int page = 0, pad = 0;

    ar::ui::KitBox kitBox { proc };
    ar::ui::TabBar tabs;
    ar::ui::Knob masterKnob { "MASTER", 34 };
    ar::ui::Banner banner { proc };
    ar::ui::Keyboard keys { proc };

    // player
    ar::ui::StyleList styles { proc };
    ar::ui::PatternBank bank { proc };
    ar::ui::Visualizer vis { proc };
    ar::ui::DragMidi drag { proc };
    ar::ui::TempoBox tempo { proc };
    juce::TextButton playBtn { "PLAY" }, syncDaw { "SYNC DAW" }, dawTempo { "DAW BPM" }, exportBtn { "EXPORT" };
    ar::ui::Knob swing { "SWING", 38 }, humanize { "HUMANIZE", 38 }, dynamicsP { "DYNAMICS", 38 };

    // kit
    juce::ComboBox padSelect;
    ar::ui::Waveform wave { proc };
    ar::ui::EnvelopeView env { proc };
    ar::ui::Knob vol { "VOLUME" }, pan { "PAN" }, tune { "TUNE" }, att { "ATTACK" }, dec { "DECAY" }, cut { "FILTER" }, rev { "REVERB" };
    juce::TextButton mute { "M" }, solo { "S" }, gate { "GATE" };
    juce::ComboBox output, choke;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteA, soloA, gateA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> outA, chokeA;
    ar::ui::Knob mVol { "VOLUME", 50 }, mDyn { "DYNAMICS", 50 }, rSize { "ROOM SIZE", 50 }, rDamp { "DAMPING", 50 },
        rLo { "LOW CUT", 50 }, rHi { "HIGH CUT", 50 };

    // mixer
    juce::OwnedArray<ar::ui::MixerStrip> mixer;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::Image logo;
    int shownKit = -1, shownStyle = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainView)
};

// Resizable editor (drag the corner): the interface keeps its proportions and is scaled as one picture.
class ConstantineDrumsEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr int baseW = 1200, baseH = 760;
    explicit ConstantineDrumsEditor (ConstantineDrumsProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (ar::col::bg0); }
    void showPage (int p) { view.showPage (p); }
    MainView& getView() { return view; }

private:
    ConstantineDrumsProcessor& proc;
    MainView view;
};
