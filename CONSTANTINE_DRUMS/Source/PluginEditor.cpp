#include "PluginEditor.h"
#include "MidiExport.h"
#include "ArData.h"

using namespace ar;
using namespace ar::ui;

namespace
{
const char* patternShort[] = { "1", "2", "3", "A", "B", "C", "D", "1", "2", "3", "4", "BREAK", "ENDING" };

juce::String U8 (const char* t) { return juce::String (juce::CharPointer_UTF8 (t)); }
const juce::String dot = U8 ("  \xc2\xb7  ");
juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 3); }

void panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title = {}, const juce::String& right = {})
{
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 12.f);
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 12.f, 1.f);
    if (title.isNotEmpty())
    {
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (15.f).withExtraKerningFactor (0.14f));
        g.drawText (title, r.reduced (18.f, 0).withHeight (40.f), juce::Justification::centredLeft);
    }
    if (right.isNotEmpty())
    {
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (11.5f));
        g.drawText (right, r.reduced (18.f, 0).withHeight (40.f), juce::Justification::centredRight);
    }
}

void styleSlider (juce::Slider& s, juce::Slider::SliderStyle st)
{
    s.setSliderStyle (st);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, nullptr);
}

int whiteIndex (int n)
{
    static const int w[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
    return (n / 12) * 7 + w[n % 12];
}
} // namespace

// =====================================================================  Knob
Knob::Knob (const juce::String& l, int size) : label (l), knobSize (size)
{
    styleSlider (slider, juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (slider);
    setSize (size + 26, size + 24);
}

void Knob::attach (APVTS& s, const juce::String& id)
{
    att.reset();
    att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedBottom (20).withSizeKeepingCentre (knobSize + 6, knobSize + 6));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (col::textDim);
    g.setFont (Fonts::get().spaced (9.5f, 0.12f));
    g.drawText (label, getLocalBounds().removeFromBottom (16), juce::Justification::centred);
}

// =====================================================================  Top bar
void KitBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 9.f);
    g.setColour (col::line.brighter (0.1f));
    g.drawRoundedRectangle (r, 9.f, 1.f);
    const auto& lib = Library::get();
    g.setColour (col::textDim);
    g.setFont (Fonts::get().spaced (10.5f, 0.25f));
    g.drawText ("KIT", r.withTrimmedLeft (18.f).withWidth (40.f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.setFont (Fonts::get().bold (15.f));
    g.drawText (lib.kits[(size_t) proc.getKit()].name + " Kit", r.withTrimmedLeft (62.f), juce::Justification::centredLeft);
    juce::Path chev;
    const float ax = r.getRight() - 22.f, ay = r.getCentreY();
    chev.startNewSubPath (ax - 5.f, ay - 2.5f);
    chev.lineTo (ax, ay + 2.5f);
    chev.lineTo (ax + 5.f, ay - 2.5f);
    g.setColour (col::text.withAlpha (0.8f));
    g.strokePath (chev, juce::PathStrokeType (1.6f));
}

void KitBox::mouseDown (const juce::MouseEvent&)
{
    const auto& lib = Library::get();
    juce::PopupMenu m;
    for (int k = 0; k < (int) lib.kits.size(); ++k)
        m.addItem (k + 1, lib.kits[(size_t) k].name + " Kit   (" + juce::String ((int) lib.stylesOfKit (k).size()) + " styles)", true, k == proc.getKit());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                     [this] (int r) {
                         if (r <= 0) return;
                         proc.setKit (r - 1, true);
                         const auto ss = Library::get().stylesOfKit (r - 1);
                         if (! ss.empty()) proc.setStyle (ss.front());
                         if (onChange) onChange();
                         repaint();
                     });
}

juce::Rectangle<float> TabBar::tabRect (int i) const
{
    const float w = getWidth() / (float) names.size();
    return { i * w, 0.f, w, (float) getHeight() };
}

void TabBar::paint (juce::Graphics& g)
{
    for (int i = 0; i < names.size(); ++i)
    {
        auto r = tabRect (i);
        const bool on = i == current;
        g.setColour (on ? col::text : col::textDim.withAlpha (0.8f));
        g.setFont (Fonts::get().spaced (14.f, 0.22f));
        g.drawText (names[i], r, juce::Justification::centred);
        if (on)
        {
            g.setColour (col::green);
            const float tw = Fonts::get().spaced (14.f, 0.22f).getStringWidthFloat (names[i]);
            g.fillRoundedRectangle (r.getCentreX() - tw * 0.3f, r.getBottom() - 4.f, tw * 0.6f, 2.f, 1.f);
        }
    }
}

void TabBar::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < names.size(); ++i)
        if (tabRect (i).contains (e.position))
        {
            current = i;
            if (onSelect) onSelect (i);
            repaint();
        }
}

// =====================================================================  Banner
void Banner::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto& lib = Library::get();
    const int k = proc.getKit();
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (r, 14.f);
        g.reduceClipRegion (clip);
        g.fillAll (col::panel);
        const auto& img = Skin::get().banner[juce::jlimit (0, 7, k)];
        if (img.isValid())
            g.drawImage (img, r, juce::RectanglePlacement::stretchToFit);
    }
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 14.f, 1.f);

    const auto& kit = lib.kits[(size_t) k];
    const float x = 40.f;
    juce::ColourGradient gold (col::gold.brighter (0.2f), 0, 34, col::green.darker (0.1f), 0, 84, false);
    g.setGradientFill (gold);
    g.setFont (Fonts::get().title (44.f).withExtraKerningFactor (0.08f));
    g.drawText (kit.name.toUpperCase(), juce::Rectangle<float> (x, 28.f, 560.f, 56.f), juce::Justification::centredLeft);
    g.setColour (col::text.withAlpha (0.78f));
    g.setFont (Fonts::get().body (13.f));
    g.drawFittedText (kit.description, juce::Rectangle<int> ((int) x, 88, 470, 36), juce::Justification::topLeft, 2);
    g.setColour (col::green);
    g.fillRect (x, 136.f, 26.f, 1.5f);
    g.setFont (Fonts::get().spaced (10.5f, 0.24f));
    g.setColour (col::text.withAlpha (0.85f));
    g.drawText (juce::String ((int) lib.stylesOfKit (k).size()) + " STYLES" + dot + juce::String ((int) kit.pads.size()) + " SOUNDS" + dot
                    + lib.styles[(size_t) proc.getStyle()].name.toUpperCase(),
                juce::Rectangle<float> (x + 36.f, 128.f, 520.f, 18.f), juce::Justification::centredLeft);
}

