#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace ar
{
namespace col
{
const juce::Colour bg0 { 0xff07090a }, bg1 { 0xff0d1110 }, panel { 0xff121816 }, panel2 { 0xff19211e }, line { 0xff25302b },
    green { 0xff23d27b }, greenDim { 0xff127a49 }, gold { 0xffd9b56c }, goldDim { 0xff8a7344 }, text { 0xffe9eeeb },
    textDim { 0xff87938d }, red { 0xffe2554f };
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
