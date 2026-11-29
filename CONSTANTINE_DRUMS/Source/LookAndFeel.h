#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ar
{
namespace col
{
// CONSTANTINE DRUMS: black lacquer, engraved brass and copper (accent = "green" name kept for the brass accent)
const juce::Colour bg0 { 0xff050505 }, bg1 { 0xff0c0a08 }, panel { 0xff13100d }, panel2 { 0xff1d1813 }, line { 0xff3b3024 },
    green { 0xffe5bd6e }, greenDim { 0xff8d6a3a }, gold { 0xfff4e0b2 }, goldDim { 0xff9b7a46 }, text { 0xfff2ede4 },
    textDim { 0xffa39886 }, red { 0xffe2554f }, copper { 0xffc97a50 };
}

struct Fonts
{
    static const Fonts& get();
    juce::Typeface::Ptr cinzelBold, cinzel, interBold, inter;
    juce::Font title (float h) const { return juce::Font (juce::FontOptions (cinzelBold).withHeight (h)); }
    juce::Font serif (float h) const { return juce::Font (juce::FontOptions (cinzel).withHeight (h)); }
    juce::Font bold (float h) const { return juce::Font (juce::FontOptions (interBold).withHeight (h)); }
    juce::Font body (float h) const { return juce::Font (juce::FontOptions (inter).withHeight (h)); }
private:
    Fonts();
};

// Meta AI pictures of the skin (tools/make_skin.py)
struct Skin
{
    static const Skin& get();
    juce::Image header, engrave, texture, knob, pad;
private:
    Skin();
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                        int thumbSize, bool over, bool down) override;
};
} // namespace ar