// =====================================================================  Styles
StyleList::StyleList (ConstantineDrumsProcessor& p) : proc (p)
{
    list.setModel (this);
    list.setRowHeight (30);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);
    refresh();
}

void StyleList::refresh()
{
    if (shownKit != proc.getKit())
    {
        shownKit = proc.getKit();
        rows = Library::get().stylesOfKit (shownKit);
        list.updateContent();
    }
    for (int i = 0; i < (int) rows.size(); ++i)
        if (rows[(size_t) i] == proc.getStyle() && list.getSelectedRow() != i)
        {
            list.selectRow (i, true, true);
            list.scrollToEnsureRowIsOnscreen (i);
        }
    list.repaint();
}

void StyleList::resized()
{
    list.setBounds (getLocalBounds());
    if (list.getSelectedRow() >= 0) list.scrollToEnsureRowIsOnscreen (list.getSelectedRow());
    else list.getVerticalScrollBar().setCurrentRangeStart (0);
}

void StyleList::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const auto& s = Library::get().styles[(size_t) rows[(size_t) row]];
    auto r = juce::Rectangle<float> (4.f, 1.f, (float) w - 8.f, (float) h - 2.f);
    if (selected)
    {
        g.setColour (col::panel2.brighter (0.06f));
        g.fillRoundedRectangle (r, 7.f);
        g.setColour (col::green);
        g.fillRoundedRectangle (r.getX() + 1.f, r.getY() + 7.f, 2.5f, r.getHeight() - 14.f, 1.f);
    }
    g.setColour (selected ? col::text : col::text.withAlpha (0.78f));
    g.setFont (selected ? Fonts::get().bold (13.f) : Fonts::get().body (13.f));
    g.drawText (s.name, r.reduced (14.f, 0), juce::Justification::centredLeft);
    g.setColour (selected ? col::green : col::textDim);
    g.setFont (Fonts::get().body (11.f));
    g.drawText (juce::String ((int) s.bpm) + "   " + juce::String (s.num) + "/" + juce::String (s.den), r.reduced (12.f, 0),
                juce::Justification::centredRight);
}

void StyleList::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int) rows.size()) proc.setStyle (rows[(size_t) row]);
}

void StyleList::listBoxItemDoubleClicked (int row, const juce::MouseEvent& e)
{
    listBoxItemClicked (row, e);
    if (! proc.player.isRunning()) proc.player.play();
}

// =====================================================================  Pattern bank
juce::Rectangle<float> PatternBank::buttonRect (int i) const
{
    const float x0 = 74.f, gap = 7.f, h = 40.f;
    const float w = (getWidth() - x0 - 3 * gap) / 4.f;
    int row, c;
    if (i <= intro3) { row = 0; c = i; }
    else if (i <= mainD) { row = 1; c = i - mainA; }
    else if (i <= fill4) { row = 2; c = i - fill1; }
    else { row = 3; c = i == breakSlot ? 0 : 1; }
    const float y = row * (h + 12.f);
    if (row == 3) return { x0 + c * (2 * w + 2 * gap), y, 2 * w + gap, h };
    return { x0 + c * (w + gap), y, w, h };
}

int PatternBank::hit (juce::Point<float> p) const
{
    for (int i = 0; i < numPatterns; ++i)
        if (buttonRect (i).contains (p)) return i;
    return -1;
}

void PatternBank::paint (juce::Graphics& g)
{
    const char* rowsN[] = { "INTRO", "MAIN", "FILL", "END" };
    for (int r = 0; r < 4; ++r)
    {
        g.setColour (col::textDim);
        g.setFont (Fonts::get().spaced (10.f, 0.2f));
        g.drawText (rowsN[r], juce::Rectangle<float> (2.f, r * 52.f, 70.f, 40.f), juce::Justification::centredLeft);
    }
    const int cur = proc.player.currentPattern(), q = proc.player.queuedPattern();
    const bool run = proc.player.isRunning();
    for (int i = 0; i < numPatterns; ++i)
    {
        auto r = buttonRect (i);
        const bool isCur = i == cur, isQ = i == q;
        const auto accent = isMain (i) ? col::green : col::copper;
        if (isCur)
        {
            g.setColour (accent.withAlpha (run ? 1.f : 0.75f));
            g.fillRoundedRectangle (r, 8.f);
        }
        else
        {
            g.setColour (col::panel2);
            g.fillRoundedRectangle (r, 8.f);
            g.setColour (col::line.brighter (0.1f));
            g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 1.f);
        }
        if (isQ && (blink / 6) % 2 == 0)
        {
            g.setColour (accent);
            g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 2.f);
        }
        g.setColour (isCur ? col::bg0 : col::text);
        g.setFont (patternShort[i][1] != 0 ? Fonts::get().spaced (11.5f, 0.18f) : Fonts::get().bold (16.f));
        g.drawText (patternShort[i], r, juce::Justification::centred);
        if (run && isCur)
        {
            g.setColour (col::bg0.withAlpha (0.6f));
            g.fillEllipse (r.getRight() - 12.f, r.getY() + 7.f, 5.f, 5.f);
        }
    }
}

void PatternBank::mouseDown (const juce::MouseEvent& e)
{
    const int i = hit (e.position);
    if (i >= 0) { proc.selectPattern (i); repaint(); }
}

void PatternBank::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = hit (e.position);
    if (i >= 0 && ! proc.player.isRunning()) { proc.selectPattern (i); proc.player.play(); }
}

