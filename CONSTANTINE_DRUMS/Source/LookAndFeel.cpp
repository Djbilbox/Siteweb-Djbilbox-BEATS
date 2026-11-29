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
    header = juce::ImageCache::getFromMemory (ArData::skin_header_jpg, ArData::skin_header_jpgSize);
    engrave = juce::ImageCache::getFromMemory (ArData::skin_engrave_jpg, ArData::skin_engrave_jpgSize);
    texture = juce::ImageCache::getFromMemory (ArData::skin_texture_jpg, ArData::skin_texture_jpgSize);
    knob = juce::ImageCache::getFromMemory (ArData::skin_knob_png, ArData::skin_knob_pngSize);
    pad = juce::ImageCache::getFromMemory (ArData::skin_pad_png, ArData::skin_pad_pngSize);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, col::bg0);
    setColour (juce::PopupMenu::backgroundColourId, col::panel2);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::greenDim);
    setColour (juce::PopupMenu::highlightedTextColourId, col::text);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::green);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, col::textDim);
    setColour (juce::TextButton::textColourOnId, col::bg0);
    setColour (juce::ScrollBar::thumbColourId, col::line);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const float size = (float) juce::jmin (w, h) - 6.f;
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = size * 0.5f;
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;

    // track + value arc around the knob
    juce::Path track;
    track.addCentredArc (c.x, c.y, r * 0.94f, r * 0.94f, 0, a0, a1, true);
    g.setColour (col::bg0.withAlpha (0.85f));
    g.strokePath (track, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::line);
    g.strokePath (track, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path arc;
    const float from = bipolar ? (a0 + a1) * 0.5f : a0;
    arc.addCentredArc (c.x, c.y, r * 0.94f, r * 0.94f, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
    const auto accent = s.isEnabled() ? col::green : col::textDim;
    g.setColour (col::copper.withAlpha (0.35f));
    g.strokePath (arc, juce::PathStrokeType (6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (arc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // engraved brass knob (Meta AI), its marker turned to the value
    const float d = r * 1.46f;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - d * 0.5f + 1.5f, c.y - d * 0.5f + 3.f, d, d);
    const auto& img = Skin::get().knob;
    if (img.isValid())
    {
        auto t = juce::AffineTransform::scale (d / (float) img.getWidth())
                     .translated (-d * 0.5f, -d * 0.5f)
                     .rotated (ang)
                     .translated (c.x, c.y);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImageTransformed (img, t);
    }
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                    juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style == juce::Slider::LinearVertical)
    {
        const float cx = x + w * 0.5f;
        g.setColour (col::bg0);
        g.fillRoundedRectangle (cx - 3.f, (float) y, 6.f, (float) h, 3.f);
        g.setColour (col::greenDim);
        g.fillRoundedRectangle (cx - 2.f, pos, 4.f, (float) (y + h) - pos, 2.f);
        const juce::Rectangle<float> cap (cx - 13.f, pos - 7.f, 26.f, 14.f);
        juce::ColourGradient gr (col::panel2.brighter (0.4f), cap.getX(), cap.getY(), col::panel, cap.getX(), cap.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (cap, 3.f);
        g.setColour (col::gold);
        g.fillRect (cap.getX() + 4.f, cap.getCentreY() - 0.75f, cap.getWidth() - 8.f, 1.5f);
        return;
    }
    // horizontal bar (tempo etc.)
    g.setColour (col::bg0);
    g.fillRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 4.f);
    g.setColour (col::greenDim.withAlpha (0.6f));
    g.fillRoundedRectangle ((float) x, (float) y, juce::jmax (0.f, pos - x), (float) h, 4.f);
    juce::ignoreUnused (s);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();
    const auto accent = b.getProperties().contains ("gold") ? col::gold : col::green;
    if (on)
    {
        g.setColour (accent.withAlpha (0.18f));
        g.fillRoundedRectangle (r.expanded (1.f), 6.f);
        juce::ColourGradient gr (accent.brighter (0.15f), r.getX(), r.getY(), accent.darker (0.35f), r.getX(), r.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (r, 5.f);
    }
    else
    {
        juce::ColourGradient gr (col::panel2.brighter (over ? 0.18f : 0.06f), r.getX(), r.getY(), col::panel, r.getX(), r.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (r, 5.f);
        g.setColour (over ? accent.withAlpha (0.6f) : col::line.brighter (0.1f));
        g.drawRoundedRectangle (r, 5.f, 1.f);
    }
    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.2f));
        g.fillRoundedRectangle (r, 5.f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? col::bg0 : (b.isEnabled() ? col::text : col::textDim));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2), juce::Justification::centred, 2, 0.9f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return Fonts::get().bold (juce::jlimit (10.f, 15.f, h * 0.42f));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::bg0);
    g.fillRoundedRectangle (r, 4.f);
    g.setColour (box.hasKeyboardFocus (false) ? col::green : col::line.brighter (0.15f));
    g.drawRoundedRectangle (r, 4.f, 1.f);
    juce::Path tri;
    const float ax = w - 12.f, ay = h * 0.5f;
    tri.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (col::green);
    g.fillPath (tri);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& b) { return Fonts::get().bold (b.getWidth() < 80 ? 10.5f : 12.f); }

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 1, box.getWidth() - 20, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setMinimumHorizontalScale (0.7f);
}
juce::Font LookAndFeel::getPopupMenuFont() { return Fonts::get().body (14.f); }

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
    g.setColour (over ? col::green.withAlpha (0.7f) : col::line.brighter (0.3f));
    g.fillRoundedRectangle (thumb.toFloat(), 2.f);
}
} // namespace ar
