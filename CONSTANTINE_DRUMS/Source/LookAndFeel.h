#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ar
{
// CONSTANTINE DRUMS palette: charcoal panels, warm gold accent, copper for the arranger
namespace col
{
const juce::Colour bg0 { 0xff0b0c0e }, bg1 { 0xff0f1012 }, panel { 0xff16181b }, panel2 { 0xff1e2125 }, line { 0xff272a2f },
    green { 0xffd6a85c }, greenDim { 0xff7d6236 }, gold { 0xffe8c88e }, goldDim { 0xff9b7b48 }, text { 0xffe8e6e1 },
    textDim { 0xff8b9096 }, red { 0xffe2554f }, copper { 0xffc57b4d }, knob { 0xff23262a };
}

struct Fonts
{
    static const Fonts& get();
    juce::Typeface::Ptr cinzelBold, cinzel, interBold, inter;
    juce::Font title (float h) const { return juce::Font (juce::FontOptions (cinzelBold).withHeight (h)); }
    juce::Font serif (float h) const { return juce::Font (juce::FontOptions (cinzel).withHeight (h)); }
    juce::Font bold (float h) const { return juce::Font (juce::FontOptions (interBold).withHeight (h)); }
    juce::Font body (float h) const { return juce::Font (juce::FontOptions (inter).withHeight (h)); }
    juce::Font spaced (float h, float kern = 0.18f) const { return bold (h).withExtraKerningFactor (kern); }
private:
    Fonts();
};

// Meta AI pictures (tools/make_skin.py): Constantine bridge banner and the chrome HUMPIRE PLUGINS logo
struct Skin
{
    static const Skin& get();
    juce::Image banner, logo;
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
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};
} // namespace ar