// =====================================================================  MIDI view
void Visualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto& lib = Library::get();
    const auto& st = lib.styles[(size_t) proc.getStyle()];
    const int cur = juce::jlimit (0, (int) st.patterns.size() - 1, proc.player.currentPattern());
    const auto& P = st.patterns[(size_t) cur];
    const auto& kit = lib.kits[(size_t) st.kit];
    panelBox (g, bounds, "MIDI");
    g.setColour (col::text.withAlpha (0.85f));
    g.setFont (Fonts::get().bold (12.5f));
    g.drawText (P.name, juce::Rectangle<float> (78.f, 0.f, 200.f, 40.f), juce::Justification::centredLeft);

    std::vector<int> used;
    for (auto& n : P.notes)
        if (std::find (used.begin(), used.end(), n.pad) == used.end()) used.push_back (n.pad);
    std::sort (used.begin(), used.end());

    auto area = bounds.reduced (16.f, 0).withTrimmedTop (46.f).withHeight (bounds.getHeight() - 46.f - 92.f);
    const float nameW = 104.f;
    auto grid = area.withTrimmedLeft (nameW);
    const int rowsN = juce::jmax (1, (int) used.size());
    const float rowH = juce::jmin (28.f, grid.getHeight() / (float) rowsN);
    grid = grid.withHeight (rowH * rowsN);
    g.setColour (col::bg0.withAlpha (0.55f));
    g.fillRoundedRectangle (grid.expanded (3.f), 5.f);

    const double len = juce::jmax (1, P.lengthTicks);
    const double beatTicks = st.den == 8 ? lib.ppq * 1.5 : lib.ppq;
    const double barTicks = lib.ppq * st.barQuarters();
    const double stepTicks = st.den == 8 && st.num == 12 ? lib.ppq / 2.0 : lib.ppq / 4.0;
    auto xOf = [&] (double t) { return grid.getX() + (float) (t / len) * grid.getWidth(); };
    for (double t = 0; t < len; t += stepTicks)
    {
        const bool barL = std::fmod (t, barTicks) < 1e-6, beatL = std::fmod (t, beatTicks) < 1e-6;
        g.setColour (barL ? col::text.withAlpha (0.28f) : beatL ? col::line.brighter (0.3f) : col::line.withAlpha (0.45f));
        g.fillRect (xOf (t), grid.getY(), 1.f, grid.getHeight());
    }
    for (int r = 0; r < rowsN && r < (int) used.size(); ++r)
    {
        const float y = grid.getY() + r * rowH;
        const int pd = used[(size_t) r];
        g.setColour (col::text.withAlpha (0.8f));
        g.setFont (Fonts::get().body (11.f));
        g.drawText (pd < (int) kit.pads.size() ? kit.pads[(size_t) pd].name : juce::String(), juce::Rectangle<float> (area.getX(), y, nameW - 8.f, rowH),
                    juce::Justification::centredLeft);
    }
    const float stepW = (float) (stepTicks / len) * grid.getWidth();
    const double pos = proc.player.isRunning() ? proc.player.positionTicks() : -1.0;
    for (auto& n : P.notes)
    {
        const int r = (int) (std::find (used.begin(), used.end(), n.pad) - used.begin());
        auto nr = juce::Rectangle<float> (xOf (n.tick) + 1.f, grid.getY() + r * rowH + 4.f, juce::jmax (3.f, stepW * 0.7f), rowH - 8.f);
        const float v = n.velocity / 127.f;
        const bool lit = pos >= n.tick && pos < n.tick + stepTicks * 1.5;
        g.setColour ((lit ? col::gold : col::green).withAlpha (0.3f + 0.7f * v));
        g.fillRoundedRectangle (nr, 2.f);
    }
    if (pos >= 0)
    {
        g.setColour (col::text.withAlpha (0.85f));
        g.fillRect (xOf (pos), grid.getY() - 3.f, 1.5f, grid.getHeight() + 6.f);
    }
}

void DragMidi::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isMouseOver() || dragging ? col::green : col::green.withAlpha (0.88f));
    g.fillRoundedRectangle (r, 7.f);
    g.setColour (col::bg0);
    g.setFont (Fonts::get().spaced (10.5f, 0.15f));
    g.drawText (dragging ? "DROP IN DAW" : "DRAG MIDI", r, juce::Justification::centred);
}

void DragMidi::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    repaint();
    const double tempo = proc.followTempo.load() ? proc.player.currentTempo() : proc.ownTempo.load();
    const auto file = MidiExport::writeTemp (proc.getStyle(), proc.player.currentPattern(),
                                             proc.apvts.getRawParameterValue ("humanize")->load(), tempo);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                                [this] { dragging = false; repaint(); });
}

void TempoBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (col::panel2);
    g.fillRoundedRectangle (r, 7.f);
    g.setColour (col::line.brighter (0.1f));
    g.drawRoundedRectangle (r, 7.f, 1.f);
    const bool host = proc.followTempo.load();
    const double t = host ? proc.player.currentTempo() : proc.ownTempo.load();
    g.setColour (host ? col::textDim : col::text);
    g.setFont (Fonts::get().bold (16.f));
    g.drawText (juce::String (t, 1), r.withTrimmedRight (34.f), juce::Justification::centredRight);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().spaced (9.f, 0.15f));
    g.drawText ("BPM", r.withTrimmedRight (6.f), juce::Justification::centredRight);
}

void TempoBox::mouseDrag (const juce::MouseEvent& e)
{
    if (proc.followTempo.load()) return;
    const double fine = e.mods.isShiftDown() ? 0.05 : 0.4;
    proc.ownTempo = juce::jlimit (40.0, 240.0, std::round ((start - e.getDistanceFromDragStartY() * fine) * 10.0) / 10.0);
    repaint();
}

void TempoBox::mouseDoubleClick (const juce::MouseEvent&)
{
    proc.ownTempo = Library::get().styles[(size_t) proc.getStyle()].bpm;
    repaint();
}

