#include "LookAndFeel.h"
#include "ArData.h"

namespace ar
{
const Fonts& Fonts::get()
{
    static Fonts f;
    return f;
}

Fonts::Fonts()
{
    cinzelBold = juce::Typeface::createSystemTypefaceFor (ArData::CinzelBold_ttf, ArData::CinzelBold_ttfSize);
    cinzel = juce::Typeface::createSystemTypefaceFor (ArData::CinzelRegular_ttf, ArData::CinzelRegular_ttfSize);
    interBold = juce::Typeface::createSystemTypefaceFor (ArData::InterBold_ttf, ArData::InterBold_ttfSize);
    inter = juce::Typeface::createSystemTypefaceFor (ArData::InterRegular_ttf, ArData::InterRegular_ttfSize);
}

const Skin& Skin::get()
{
    static Skin s;
    return s;
}

Skin::Skin()
{
    const void* data[] = { ArData::banner_0_jpg, ArData::banner_1_jpg, ArData::banner_2_jpg, ArData::banner_3_jpg,
                           ArData::banner_4_jpg, ArData::banner_5_jpg, ArData::banner_6_jpg, ArData::banner_7_jpg };
    const int size[] = { ArData::banner_0_jpgSize, ArData::banner_1_jpgSize, ArData::banner_2_jpgSize, ArData::banner_3_jpgSize,
                         ArData::banner_4_jpgSize, ArData::banner_5_jpgSize, ArData::banner_6_jpgSize, ArData::banner_7_jpgSize };
    for (int i = 0; i < 8; ++i)
        banner[i] = juce::ImageCache::getFromMemory (data[i], size[i]);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg0);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::green.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::gold);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::textDim);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::bg0);
    setColour (juce::ScrollBar::thumbColourId, col::line);
    setColour (juce::BubbleComponent::backgroundColourId, col::panel2);
    setColour (juce::BubbleComponent::outlineColourId, col::line);
    setColour (juce::TooltipWindow::textColourId, col::text);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float size = (float) juce::jmin (w, h) - 4.f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;

    // thin track and value arc
    juce::Path track;
    track.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0, a0, a1, true);
    g.setColour (col::line.brighter (0.15f));
    g.strokePath (track, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path arc;
    const float from = bipolar ? (a0 + a1) * 0.5f : a0;
    arc.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
    g.setColour (s.isEnabled() ? col::green : col::textDim);
    g.strokePath (arc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // body: soft machined cap
    const float br = r * 0.66f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - br, c.y - br + 2.f, br * 2.f, br * 2.f);
    juce::ColourGradient body (col::knob.brighter (0.25f), c.x, c.y - br, col::knob.darker (0.5f), c.x, c.y + br, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawEllipse (c.x - br + 0.5f, c.y - br + 0.5f, br * 2.f - 1.f, br * 2.f - 1.f, 1.f);

    // pointer
    const juce::Point<float> p1 (c.x + std::sin (ang) * br * 0.3f, c.y - std::cos (ang) * br * 0.3f);
    const juce::Point<float> p2 (c.x + std::sin (ang) * br * 0.82f, c.y - std::cos (ang) * br * 0.82f);
    g.setColour (col::text);
    g.drawLine ({ p1, p2 }, 2.f);
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                    juce::Slider::SliderStyle style, juce::Slider&)
{
    if (style == juce::Slider::LinearVertical)
    {
        const float cx = x + w * 0.5f;
        g.setColour (col::bg0);
        g.fillRoundedRectangle (cx - 2.5f, (float) y, 5.f, (float) h, 2.5f);
        g.setColour (col::green.withAlpha (0.8f));
        g.fillRoundedRectangle (cx - 2.f, pos, 4.f, (float) (y + h) - pos, 2.f);
        const juce::Rectangle<float> cap (cx - 12.f, pos - 6.f, 24.f, 12.f);
        juce::ColourGradient gr (col::knob.brighter (0.35f), cap.getX(), cap.getY(), col::knob.darker (0.3f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (cap, 3.f);
        g.setColour (col::text.withAlpha (0.8f));
        g.fillRect (cap.getX() + 5.f, cap.getCentreY() - 0.5f, cap.getWidth() - 10.f, 1.f);
        return;
    }
    g.setColour (col::bg0);
    g.fillRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 4.f);
    g.setColour (col::green.withAlpha (0.6f));
    g.fillRoundedRectangle ((float) x, (float) y, juce::jmax (0.f, pos - x), (float) h, 4.f);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto accent = b.getProperties().contains ("copper") ? col::copper : col::green;
    if (on)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (r, 7.f);
    }
    else
    {
        g.setColour (over ? col::panel2.brighter (0.08f) : col::panel2);
        g.fillRoundedRectangle (r, 7.f);
        g.setColour (col::line.brighter (0.1f));
        g.drawRoundedRectangle (r, 7.f, 1.f);
    }
    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 7.f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? col::bg0 : (b.isEnabled() ? col::text : col::textDim));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 1), juce::Justification::centred, 1, 0.8f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return Fonts::get().bold (juce::jlimit (10.f, 13.f, h * 0.36f));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panel2);
    g.fillRoundedRectangle (r, 7.f);
    g.setColour (col::line.brighter (0.1f));
    g.drawRoundedRectangle (r, 7.f, 1.f);
    juce::Path chev;
    const float ax = w - 14.f, ay = h * 0.5f;
    chev.startNewSubPath (ax - 4.f, ay - 2.f);
    chev.lineTo (ax, ay + 2.f);
    chev.lineTo (ax + 4.f, ay - 2.f);
    g.setColour (col::textDim);
    g.strokePath (chev, juce::PathStrokeType (1.5f));
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& b) { return Fonts::get().bold (b.getWidth() < 80 ? 10.5f : 12.5f); }

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setMinimumHorizontalScale (0.7f);
}

juce::Font LookAndFeel::getPopupMenuFont() { return Fonts::get().body (14.f); }

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::panel2);
    g.setColour (col::line.brighter (0.2f));
    g.drawRect (0, 0, w, h);
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Fonts::get().body (11.f));
    l->setColour (juce::Label::textColourId, col::textDim);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
}

void LookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                                 int thumbSize, bool over, bool)
{
    auto thumb = vertical ? juce::Rectangle<int> (x + w / 2 - 2, thumbStart, 4, thumbSize)
                          : juce::Rectangle<int> (thumbStart, y + h / 2 - 2, thumbSize, 4);
    g.setColour (over ? col::green.withAlpha (0.7f) : col::line.brighter (0.4f));
    g.fillRoundedRectangle (thumb.toFloat(), 2.f);
}
} // namespace ar