// =====================================================================  Kit page displays
void Waveform::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg0.withAlpha (0.5f));
    g.fillRoundedRectangle (r, 8.f);
    const auto& lib = Library::get();
    const auto& kit = lib.kits[(size_t) proc.getKit()];
    if (pad >= (int) kit.pads.size() || kit.pads[(size_t) pad].sound < 0) return;
    const auto& snd = lib.sounds[(size_t) kit.pads[(size_t) pad].sound];
    if (snd.layers.empty()) return;
    const auto& buf = snd.layers.back().front();
    const float* d = buf.getReadPointer (0);
    const int n = buf.getNumSamples();
    auto area = r.reduced (14.f, 16.f);
    const float mid = area.getCentreY();
    float peakAll = 0.0001f;
    for (int i = 0; i < n; ++i) peakAll = juce::jmax (peakAll, std::abs (d[i]));
    juce::Path p;
    const int Wd = (int) area.getWidth();
    p.startNewSubPath (area.getX(), mid);
    std::vector<float> hs ((size_t) Wd);
    for (int x = 0; x < Wd; ++x)
    {
        const int a = (int) ((double) x / Wd * n), b = juce::jmin (n, (int) ((double) (x + 1) / Wd * n) + 1);
        float pk = 0.f;
        for (int i = a; i < b; ++i) pk = juce::jmax (pk, std::abs (d[i]));
        hs[(size_t) x] = pk / peakAll * area.getHeight() * 0.48f;
        p.lineTo (area.getX() + x, mid - hs[(size_t) x]);
    }
    for (int x = Wd - 1; x >= 0; --x) p.lineTo (area.getX() + x, mid + hs[(size_t) x]);
    p.closeSubPath();
    g.setColour (col::green.withAlpha (0.35f + 0.4f * flash));
    g.fillPath (p);
    g.setColour (col::green.withAlpha (0.9f));
    g.strokePath (p, juce::PathStrokeType (0.8f));
    g.setColour (col::text.withAlpha (0.25f));
    g.fillRect (area.getX(), area.getY(), 1.f, area.getHeight());
    int files = 0;
    for (auto& l : snd.layers) files += (int) l.size();
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (10.5f));
    g.drawText (juce::String ((int) snd.layers.size()) + " layers" + dot + juce::String (files) + " samples" + dot + juce::String (n / libraryRate, 2) + " s",
                r.reduced (12.f, 8.f), juce::Justification::bottomRight);
}

void EnvelopeView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg0.withAlpha (0.5f));
    g.fillRoundedRectangle (r, 8.f);
    auto& s = proc.apvts;
    auto val = [&] (const char* id) { return s.getRawParameterValue (ConstantineDrumsProcessor::pid (pad, id))->load(); };
    const float attMs = val ("att"), decS = val ("dec"), cut = val ("cut");
    auto area = r.reduced (14.f, 16.f);

    g.setColour (col::line.withAlpha (0.6f));
    for (int i = 1; i < 4; ++i) g.fillRect (area.getX(), area.getY() + area.getHeight() * i / 4.f, area.getWidth(), 1.f);
    auto fa = area.withTrimmedLeft (area.getWidth() * 0.5f);
    const char* fl[] = { "100", "1k", "10k" };
    const float fx[] = { 100.f, 1000.f, 10000.f };
    for (int i = 0; i < 3; ++i)
    {
        const float x = fa.getX() + fa.getWidth() * (std::log10 (fx[i] / 20.f) / 3.f);
        g.setColour (col::line.withAlpha (0.6f));
        g.fillRect (x, area.getY(), 1.f, area.getHeight());
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (9.f));
        g.drawText (fl[i], juce::Rectangle<float> (x - 20.f, area.getBottom() - 12.f, 40.f, 12.f), juce::Justification::centred);
    }
    // envelope on the left half (0..1 s)
    auto ea = area.withWidth (area.getWidth() * 0.46f);
    juce::Path e;
    e.startNewSubPath (ea.getX(), ea.getBottom());
    for (int i = 0; i <= 120; ++i)
    {
        const float t = i / 120.f;
        float a = attMs > 0.5f ? juce::jmin (1.f, t * 1000.f / attMs) : 1.f;
        a *= decS < 3.99f ? std::exp (-t / (decS * 0.5f)) : std::exp (-t / 0.9f);
        e.lineTo (ea.getX() + ea.getWidth() * t, ea.getBottom() - a * ea.getHeight() * 0.9f);
    }
    auto fill = e;
    fill.lineTo (ea.getRight(), ea.getBottom());
    fill.closeSubPath();
    g.setColour (col::copper.withAlpha (0.25f));
    g.fillPath (fill);
    g.setColour (col::copper);
    g.strokePath (e, juce::PathStrokeType (1.6f));
    g.setColour (col::textDim);
    g.setFont (Fonts::get().spaced (9.f, 0.2f));
    g.drawText ("ENVELOPE", ea.withHeight (12.f), juce::Justification::topLeft);

    // low-pass curve on the right half (20 Hz .. 20 kHz)
    juce::Path f;
    for (int i = 0; i <= 160; ++i)
    {
        const float fr = 20.f * std::pow (1000.f, i / 160.f);
        const float rr = fr / juce::jmax (200.f, cut);
        float db = cut >= 19500.f ? 0.f : -10.f * std::log10 (1.f + rr * rr * rr * rr);
        db = juce::jmax (db, -30.f);
        const float y = fa.getY() + fa.getHeight() * 0.25f - db / 30.f * fa.getHeight() * 0.7f;
        if (i == 0) f.startNewSubPath (fa.getX(), y); else f.lineTo (fa.getX() + fa.getWidth() * i / 160.f, y);
    }
    auto ff = f;
    ff.lineTo (fa.getRight(), fa.getBottom());
    ff.lineTo (fa.getX(), fa.getBottom());
    ff.closeSubPath();
    g.setColour (col::green.withAlpha (0.18f));
    g.fillPath (ff);
    g.setColour (col::green);
    g.strokePath (f, juce::PathStrokeType (1.6f));
    g.setColour (col::textDim);
    g.drawText ("FILTER", fa.withHeight (12.f).translated (6.f, 0.f), juce::Justification::topLeft);
}

// =====================================================================  Keyboard
juce::Rectangle<float> Keyboard::keyRect (int n) const
{
    const float top = 8.f;
    const int whites = whiteIndex (hi) - whiteIndex (lo) + 1;
    const float ww = getWidth() / (float) whites, h = getHeight() - top;
    const float x = (whiteIndex (n) - whiteIndex (lo)) * ww;
    if (! isBlack (n)) return { x, top, ww, h };
    const float bw = ww * 0.58f;
    return { x + ww - bw * 0.5f, top, bw, h * 0.62f };
}

int Keyboard::keyAt (juce::Point<float> p) const
{
    for (int n = lo; n <= hi; ++n)
        if (isBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = lo; n <= hi; ++n)
        if (! isBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void Keyboard::tick()
{
    bool any = false;
    for (int i = 0; i < numPads; ++i)
    {
        const int h = proc.engine.padHits[(size_t) i].load();
        if (h != lastHits[(size_t) i]) { lastHits[(size_t) i] = h; glow[(size_t) i] = 1.f; any = true; }
        else if (glow[(size_t) i] > 0.f) { glow[(size_t) i] = juce::jmax (0.f, glow[(size_t) i] - 0.12f); any = true; }
    }
    if (any || proc.player.isRunning()) repaint();
}

void Keyboard::paint (juce::Graphics& g)
{
    auto zone = [&] (int a, int b, juce::Colour c) {
        auto r = keyRect (a).getUnion (keyRect (b));
        g.setColour (c.withAlpha (0.85f));
        g.fillRoundedRectangle (r.getX() + 2.f, 1.f, r.getWidth() - 4.f, 3.f, 1.5f);
    };
    juce::ignoreUnused (zone);

    const int cur = proc.player.currentPattern();
    auto isPat = [] (int n) { return n - firstPatternNote >= 0 && n - firstPatternNote < numPatterns; };
    auto litOf = [&] (int n) {
        float l = n == pressed ? 1.f : 0.f;
        const int pd = n - firstPadNote;
        if (pd >= 0 && pd < numPads) l = juce::jmax (l, glow[(size_t) pd]);
        if (n - firstPatternNote == cur) l = juce::jmax (l, 0.55f);
        return l;
    };
    for (int n = lo; n <= hi; ++n)
    {
        if (isBlack (n)) continue;
        auto r = keyRect (n).reduced (1.f, 0.f);
        juce::ColourGradient gr (juce::Colour (0xffe9e6df), r.getX(), r.getY(), juce::Colour (0xffcfcbc2), r.getX(), r.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (r.withTrimmedTop (-6.f), 5.f);
        const float l = litOf (n);
        if (l > 0.f)
        {
            g.setColour ((isPat (n) ? col::copper : col::green).withAlpha (0.75f * l));
            g.fillRoundedRectangle (r.withTrimmedTop (-6.f), 5.f);
        }
        juce::ColourGradient sh (juce::Colours::black.withAlpha (0.35f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + 10.f, false);
        g.setGradientFill (sh);
        g.fillRect (r.getX(), r.getY(), r.getWidth(), 10.f);
        if (n % 12 == 0)
        {
            g.setColour (juce::Colour (0xff8a857b));
            g.setFont (Fonts::get().body (10.f));
            g.drawText (noteName (n), r.reduced (4.f, 6.f), juce::Justification::bottomLeft);
        }
    }
    for (int n = lo; n <= hi; ++n)
    {
        if (! isBlack (n)) continue;
        auto r = keyRect (n);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (1.5f, 1.5f), 3.f);
        juce::ColourGradient gr (juce::Colour (0xff2a2b2e), r.getX(), r.getY(), juce::Colour (0xff121315), r.getX(), r.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (r, 3.f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.18f, 2.f).withTrimmedBottom (r.getHeight() * 0.18f), 2.f);
        const float l = litOf (n);
        if (l > 0.f)
        {
            g.setColour ((isPat (n) ? col::copper : col::green).withAlpha (0.8f * l));
            g.fillRoundedRectangle (r.reduced (1.f), 3.f);
        }
    }
}

void Keyboard::mouseDown (const juce::MouseEvent& e)
{
    const int n = keyAt (e.position);
    if (n < 0) return;
    pressed = n;
    if (n >= firstPatternNote && n < firstPatternNote + numPatterns)
        proc.selectPattern (n - firstPatternNote);
    else if (n >= firstPadNote && n < firstPadNote + numPads)
    {
        const auto r = keyRect (n);
        const float rel = juce::jlimit (0.f, 1.f, (e.position.y - r.getY()) / r.getHeight());
        proc.auditionPad (n - firstPadNote, juce::jlimit (40, 127, (int) (50 + 77 * rel)));
        if (onPad) onPad (n - firstPadNote);
    }
    repaint();
}

// =====================================================================  Mixer strip
MixerStrip::MixerStrip (ConstantineDrumsProcessor& p, int pd) : proc (p), pad (pd)
{
    styleSlider (fader, juce::Slider::LinearVertical);
    styleSlider (pan, juce::Slider::RotaryHorizontalVerticalDrag);
    styleSlider (send, juce::Slider::RotaryHorizontalVerticalDrag);
    pan.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    send.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    for (auto* c : { (juce::Component*) &fader, (juce::Component*) &pan, (juce::Component*) &send, (juce::Component*) &mute,
                     (juce::Component*) &solo, (juce::Component*) &output })
        addAndMakeVisible (*c);
    mute.setClickingTogglesState (true);
    solo.setClickingTogglesState (true);
    mute.getProperties().set ("copper", true);
    for (int i = 0; i < ConstantineDrumsProcessor::numOutputs; ++i)
        output.addItem (i == 0 ? "Main" : juce::String (i + 1), i + 1);
    auto& s = proc.apvts;
    faderA = std::make_unique<APVTS::SliderAttachment> (s, ConstantineDrumsProcessor::pid (pd, "vol"), fader);
    panA = std::make_unique<APVTS::SliderAttachment> (s, ConstantineDrumsProcessor::pid (pd, "pan"), pan);
    sendA = std::make_unique<APVTS::SliderAttachment> (s, ConstantineDrumsProcessor::pid (pd, "rev"), send);
    muteA = std::make_unique<APVTS::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (pd, "mute"), mute);
    soloA = std::make_unique<APVTS::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (pd, "solo"), solo);
    outA = std::make_unique<APVTS::ComboBoxAttachment> (s, ConstantineDrumsProcessor::pid (pd, "out"), output);
    fader.setDoubleClickReturnValue (true, 0.0);
    pan.setDoubleClickReturnValue (true, 0.0);
}

void MixerStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.f);
    const bool exists = pad < proc.padCount();
    g.setColour (exists ? col::text : col::textDim.withAlpha (0.5f));
    g.setFont (Fonts::get().bold (10.5f));
    g.drawFittedText (exists ? proc.padName (pad) : "-", getLocalBounds().reduced (4, 0).withTop (8).withHeight (28), juce::Justification::centred, 2, 0.8f);
    g.setColour (col::green);
    g.setFont (Fonts::get().spaced (10.f, 0.1f));
    g.drawText (juce::String (pad + 1), getLocalBounds().withTop (getHeight() - 22).withHeight (16), juce::Justification::centred);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().spaced (8.f, 0.15f));
    g.drawText ("PAN", pan.getBounds().translated (0, pan.getHeight() - 2).withHeight (10), juce::Justification::centred);
    g.drawText ("REVERB", send.getBounds().translated (0, send.getHeight() - 2).withHeight (10), juce::Justification::centred);
    auto m = juce::Rectangle<float> ((float) fader.getRight() - 2.f, (float) fader.getY() + 6.f, 4.f, (float) fader.getHeight() - 12.f);
    g.setColour (col::bg0);
    g.fillRoundedRectangle (m, 2.f);
    const float frac = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (meter, -60.f) + 60.f) / 63.f);
    g.setColour (col::green);
    g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.f);
}

void MixerStrip::resized()
{
    const int w = getWidth();
    output.setBounds (5, 40, w - 10, 24);
    pan.setBounds (w / 2 - 17, 72, 34, 34);
    send.setBounds (w / 2 - 17, 120, 34, 34);
    fader.setBounds (w / 2 - 19, 172, 32, getHeight() - 172 - 66);
    mute.setBounds (5, getHeight() - 58, w / 2 - 7, 24);
    solo.setBounds (w / 2 + 2, getHeight() - 58, w / 2 - 7, 24);
}

// =====================================================================  Editor
namespace
{
constexpr int W = 1200, H = 790, topH = 64, bannerY = 72, bannerH = 176, secY = 260, secH = 340, keysY = 612, keysH = 164;
}

ConstantineDrumsEditor::ConstantineDrumsEditor (ConstantineDrumsProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (ArData::logo_png, ArData::logo_pngSize);

    for (auto* c : { (juce::Component*) &kitBox, (juce::Component*) &tabs, (juce::Component*) &banner, (juce::Component*) &keys })
        addAndMakeVisible (*c);
    masterKnob.attach (proc.apvts, "master");
    kitBox.onChange = [this] { refreshAll(); };
    tabs.onSelect = [this] (int i) { showPage (i); };
    keys.onPad = [this] (int pd) { if (page == 1) selectPad (pd); };

    for (auto* c : { (juce::Component*) &styles, (juce::Component*) &bank, (juce::Component*) &vis, (juce::Component*) &drag,
                     (juce::Component*) &tempo, (juce::Component*) &playBtn, (juce::Component*) &syncDaw, (juce::Component*) &dawTempo,
                     (juce::Component*) &exportBtn, (juce::Component*) &swing, (juce::Component*) &humanize, (juce::Component*) &dynamicsP,
                     (juce::Component*) &padSelect, (juce::Component*) &wave, (juce::Component*) &env, (juce::Component*) &vol,
                     (juce::Component*) &pan, (juce::Component*) &tune, (juce::Component*) &att, (juce::Component*) &dec,
                     (juce::Component*) &cut, (juce::Component*) &rev, (juce::Component*) &mute, (juce::Component*) &solo,
                     (juce::Component*) &gate, (juce::Component*) &output, (juce::Component*) &choke, (juce::Component*) &mVol,
                     (juce::Component*) &mDyn, (juce::Component*) &rSize, (juce::Component*) &rDamp, (juce::Component*) &rLo,
                     (juce::Component*) &rHi })
        addChildComponent (*c);
    for (int i = 0; i < numPads; ++i)
        addChildComponent (mixer.add (new MixerStrip (proc, i)));

    swing.attach (proc.apvts, "swing");
    humanize.attach (proc.apvts, "humanize");
    dynamicsP.attach (proc.apvts, "dynamics");
    mVol.attach (proc.apvts, "master");
    mDyn.attach (proc.apvts, "dynamics");
    rSize.attach (proc.apvts, "rev_size");
    rDamp.attach (proc.apvts, "rev_damp");
    rLo.attach (proc.apvts, "rev_lowcut");
    rHi.attach (proc.apvts, "rev_highcut");

    syncDaw.setClickingTogglesState (true);
    dawTempo.setClickingTogglesState (true);
    syncDaw.setToggleState (proc.followTransport.load(), juce::dontSendNotification);
    dawTempo.setToggleState (proc.followTempo.load(), juce::dontSendNotification);
    syncDaw.onClick = [this] { proc.followTransport = syncDaw.getToggleState(); };
    dawTempo.onClick = [this] { proc.followTempo = dawTempo.getToggleState(); tempo.repaint(); };
    playBtn.onClick = [this] { proc.player.togglePlay(); };
    exportBtn.onClick = [this] {
        chooser = std::make_unique<juce::FileChooser> ("Export the 13 MIDI patterns of this style",
                                                       juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& fc) {
                                  const auto dir = fc.getResult();
                                  if (dir == juce::File()) return;
                                  const double t = proc.followTempo.load() ? proc.player.currentTempo() : proc.ownTempo.load();
                                  MidiExport::writeStyle (proc.getStyle(), dir, proc.apvts.getRawParameterValue ("humanize")->load(), t);
                              });
    };

    mute.setClickingTogglesState (true);
    solo.setClickingTogglesState (true);
    gate.setClickingTogglesState (true);
    mute.getProperties().set ("copper", true);
    output.addItemList (ConstantineDrumsProcessor::outputNames, 1);
    choke.addItemList (ConstantineDrumsProcessor::chokeNames, 1);
    padSelect.onChange = [this] { if (padSelect.getSelectedId() > 0) selectPad (padSelect.getSelectedId() - 1); };
    refillPads();
    selectPad (0);
    shownKit = proc.getKit();
    shownStyle = proc.getStyle();

    setSize (W, H);
    showPage (0);
    startTimerHz (30);
}

ConstantineDrumsEditor::~ConstantineDrumsEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ConstantineDrumsEditor::refillPads()
{
    padSelect.clear (juce::dontSendNotification);
    for (int i = 0; i < proc.padCount(); ++i)
        padSelect.addItem (juce::String (i + 1) + "   " + proc.padName (i), i + 1);
    padSelect.setSelectedId (juce::jlimit (1, juce::jmax (1, proc.padCount()), pad + 1), juce::dontSendNotification);
}

void ConstantineDrumsEditor::selectPad (int p)
{
    pad = juce::jlimit (0, numPads - 1, p);
    auto& s = proc.apvts;
    vol.attach (s, ConstantineDrumsProcessor::pid (pad, "vol"));
    pan.attach (s, ConstantineDrumsProcessor::pid (pad, "pan"));
    tune.attach (s, ConstantineDrumsProcessor::pid (pad, "tune"));
    att.attach (s, ConstantineDrumsProcessor::pid (pad, "att"));
    dec.attach (s, ConstantineDrumsProcessor::pid (pad, "dec"));
    cut.attach (s, ConstantineDrumsProcessor::pid (pad, "cut"));
    rev.attach (s, ConstantineDrumsProcessor::pid (pad, "rev"));
    muteA.reset(); soloA.reset(); gateA.reset(); outA.reset(); chokeA.reset();
    muteA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (pad, "mute"), mute);
    soloA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (pad, "solo"), solo);
    gateA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (pad, "gate"), gate);
    outA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, ConstantineDrumsProcessor::pid (pad, "out"), output);
    chokeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, ConstantineDrumsProcessor::pid (pad, "choke"), choke);
    padSelect.setSelectedId (pad + 1, juce::dontSendNotification);
    wave.pad = env.pad = pad;
    wave.repaint();
    env.repaint();
    repaint();
}

juce::Rectangle<int> ConstantineDrumsEditor::section (int i) const
{
    if (page == 0)
    {
        const int x[] = { 16, 328, 744 }, w[] = { 300, 404, 440 };
        return { x[i], secY, w[i], secH };
    }
    const int x[] = { 16, 496, 952 }, w[] = { 468, 444, 232 };
    return { x[i], secY, w[i], secH };
}

void ConstantineDrumsEditor::showPage (int p)
{
    page = p;
    tabs.current = p;
    tabs.repaint();
    for (auto* c : { (juce::Component*) &styles, (juce::Component*) &bank, (juce::Component*) &vis, (juce::Component*) &drag,
                     (juce::Component*) &tempo, (juce::Component*) &playBtn, (juce::Component*) &syncDaw, (juce::Component*) &dawTempo,
                     (juce::Component*) &exportBtn, (juce::Component*) &swing, (juce::Component*) &humanize, (juce::Component*) &dynamicsP })
        c->setVisible (p == 0);
    for (auto* c : { (juce::Component*) &padSelect, (juce::Component*) &wave, (juce::Component*) &env, (juce::Component*) &vol,
                     (juce::Component*) &pan, (juce::Component*) &tune, (juce::Component*) &att, (juce::Component*) &dec,
                     (juce::Component*) &cut, (juce::Component*) &rev, (juce::Component*) &mute, (juce::Component*) &solo,
                     (juce::Component*) &gate, (juce::Component*) &output, (juce::Component*) &choke, (juce::Component*) &mVol,
                     (juce::Component*) &mDyn, (juce::Component*) &rSize, (juce::Component*) &rDamp, (juce::Component*) &rLo,
                     (juce::Component*) &rHi })
        c->setVisible (p == 1);
    banner.setVisible (p != 2);
    for (auto* m : mixer) m->setVisible (p == 2);
    resized();
    repaint();
}

void ConstantineDrumsEditor::refreshAll()
{
    if (shownKit != proc.getKit())
    {
        refillPads();
        selectPad (juce::jmin (pad, juce::jmax (0, proc.padCount() - 1)));
    }
    shownKit = proc.getKit();
    shownStyle = proc.getStyle();
    styles.refresh();
    kitBox.repaint();
    banner.repaint();
    bank.repaint();
    vis.repaint();
    keys.repaint();
    for (auto* m : mixer) m->repaint();
    repaint();
}

void ConstantineDrumsEditor::timerCallback()
{
    if (shownKit != proc.getKit() || shownStyle != proc.getStyle())
        refreshAll();
    bank.blink++;
    keys.tick();
    if (page == 0)
    {
        bank.repaint();
        vis.repaint();
        tempo.repaint();
        playBtn.setButtonText (proc.player.isRunning() ? "STOP" : "PLAY");
        playBtn.setToggleState (proc.player.isRunning(), juce::dontSendNotification);
    }
    if (page == 1)
    {
        const float f = keys.glow[(size_t) pad];
        if (std::abs (f - wave.flash) > 0.01f) { wave.flash = f; wave.repaint(); }
        env.repaint();
    }
    if (page == 2)
        for (int i = 0; i < numPads; ++i)
        {
            auto* m = mixer[i];
            const float lvl = proc.engine.padLevel[(size_t) i].load();
            if (std::abs (lvl - m->meter) > 0.0005f) { m->meter = lvl; m->repaint(); }
        }
    repaint (W - 44, 12, 34, 44);
}

void ConstantineDrumsEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg0);
    juce::ColourGradient top (col::bg1.brighter (0.04f), 0, 0, col::bg0, 0, (float) topH, false);
    g.setGradientFill (top);
    g.fillRect (0, 0, W, topH);

    if (logo.isValid())
        g.drawImage (logo, juce::Rectangle<float> (22, 18, 28, 28), juce::RectanglePlacement::centred);
    juce::ColourGradient gold (col::gold.brighter (0.2f), 0, 18, col::green, 0, 44, false);
    g.setGradientFill (gold);
    g.setFont (Fonts::get().title (21.f).withExtraKerningFactor (0.14f));
    g.drawText ("CONSTANTINE DRUMS", 62, 14, 320, 36, juce::Justification::centredLeft);

    for (int ch = 0; ch < 2; ++ch)
    {
        auto m = juce::Rectangle<float> ((float) W - 40.f + ch * 10.f, 14.f, 5.f, 38.f);
        g.setColour (col::panel2);
        g.fillRoundedRectangle (m, 2.f);
        const float lvl = ch == 0 ? proc.outLevelL.load() : proc.outLevelR.load();
        const float frac = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (lvl, -60.f) + 60.f) / 60.f);
        g.setColour (col::green);
        g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.f);
    }

    const auto& lib = Library::get();
    if (page == 0)
    {
        panelBox (g, section (0).toFloat(), "STYLES", juce::String ((int) lib.stylesOfKit (proc.getKit()).size()));
        panelBox (g, section (1).toFloat(), "PATTERNS");
    }
    else if (page == 1)
    {
        panelBox (g, section (0).toFloat(), "SAMPLE", noteName (firstPadNote + pad));
        panelBox (g, section (1).toFloat(), "SOUND");
        panelBox (g, section (2).toFloat(), "MASTER");
        g.setColour (col::textDim);
        g.setFont (Fonts::get().spaced (9.f, 0.15f));
        g.drawText ("CHOKE", choke.getBounds().translated (0, -14).withHeight (12), juce::Justification::centredLeft);
        g.drawText ("OUTPUT", output.getBounds().translated (0, -14).withHeight (12), juce::Justification::centredLeft);
    }
    else
    {
        auto r = juce::Rectangle<float> (1112.f, (float) bannerY, 72.f, (float) (secY + secH - bannerY));
        panelBox (g, r);
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (12.f).withExtraKerningFactor (0.14f));
        g.drawText ("MAIN", r.withHeight (40.f), juce::Justification::centred);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto m = juce::Rectangle<float> (r.getCentreX() - 9.f + ch * 12.f, r.getY() + 48.f, 6.f, r.getHeight() - 150.f);
            g.setColour (col::bg0);
            g.fillRoundedRectangle (m, 2.f);
            const float lvl = ch == 0 ? proc.outLevelL.load() : proc.outLevelR.load();
            const float frac = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (lvl, -60.f) + 60.f) / 60.f);
            g.setColour (col::green);
            g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.f);
        }
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (10.f));
        g.drawFittedText ("Enable outputs 2-16 in your DAW to give pads their own channels.",
                          r.reduced (5.f, 0).withTop (r.getBottom() - 92.f).withHeight (84.f).toNearestInt(), juce::Justification::centred, 5);
    }
}

void ConstantineDrumsEditor::resized()
{
    kitBox.setBounds (392, 13, 360, 38);
    tabs.setBounds (790, 13, 300, 38);
    banner.setBounds (16, bannerY, 1168, bannerH);
    keys.setBounds (16, keysY, 1168, keysH);

    if (page == 0)
    {
        auto s0 = section (0), s1 = section (1), s2 = section (2);
        styles.setBounds (s0.getX() + 6, s0.getY() + 42, s0.getWidth() - 12, s0.getHeight() - 50);
        bank.setBounds (s1.getX() + 16, s1.getY() + 46, s1.getWidth() - 32, 204);
        const int ty = s1.getY() + 270;
        playBtn.setBounds (s1.getX() + 16, ty, 82, 40);
        syncDaw.setBounds (s1.getX() + 106, ty, 86, 40);
        dawTempo.setBounds (s1.getX() + 200, ty, 80, 40);
        tempo.setBounds (s1.getX() + 288, ty, 100, 40);
        vis.setBounds (s2);
        exportBtn.setBounds (s2.getRight() - 16 - 120 - 8 - 72, s2.getY() + 8, 72, 26);
        drag.setBounds (s2.getRight() - 16 - 120, s2.getY() + 8, 120, 26);
        swing.setBounds (s2.getX() + 16, s2.getBottom() - 84, 64, 62);
        humanize.setBounds (s2.getX() + 92, s2.getBottom() - 84, 64, 62);
        dynamicsP.setBounds (s2.getX() + 168, s2.getBottom() - 84, 64, 62);
    }
    else if (page == 1)
    {
        auto s0 = section (0), s1 = section (1), s2 = section (2);
        padSelect.setBounds (s0.getX() + 116, s0.getY() + 8, 210, 26);
        wave.setBounds (s0.getX() + 16, s0.getY() + 46, s0.getWidth() - 32, 176);
        const int by = s0.getY() + 252;
        mute.setBounds (s0.getX() + 16, by + 14, 34, 30);
        solo.setBounds (s0.getX() + 56, by + 14, 34, 30);
        output.setBounds (s0.getX() + 100, by + 14, 100, 30);
        int x = s0.getRight() - 16 - 3 * 72;
        for (auto* k : { &vol, &pan, &tune }) { k->setBounds (x, s0.getY() + 232, 72, 72); x += 72; }

        env.setBounds (s1.getX() + 16, s1.getY() + 46, s1.getWidth() - 32, 176);
        gate.setBounds (s1.getX() + 16, by + 14, 58, 30);
        choke.setBounds (s1.getX() + 82, by + 14, 74, 30);
        x = s1.getRight() - 16 - 4 * 66;
        for (auto* k : { &att, &dec, &cut, &rev }) { k->setBounds (x, s1.getY() + 232, 66, 72); x += 66; }

        const int cx[] = { s2.getX() + 18, s2.getX() + 120 };
        int i = 0;
        for (auto* k : { &mVol, &mDyn, &rSize, &rDamp, &rLo, &rHi })
        {
            k->setBounds (cx[i % 2], s2.getY() + 44 + (i / 2) * 96, 94, 92);
            ++i;
        }
    }
    else
    {
        for (int i = 0; i < mixer.size(); ++i)
            mixer[i]->setBounds (16 + i * 68, bannerY, 64, secY + secH - bannerY);
    }
}
