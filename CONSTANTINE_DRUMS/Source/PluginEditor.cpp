#include "PluginEditor.h"
#include "MidiExport.h"
#include "ArData.h"

using namespace ar;
using namespace ar::ui;

namespace
{
const char* patternShort[] = { "1", "2", "3", "A", "B", "C", "D", "1", "2", "3", "4", "BREAK", "END" };

juce::String U8 (const char* t) { return juce::String (juce::CharPointer_UTF8 (t)); }
juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 3); }

void panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title = {})
{
    juce::ColourGradient gr (juce::Colour (0xd8171310), r.getX(), r.getY(), juce::Colour (0xe6070605), r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, 8.f);
    juce::ColourGradient edge (col::green.withAlpha (0.55f), r.getX(), r.getY(), col::copper.withAlpha (0.18f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 1.f);
    if (title.isNotEmpty())
    {
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (13.f));
        g.drawText (title, r.reduced (14.f, 0).withHeight (34.f), juce::Justification::centredLeft);
        juce::ColourGradient ul (col::green.withAlpha (0.6f), r.getX() + 14.f, 0, col::green.withAlpha (0.f), r.getRight() - 14.f, 0, false);
        g.setGradientFill (ul);
        g.fillRect (r.getX() + 14.f, r.getY() + 33.f, r.getWidth() - 28.f, 1.f);
    }
}

void styleSlider (juce::Slider& s, juce::Slider::SliderStyle st)
{
    s.setSliderStyle (st);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setPopupDisplayEnabled (true, true, nullptr);
}
} // namespace

// =====================================================================  Knob
Knob::Knob (const juce::String& l, int size) : label (l)
{
    styleSlider (slider, juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (false, 0);
    addAndMakeVisible (slider);
    setSize (size + 16, size + 18);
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
    slider.setBounds (getLocalBounds().withTrimmedBottom (16));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (col::textDim);
    g.setFont (Fonts::get().bold (10.f));
    g.drawText (label, getLocalBounds().removeFromBottom (15), juce::Justification::centred);
}

// =====================================================================  Kits
void KitList::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    panelBox (g, r, "KITS");
    const auto& lib = Library::get();
    for (int k = 0; k < (int) lib.kits.size(); ++k)
    {
        auto row = juce::Rectangle<float> (8.f, 42.f + k * (float) rowH, r.getWidth() - 16.f, (float) rowH - 6.f);
        const bool sel = k == proc.getKit();
        if (sel)
        {
            g.setColour (col::green.withAlpha (0.10f));
            g.fillRoundedRectangle (row, 6.f);
            g.setColour (col::green);
            g.fillRoundedRectangle (row.getX(), row.getY() + 8.f, 3.f, row.getHeight() - 16.f, 1.5f);
        }
        g.setColour (sel ? col::text : col::text.withAlpha (0.8f));
        g.setFont (Fonts::get().bold (15.f));
        g.drawText (lib.kits[(size_t) k].name, row.withTrimmedLeft (14.f).withTrimmedBottom (row.getHeight() * 0.42f), juce::Justification::bottomLeft);
        g.setColour (sel ? col::green : col::textDim);
        g.setFont (Fonts::get().body (11.5f));
        g.drawText (juce::String ((int) lib.stylesOfKit (k).size()) + U8(" styles  \xc2\xb7  ") + juce::String ((int) lib.kits[(size_t) k].pads.size()) + " sounds",
                    row.withTrimmedLeft (14.f).withTrimmedTop (row.getHeight() * 0.58f), juce::Justification::topLeft);
    }
}

void KitList::mouseDown (const juce::MouseEvent& e)
{
    const int k = (e.y - 42) / rowH;
    if (e.y >= 42 && k >= 0 && k < (int) Library::get().kits.size() && k != proc.getKit())
    {
        proc.setKit (k, true);
        const auto ss = Library::get().stylesOfKit (k);
        if (! ss.empty()) proc.setStyle (ss.front());
        if (onChange) onChange();
        repaint();
    }
}

// =====================================================================  Styles
StyleList::StyleList (ConstantineDrumsProcessor& p) : proc (p)
{
    list.setModel (this);
    list.setRowHeight (31);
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
        if (rows[(size_t) i] == proc.getStyle())
        {
            if (list.getSelectedRow() != i)
            {
                list.selectRow (i, true, true);
                list.scrollToEnsureRowIsOnscreen (i);
            }
        }
    list.repaint();
    repaint();
}

void StyleList::paint (juce::Graphics& g)
{
    panelBox (g, getLocalBounds().toFloat(), "STYLES");
    const auto& lib = Library::get();
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (11.f));
    if (proc.getKit() < (int) lib.kits.size())
        g.drawFittedText (lib.kits[(size_t) proc.getKit()].description, getLocalBounds().reduced (14, 0).withTop (38).withHeight (30),
                          juce::Justification::topLeft, 2);
}

void StyleList::resized()
{
    list.setBounds (getLocalBounds().reduced (6, 0).withTrimmedTop (72).withTrimmedBottom (8));
}

void StyleList::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const auto& s = Library::get().styles[(size_t) rows[(size_t) row]];
    auto r = juce::Rectangle<float> (2.f, 1.f, (float) w - 4.f, (float) h - 2.f);
    if (selected)
    {
        g.setColour (col::green.withAlpha (0.14f));
        g.fillRoundedRectangle (r, 5.f);
        g.setColour (col::green.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 5.f, 1.f);
    }
    else if (row % 2 == 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.015f));
        g.fillRoundedRectangle (r, 5.f);
    }
    g.setColour (selected ? col::text : col::text.withAlpha (0.85f));
    g.setFont (Fonts::get().bold (13.5f));
    g.drawText (s.name, r.reduced (10.f, 0), juce::Justification::centredLeft);
    g.setColour (selected ? col::green : col::textDim);
    g.setFont (Fonts::get().body (11.5f));
    g.drawText (juce::String ((int) s.bpm) + " BPM  " + juce::String (s.num) + "/" + juce::String (s.den), r.reduced (10.f, 0),
                juce::Justification::centredRight);
}

void StyleList::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < (int) rows.size())
        proc.setStyle (rows[(size_t) row]);
}

void StyleList::listBoxItemDoubleClicked (int row, const juce::MouseEvent& e)
{
    listBoxItemClicked (row, e);
    if (! proc.player.isRunning()) proc.player.play();
}

// =====================================================================  Pattern bank
juce::Rectangle<int> PatternBank::buttonRect (int i) const
{
    const int bw = 78, step = 86, gap = 40, bh = 52;
    const int y1 = 34, y2 = 108;
    if (i <= intro3) return { 14 + i * step, y1, bw, bh };
    if (i <= mainD) return { 14 + 3 * step + gap + (i - mainA) * step, y1, bw, bh };
    if (i <= fill4) return { 14 + (i - fill1) * step, y2, bw, bh };
    if (i == breakSlot) return { 14 + 4 * step + gap, y2, bw + 14, bh };
    return { 14 + 5 * step + gap + 22, y2, bw + 14, bh };
}

int PatternBank::hit (juce::Point<int> p) const
{
    for (int i = 0; i < numPatterns; ++i)
        if (buttonRect (i).contains (p)) return i;
    return -1;
}

void PatternBank::paint (juce::Graphics& g)
{
    panelBox (g, getLocalBounds().toFloat());
    auto label = [&] (const juce::String& t, int x, int y) {
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (11.5f));
        g.drawText (t, x, y, 200, 16, juce::Justification::centredLeft);
    };
    label ("INTRO", 16, 14);
    label ("MAIN", buttonRect (mainA).getX() + 2, 14);
    label ("FILL", 16, 88);
    label ("BREAK", buttonRect (breakSlot).getX() + 2, 88);
    label ("ENDING", buttonRect (ending).getX() + 2, 88);

    const int cur = proc.player.currentPattern(), q = proc.player.queuedPattern();
    const bool run = proc.player.isRunning();
    for (int i = 0; i < numPatterns; ++i)
    {
        auto r = buttonRect (i).toFloat();
        const bool isCur = i == cur, isQ = i == q;
        const auto& eng = Skin::get().engrave;
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addRoundedRectangle (r, 6.f);
            g.reduceClipRegion (clip);
            if (eng.isValid())
            {
                // a zoomed piece of the engraving, a different one on every plate
                const int sw = (int) (r.getWidth() * 2.4f), sh = (int) (r.getHeight() * 2.4f);
                const int sx = (i * 137) % juce::jmax (1, eng.getWidth() - sw), sy = (i * 71) % juce::jmax (1, eng.getHeight() - sh);
                g.drawImage (eng, (int) r.getX(), (int) r.getY(), (int) r.getWidth(), (int) r.getHeight(), sx, sy, sw, sh);
            }
            if (isCur)
            {
                juce::ColourGradient gr (col::gold.withAlpha (0.45f), r.getX(), r.getY(), col::green.withAlpha (0.25f), r.getX(), r.getBottom(), false);
                g.setGradientFill (gr);
                g.fillRect (r);
            }
            else
            {
                g.setColour (juce::Colours::black.withAlpha (0.74f));
                g.fillRect (r);
            }
        }
        if (isCur)
        {
            g.setColour (col::green.withAlpha (run ? 0.5f : 0.28f));
            g.drawRoundedRectangle (r.expanded (2.5f), 8.f, 2.f);
        }
        g.setColour (isCur ? col::gold : col::green.withAlpha (0.45f));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
        if (isQ && (blink / 6) % 2 == 0)
        {
            g.setColour (col::gold);
            g.drawRoundedRectangle (r.expanded (1.f), 6.f, 2.f);
        }
        const bool word = patternShort[i][1] != 0;
        g.setFont (Fonts::get().title (word ? 14.f : 24.f));
        if (isCur)
        {
            g.setColour (juce::Colours::black.withAlpha (0.62f));
            g.fillEllipse (r.withSizeKeepingCentre (word ? r.getWidth() - 10.f : 40.f, 34.f));
        }
        g.setColour (isCur ? col::gold : col::text);
        g.drawText (patternShort[i], r, juce::Justification::centred);
    }

}

void PatternBank::mouseDown (const juce::MouseEvent& e)
{
    const int i = hit (e.getPosition());
    if (i >= 0) { proc.selectPattern (i); repaint(); }
}

void PatternBank::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = hit (e.getPosition());
    if (i >= 0 && ! proc.player.isRunning()) { proc.selectPattern (i); proc.player.play(); }
}

// =====================================================================  Visualizer
void Visualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    panelBox (g, bounds);
    const auto& lib = Library::get();
    const auto& st = lib.styles[(size_t) proc.getStyle()];
    const int cur = proc.player.currentPattern();
    const auto& P = st.patterns[(size_t) juce::jlimit (0, (int) st.patterns.size() - 1, cur)];
    const auto& kit = lib.kits[(size_t) st.kit];

    std::vector<int> used;
    for (auto& n : P.notes)
        if (std::find (used.begin(), used.end(), n.pad) == used.end()) used.push_back (n.pad);
    std::sort (used.begin(), used.end());

    auto head = bounds.reduced (14.f, 0).withHeight (34.f);
    g.setColour (col::gold);
    g.setFont (Fonts::get().title (13.f));
    g.drawText (st.name.toUpperCase() + U8("  \xc2\xb7  ") + P.name.toUpperCase() + (proc.player.isRunning() ? "" : U8("  \xc2\xb7  STOPPED")), head, juce::Justification::centredLeft);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (11.5f));
    const double bars = P.lengthTicks / (lib.ppq * st.barQuarters());
    if (proc.player.queuedPattern() >= 0)
    {
        g.setColour (col::gold);
        g.drawText (U8("NEXT: ") + st.patterns[(size_t) proc.player.queuedPattern()].name.toUpperCase(), head.withTrimmedRight (170.f), juce::Justification::centredRight);
        g.setColour (col::textDim);
    }
    g.drawText (juce::String (bars, bars == std::floor (bars) ? 0 : 1) + (bars > 1.01 ? " bars" : " bar") + U8("  \xc2\xb7  ") + juce::String ((int) P.notes.size()) + " notes",
                head, juce::Justification::centredRight);

    auto area = bounds.reduced (12.f).withTrimmedTop (30.f);
    const float nameW = 118.f;
    auto grid = area.withTrimmedLeft (nameW);
    const int rowsN = juce::jmax (1, (int) used.size());
    const float rowH = juce::jmin (40.f, grid.getHeight() / (float) rowsN);
    grid = grid.withHeight (rowH * rowsN);
    g.setColour (col::bg0.withAlpha (0.6f));
    g.fillRoundedRectangle (grid.expanded (2.f), 4.f);

    const double len = juce::jmax (1, P.lengthTicks);
    const double beatTicks = st.den == 8 ? lib.ppq * 1.5 : lib.ppq;
    const double barTicks = lib.ppq * st.barQuarters();
    const double stepTicks = st.den == 8 && st.num == 12 ? lib.ppq / 2.0 : lib.ppq / 4.0;
    auto xOf = [&] (double t) { return grid.getX() + (float) (t / len) * grid.getWidth(); };
    for (double t = 0; t < len; t += stepTicks)
    {
        const bool barL = std::fmod (t, barTicks) < 1e-6, beatL = std::fmod (t, beatTicks) < 1e-6;
        g.setColour (barL ? col::gold.withAlpha (0.45f) : beatL ? col::line.brighter (0.35f) : col::line.withAlpha (0.5f));
        g.fillRect (xOf (t), grid.getY(), barL ? 1.5f : 1.f, grid.getHeight());
    }
    for (int r = 0; r < rowsN; ++r)
    {
        const float y = grid.getY() + r * rowH;
        if (r > 0) { g.setColour (col::line.withAlpha (0.5f)); g.fillRect (grid.getX(), y, grid.getWidth(), 1.f); }
        if (r < (int) used.size())
        {
            const int pad = used[(size_t) r];
            g.setColour (col::text.withAlpha (0.85f));
            g.setFont (Fonts::get().bold (11.5f));
            g.drawText (pad < (int) kit.pads.size() ? kit.pads[(size_t) pad].name : juce::String(), juce::Rectangle<float> (area.getX(), y, nameW - 26.f, rowH),
                        juce::Justification::centredLeft);
            g.setColour (col::textDim);
            g.setFont (Fonts::get().body (10.f));
            g.drawText (noteName (firstPadNote + pad), juce::Rectangle<float> (area.getX() + nameW - 30.f, y, 26.f, rowH), juce::Justification::centredRight);
        }
    }
    const float stepW = (float) (stepTicks / len) * grid.getWidth();
    const double pos = proc.player.isRunning() ? proc.player.positionTicks() : -1.0;
    for (auto& n : P.notes)
    {
        const auto it = std::find (used.begin(), used.end(), n.pad);
        const int r = (int) (it - used.begin());
        const float x = xOf (n.tick);
        const float w = juce::jmax (3.f, stepW * 0.72f);
        auto nr = juce::Rectangle<float> (x + 1.f, grid.getY() + r * rowH + 3.f, w, rowH - 6.f);
        const float v = n.velocity / 127.f;
        const bool lit = pos >= n.tick && pos < n.tick + stepTicks * 1.5;
        juce::Colour c = n.velocity >= 112 ? col::gold : col::greenDim.interpolatedWith (col::green, v);
        if (lit) { g.setColour (c.withAlpha (0.35f)); g.fillRoundedRectangle (nr.expanded (3.f), 4.f); c = c.brighter (0.5f); }
        g.setColour (c.withAlpha (0.35f + 0.65f * v));
        g.fillRoundedRectangle (nr, 2.5f);
    }
    if (pos >= 0)
    {
        const float x = xOf (pos);
        g.setColour (col::text.withAlpha (0.85f));
        g.fillRect (x, grid.getY() - 4.f, 1.5f, grid.getHeight() + 8.f);
        g.setColour (col::green.withAlpha (0.12f));
        g.fillRect (grid.getX(), grid.getY(), x - grid.getX(), grid.getHeight());
    }
}

// =====================================================================  Drag MIDI
void DragMidi::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool over = isMouseOver();
    juce::ColourGradient gr (col::gold.withAlpha (over ? 0.95f : 0.85f), r.getX(), r.getY(), col::goldDim, r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    // MIDI file glyph
    auto icon = r.removeFromLeft (r.getHeight()).reduced (12.f);
    g.setColour (col::bg0);
    g.drawRoundedRectangle (icon, 2.f, 1.6f);
    for (int i = 0; i < 3; ++i)
        g.fillRect (icon.getX() + 4.f, icon.getY() + 5.f + i * 5.f, icon.getWidth() - 8.f, 1.6f);
    g.setFont (Fonts::get().bold (14.f));
    g.drawText (dragging ? "DROP IN YOUR DAW" : "DRAG MIDI", r.withTrimmedRight (18.f), juce::Justification::centred);
}

void DragMidi::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    repaint();
    auto* ed = findParentComponentOfClass<ConstantineDrumsEditor>();
    juce::ignoreUnused (ed);
    const double tempo = proc.followTempo.load() ? proc.player.currentTempo() : proc.ownTempo.load();
    const auto file = MidiExport::writeTemp (proc.getStyle(), proc.player.currentPattern(),
                                             proc.apvts.getRawParameterValue ("humanize")->load(), tempo);
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                                [this] { dragging = false; repaint(); });
}

// =====================================================================  Tempo
void TempoBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (col::bg0);
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (col::line.brighter (0.15f));
    g.drawRoundedRectangle (r, 6.f, 1.f);
    const bool host = proc.followTempo.load();
    const double t = host ? proc.player.currentTempo() : proc.ownTempo.load();
    g.setColour (host ? col::textDim : col::green);
    g.setFont (Fonts::get().bold (22.f));
    g.drawText (juce::String (t, 1), r.withTrimmedBottom (14.f), juce::Justification::centred);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (10.f));
    g.drawText (host ? "BPM (DAW)" : "BPM", r.withTrimmedTop (r.getHeight() - 18.f), juce::Justification::centred);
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

// =====================================================================  Pads
juce::Rectangle<float> PadGrid::padRect (int i) const
{
    const int rows = (numPads + cols - 1) / cols;
    const float gap = cols == 16 ? 5.f : 10.f;
    const float w = (getWidth() - gap * (cols - 1)) / (float) cols;
    const float h = (getHeight() - gap * (rows - 1)) / (float) rows;
    const int c = i % cols, r = cols == 4 ? 3 - i / cols : i / cols; // 4x4: pad 1 bottom left like a drum machine
    return { c * (w + gap), r * (h + gap), w, h };
}

void PadGrid::tick()
{
    bool any = false;
    for (int i = 0; i < numPads; ++i)
    {
        const int h = proc.engine.padHits[(size_t) i].load();
        if (h != lastHits[(size_t) i]) { lastHits[(size_t) i] = h; glow[(size_t) i] = 1.f; any = true; }
        else if (glow[(size_t) i] > 0.f) { glow[(size_t) i] = juce::jmax (0.f, glow[(size_t) i] - 0.09f); any = true; }
    }
    if (any) repaint();
}

void PadGrid::paint (juce::Graphics& g)
{
    const auto& lib = Library::get();
    const auto& kit = lib.kits[(size_t) proc.getKit()];
    const bool big = cols == 4;
    const auto& head = Skin::get().pad;
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    for (int i = 0; i < numPads; ++i)
    {
        auto r = padRect (i);
        const bool exists = i < (int) kit.pads.size();
        const float gl = glow[(size_t) i];
        if (big)
        {
            juce::ColourGradient gr (juce::Colour (0xc0161210), r.getX(), r.getY(), juce::Colour (0xd8060505), r.getX(), r.getBottom(), false);
            g.setGradientFill (gr);
            g.fillRoundedRectangle (r, 10.f);
            g.setColour (i == selected ? col::gold : col::green.withAlpha (0.25f));
            g.drawRoundedRectangle (r.reduced (0.5f), 10.f, i == selected ? 1.6f : 1.f);
        }
        // the drum head
        const float d = big ? juce::jmin (r.getWidth() - 24.f, r.getHeight() - 44.f) : juce::jmin (r.getWidth() - 10.f, r.getHeight() - 18.f);
        auto c = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + (big ? 10.f : 2.f) + d * 0.5f });
        if (! exists)
        {
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillEllipse (c);
            g.setColour (col::line);
            g.drawEllipse (c, 1.f);
            continue;
        }
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (c.translated (0.f, big ? 4.f : 2.f));
        if (gl > 0.f)
        {
            juce::ColourGradient halo (col::green.withAlpha (0.7f * gl), c.getCentreX(), c.getCentreY(), col::green.withAlpha (0.f),
                                       c.getCentreX(), c.getY() - d * 0.25f, true);
            g.setGradientFill (halo);
            g.fillEllipse (c.expanded (d * 0.22f));
        }
        if (head.isValid())
            g.drawImage (head, c, juce::RectanglePlacement::stretchToFit);
        {
            // each family gets its own skin: bendir lighter, tar copper, big drums darker, drum kit and iron in steel
            const auto& role = kit.pads[(size_t) i].role;
            juce::Colour tint = juce::Colours::transparentBlack;
            if (role.startsWith ("bendir")) tint = juce::Colour (0x40fff4dc);
            else if (role.startsWith ("tar")) tint = juce::Colour (0x38c97a50);
            else if (role.startsWith ("tbel") || role.startsWith ("guellal") || role == "tinde") tint = juce::Colour (0x50000000);
            else if (role.startsWith ("conga") || role == "wood") tint = juce::Colour (0x3a5a2a10);
            else if (role.startsWith ("karkabou") || role == "zil" || role == "crash" || role.contains ("hat") || role == "shaker"
                     || role.startsWith ("kick") || role == "snare" || role == "rim" || role == "trapclap")
                tint = juce::Colour (0x7a8f969c);
            else if (role.startsWith ("clap")) tint = juce::Colour (0x30f0d6b0);
            if (! tint.isTransparent())
            {
                g.setColour (tint);
                g.fillEllipse (c.reduced (d * 0.085f));
            }
        }
        if (gl > 0.f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.28f * gl));
            g.fillEllipse (c.reduced (d * 0.09f));
        }
        if (! big)
        {
            g.setColour (col::text.withAlpha (0.9f));
            g.setFont (Fonts::get().bold (9.5f));
            g.drawFittedText (kit.pads[(size_t) i].name, juce::Rectangle<float> (r.getX(), c.getBottom() + 1.f, r.getWidth(), 14.f).toNearestInt(),
                              juce::Justification::centred, 1, 0.7f);
            continue;
        }
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (13.5f));
        g.drawFittedText (kit.pads[(size_t) i].name.toUpperCase(), juce::Rectangle<float> (r.getX() + 6.f, r.getBottom() - 30.f, r.getWidth() - 12.f, 22.f).toNearestInt(),
                          juce::Justification::centred, 1, 0.75f);
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (10.5f));
        g.drawText (juce::String (i + 1), r.reduced (10.f, 8.f), juce::Justification::topLeft);
        g.drawText (noteName (firstPadNote + i), r.reduced (10.f, 8.f), juce::Justification::topRight);
    }
}

void PadGrid::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < numPads; ++i)
        if (padRect (i).contains (e.position))
        {
            const float rel = 1.f - (e.position.y - padRect (i).getY()) / padRect (i).getHeight();
            proc.auditionPad (i, juce::jlimit (30, 127, (int) (60 + 67 * rel)));
            if (onSelect) onSelect (i);
            selected = i;
            repaint();
            return;
        }
}

// =====================================================================  Keyboard
namespace
{
const char* patternKey[] = { "I1", "I2", "I3", "A", "B", "C", "D", "F1", "F2", "F3", "F4", "BR", "END" };
int whiteIndex (int n) { static const int w[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; return (n / 12) * 7 + w[n % 12]; }
}

juce::Rectangle<float> Keyboard::keyRect (int n) const
{
    const float top = 20.f;
    const int whites = whiteIndex (hi) - whiteIndex (lo) + 1;
    const float ww = getWidth() / (float) whites, h = getHeight() - top;
    const float x = (whiteIndex (n) - whiteIndex (lo)) * ww;
    if (! isBlack (n))
        return { x, top, ww, h };
    const float bw = ww * 0.62f;
    return { x + ww - bw * 0.5f, top, bw, h * 0.6f };
}

int Keyboard::keyAt (juce::Point<float> p) const
{
    for (int n = lo; n <= hi; ++n)
        if (isBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = lo; n <= hi; ++n)
        if (! isBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void Keyboard::tick (int blink)
{
    blinkCount = blink;
    for (int i = 0; i < numPads; ++i)
    {
        const int h = proc.engine.padHits[(size_t) i].load();
        if (h != lastHits[(size_t) i]) { lastHits[(size_t) i] = h; glow[(size_t) i] = 1.f; }
        else glow[(size_t) i] = juce::jmax (0.f, glow[(size_t) i] - 0.1f);
    }
    repaint();
}

void Keyboard::paint (juce::Graphics& g)
{
    const auto& lib = Library::get();
    const auto& kit = lib.kits[(size_t) proc.getKit()];
    const int cur = proc.player.currentPattern(), q = proc.player.queuedPattern();
    const bool run = proc.player.isRunning();

    // zone titles above the keys
    auto zone = [&] (int a, int b, const juce::String& t, juce::Colour c) {
        auto r = keyRect (a).getUnion (keyRect (b)).withY (0).withHeight (16.f);
        g.setColour (c.withAlpha (0.8f));
        g.fillRect (r.getX() + 2.f, 14.f, r.getWidth() - 4.f, 1.5f);
        g.setFont (Fonts::get().title (11.f));
        g.drawText (t, r.withHeight (13.f), juce::Justification::centred);
    };
    zone (firstPatternNote, firstPatternNote + numPatterns - 1, "PATTERNS", col::copper);
    zone (firstPadNote, firstPadNote + numPads - 1, U8("PADS  \xc2\xb7  ") + kit.name.toUpperCase() + " KIT", col::green);

    auto padOf = [&] (int n) { return n >= firstPadNote && n < firstPadNote + numPads ? n - firstPadNote : -1; };
    auto patOf = [&] (int n) { return n >= firstPatternNote && n < firstPatternNote + numPatterns ? n - firstPatternNote : -1; };

    for (int pass = 0; pass < 2; ++pass)
        for (int n = lo; n <= hi; ++n)
        {
            const bool black = isBlack (n);
            if ((pass == 0) == black) continue;
            auto r = keyRect (n).reduced (black ? 0.f : 0.8f, 0.f);
            const int pad = padOf (n), pat = patOf (n);
            const bool usedPad = pad >= 0 && pad < (int) kit.pads.size();
            float lit = usedPad ? glow[(size_t) pad] : 0.f;
            if (pat >= 0 && pat == cur) lit = juce::jmax (lit, run ? 0.75f : 0.45f);
            if (pat >= 0 && pat == q && (blinkCount / 6) % 2 == 0) lit = juce::jmax (lit, 0.6f);
            const auto accent = pat >= 0 ? col::copper : col::green;

            if (! black)
            {
                // ivory key with a soft shadow at the top
                juce::ColourGradient gr (juce::Colour (0xfff3ead6), r.getX(), r.getY(), juce::Colour (0xffcbbd9d), r.getX(), r.getBottom(), false);
                if (pad < 0 && pat < 0) gr = juce::ColourGradient (juce::Colour (0xffcfc6b2), r.getX(), r.getY(), juce::Colour (0xffa99c80), r.getX(), r.getBottom(), false);
                g.setGradientFill (gr);
                g.fillRoundedRectangle (r.withTrimmedTop (-4.f), 4.f);
                if (lit > 0.f)
                {
                    juce::ColourGradient hl (accent.withAlpha (0.25f * lit), r.getX(), r.getY(), accent.withAlpha (0.85f * lit), r.getX(), r.getBottom(), false);
                    g.setGradientFill (hl);
                    g.fillRoundedRectangle (r.withTrimmedTop (-4.f), 4.f);
                }
                g.setColour (juce::Colours::black.withAlpha (0.35f));
                g.fillRect (r.getX(), r.getY(), r.getWidth(), 5.f);
                g.setColour (juce::Colour (0xff6d5a3c));
                g.drawRoundedRectangle (r.withTrimmedTop (-4.f), 4.f, 0.8f);
                if (pat >= 0 || usedPad)
                {
                    g.setColour (accent.darker (0.35f));
                    g.fillRect (r.getX() + 3.f, r.getBottom() - 4.f, r.getWidth() - 6.f, 2.f);
                }
                g.setColour (juce::Colour (0xff2a2014));
                if (pat >= 0)
                {
                    g.setFont (Fonts::get().bold (10.f));
                    g.drawText (patternKey[pat], r.withTrimmedBottom (7.f).withTop (r.getBottom() - 24.f), juce::Justification::centred);
                }
                else if (usedPad)
                {
                    g.setFont (Fonts::get().bold (10.f));
                    g.drawText (juce::String (pad + 1), r.withTrimmedBottom (7.f).withTop (r.getBottom() - 24.f), juce::Justification::centred);
                }
                if (n % 12 == 0)
                {
                    g.setColour (juce::Colour (0xff7a6848));
                    g.setFont (Fonts::get().body (8.5f));
                    g.drawText (noteName (n), r.withTrimmedBottom (24.f).withTop (r.getBottom() - 38.f), juce::Justification::centred);
                }
            }
            else
            {
                juce::ColourGradient gr (juce::Colour (0xff2a241d), r.getX(), r.getY(), juce::Colour (0xff050403), r.getX(), r.getBottom(), false);
                g.setGradientFill (gr);
                g.fillRoundedRectangle (r, 3.f);
                g.setColour (col::green.withAlpha (0.35f));
                g.drawRoundedRectangle (r, 3.f, 0.8f);
                g.setColour (juce::Colours::white.withAlpha (0.08f));
                g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.2f, 3.f).withHeight (r.getHeight() * 0.55f), 2.f);
                if (lit > 0.f)
                {
                    g.setColour (accent.withAlpha (0.75f * lit));
                    g.fillRoundedRectangle (r.reduced (1.5f), 3.f);
                }
                if (pat >= 0 || usedPad)
                {
                    g.setColour (lit > 0.3f ? col::bg0 : accent);
                    g.setFont (Fonts::get().bold (9.f));
                    g.drawText (pat >= 0 ? juce::String (patternKey[pat]) : juce::String (pad + 1), r.withTop (r.getBottom() - 18.f), juce::Justification::centred);
                }
            }
        }
}

void Keyboard::mouseDown (const juce::MouseEvent& e)
{
    const int n = keyAt (e.position);
    if (n < 0) return;
    if (n >= firstPatternNote && n < firstPatternNote + numPatterns)
        proc.selectPattern (n - firstPatternNote);
    else if (n >= firstPadNote && n < firstPadNote + numPads)
    {
        const auto r = keyRect (n);
        const float rel = juce::jlimit (0.f, 1.f, (e.position.y - r.getY()) / r.getHeight());
        proc.auditionPad (n - firstPadNote, juce::jlimit (40, 127, (int) (50 + 77 * rel)));
    }
}

// =====================================================================  Waveform
void Waveform::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg0);
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
    const auto& lib = Library::get();
    const auto& kit = lib.kits[(size_t) proc.getKit()];
    if (pad >= (int) kit.pads.size() || kit.pads[(size_t) pad].sound < 0) return;
    const auto& snd = lib.sounds[(size_t) kit.pads[(size_t) pad].sound];
    if (snd.layers.empty()) return;
    const auto& buf = snd.layers.back().front();
    const float* d = buf.getReadPointer (0);
    const int n = buf.getNumSamples();
    auto area = r.reduced (10.f, 12.f);
    const float mid = area.getCentreY();
    g.setColour (col::line);
    g.fillRect (area.getX(), mid, area.getWidth(), 1.f);
    juce::Path p;
    const int W = (int) area.getWidth();
    float peakAll = 0.0001f;
    for (int i = 0; i < n; ++i) peakAll = juce::jmax (peakAll, std::abs (d[i]));
    for (int x = 0; x < W; ++x)
    {
        const int a = (int) ((double) x / W * n), b = juce::jmin (n, (int) ((double) (x + 1) / W * n) + 1);
        float pk = 0.f;
        for (int i = a; i < b; ++i) pk = juce::jmax (pk, std::abs (d[i]));
        const float h = pk / peakAll * area.getHeight() * 0.48f;
        p.addRectangle (area.getX() + x, mid - h, 1.f, juce::jmax (1.f, 2.f * h));
    }
    juce::ColourGradient gr (col::green, area.getX(), area.getY(), col::gold, area.getRight(), area.getY(), false);
    g.setGradientFill (gr);
    g.fillPath (p);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (10.5f));
    int files = 0;
    for (auto& l : snd.layers) files += (int) l.size();
    g.drawText (juce::String ((int) snd.layers.size()) + U8(" velocity layers  \xc2\xb7  ") + juce::String (files) + U8(" samples  \xc2\xb7  ")
                    + juce::String (n / libraryRate, 2) + " s",
                r.reduced (10.f, 6.f), juce::Justification::bottomRight);
}

// =====================================================================  Pad panel
PadPanel::PadPanel (ConstantineDrumsProcessor& p) : proc (p), wave (p)
{
    addAndMakeVisible (wave);
    for (auto* k : { &vol, &pan, &tune, &att, &dec, &cut, &rev, &rSize, &rDamp, &rLo, &rHi, &dynamics })
        addAndMakeVisible (*k);
    for (auto* b : { &mute, &solo, &gate })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    mute.getProperties().set ("gold", true);
    output.addItemList (ConstantineDrumsProcessor::outputNames, 1);
    choke.addItemList (ConstantineDrumsProcessor::chokeNames, 1);
    addAndMakeVisible (output);
    addAndMakeVisible (choke);
    rSize.attach (proc.apvts, "rev_size");
    rDamp.attach (proc.apvts, "rev_damp");
    rLo.attach (proc.apvts, "rev_lowcut");
    rHi.attach (proc.apvts, "rev_highcut");
    dynamics.attach (proc.apvts, "dynamics");
    setPad (0);
}

void PadPanel::setPad (int p)
{
    pad = p;
    wave.pad = p;
    auto& s = proc.apvts;
    vol.attach (s, ConstantineDrumsProcessor::pid (p, "vol"));
    pan.attach (s, ConstantineDrumsProcessor::pid (p, "pan"));
    tune.attach (s, ConstantineDrumsProcessor::pid (p, "tune"));
    att.attach (s, ConstantineDrumsProcessor::pid (p, "att"));
    dec.attach (s, ConstantineDrumsProcessor::pid (p, "dec"));
    cut.attach (s, ConstantineDrumsProcessor::pid (p, "cut"));
    rev.attach (s, ConstantineDrumsProcessor::pid (p, "rev"));
    muteA.reset(); soloA.reset(); gateA.reset(); outA.reset(); chokeA.reset();
    muteA = std::make_unique<APVTS::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (p, "mute"), mute);
    soloA = std::make_unique<APVTS::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (p, "solo"), solo);
    gateA = std::make_unique<APVTS::ButtonAttachment> (s, ConstantineDrumsProcessor::pid (p, "gate"), gate);
    outA = std::make_unique<APVTS::ComboBoxAttachment> (s, ConstantineDrumsProcessor::pid (p, "out"), output);
    chokeA = std::make_unique<APVTS::ComboBoxAttachment> (s, ConstantineDrumsProcessor::pid (p, "choke"), choke);
    repaint();
    wave.repaint();
}

void PadPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    panelBox (g, r.withHeight (400.f));
    panelBox (g, r.withTrimmedTop (412.f), U8("ROOM REVERB  \xc2\xb7  MAIN OUTPUT"));
    const auto& lib = Library::get();
    const auto& kit = lib.kits[(size_t) proc.getKit()];
    g.setColour (col::gold);
    g.setFont (Fonts::get().title (24.f));
    g.drawText (proc.padName (pad).toUpperCase(), 18, 12, 420, 32, juce::Justification::centredLeft);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().body (12.f));
    juce::String sub = "Pad " + juce::String (pad + 1) + U8("  \xc2\xb7  note ") + noteName (firstPadNote + pad);
    if (pad < (int) kit.pads.size() && kit.pads[(size_t) pad].sound >= 0)
        sub += U8("  \xc2\xb7  ") + kit.name + " kit";
    g.drawText (sub, 18, 42, 420, 18, juce::Justification::centredLeft);
    g.setFont (Fonts::get().bold (10.f));
    g.drawText ("OUTPUT", output.getBounds().translated (0, -16).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("CHOKE GROUP", choke.getBounds().translated (0, -16).withHeight (14), juce::Justification::centredLeft);
}

void PadPanel::resized()
{
    wave.setBounds (16, 70, getWidth() - 32, 140);
    int x = 14;
    for (auto* k : { &vol, &pan, &tune, &att, &dec, &cut, &rev })
    {
        k->setBounds (x, 224, 84, 92);
        x += 86;
    }
    mute.setBounds (20, 340, 90, 36);
    solo.setBounds (118, 340, 90, 36);
    gate.setBounds (216, 340, 90, 36);
    output.setBounds (340, 346, 120, 28);
    choke.setBounds (478, 346, 120, 28);
    x = 20;
    for (auto* k : { &rSize, &rDamp, &rLo, &rHi, &dynamics })
    {
        k->setBounds (x, 462, 84, 92);
        x += 96;
        if (k == &rHi) x += 40;
    }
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
    mute.getProperties().set ("gold", true);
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
    panelBox (g, r);
    const bool exists = pad < proc.padCount();
    g.setColour (exists ? col::text : col::textDim.withAlpha (0.5f));
    g.setFont (Fonts::get().bold (10.5f));
    g.drawFittedText (exists ? proc.padName (pad) : "-", getLocalBounds().reduced (4, 0).withTop (6).withHeight (28), juce::Justification::centred, 2, 0.8f);
    g.setColour (col::gold);
    g.setFont (Fonts::get().title (11.f));
    g.drawText (juce::String (pad + 1), getLocalBounds().withTop (getHeight() - 22).withHeight (18), juce::Justification::centred);
    g.setColour (col::textDim);
    g.setFont (Fonts::get().bold (8.5f));
    g.drawText ("PAN", pan.getBounds().translated (0, pan.getHeight() - 4).withHeight (10), juce::Justification::centred);
    g.drawText ("REVERB", send.getBounds().translated (0, send.getHeight() - 4).withHeight (10), juce::Justification::centred);
    // meter next to the fader
    auto m = juce::Rectangle<float> ((float) fader.getRight() - 2.f, (float) fader.getY() + 6.f, 5.f, (float) fader.getHeight() - 12.f);
    g.setColour (col::bg0);
    g.fillRoundedRectangle (m, 2.f);
    const float db = juce::Decibels::gainToDecibels (meter, -60.f);
    const float frac = juce::jlimit (0.f, 1.f, (db + 60.f) / 63.f);
    auto lit = m.withTop (m.getBottom() - m.getHeight() * frac);
    juce::ColourGradient gr (col::gold, m.getX(), m.getY(), col::green, m.getX(), m.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (lit, 2.f);
}

void MixerStrip::resized()
{
    const int w = getWidth();
    output.setBounds (5, 38, w - 10, 22);
    pan.setBounds (w / 2 - 19, 66, 38, 38);
    send.setBounds (w / 2 - 19, 118, 38, 38);
    fader.setBounds (w / 2 - 20, 172, 34, getHeight() - 172 - 70);
    mute.setBounds (5, getHeight() - 62, w / 2 - 7, 24);
    solo.setBounds (w / 2 + 2, getHeight() - 62, w / 2 - 7, 24);
}

// =====================================================================  Editor
ConstantineDrumsEditor::ConstantineDrumsEditor (ConstantineDrumsProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (ArData::logo_png, ArData::logo_pngSize);

    for (auto* t : { &tabPlayer, &tabKit, &tabMixer })
    {
        t->setRadioGroupId (77);
        t->setClickingTogglesState (true);
        addAndMakeVisible (*t);
    }
    tabPlayer.onClick = [this] { showPage (0); };
    tabKit.onClick = [this] { showPage (1); };
    tabMixer.onClick = [this] { showPage (2); };
    masterKnob.attach (proc.apvts, "master");
    addAndMakeVisible (masterKnob);

    kits.onChange = [this] { refreshAll(); };
    for (auto* c : { (juce::Component*) &kits, (juce::Component*) &styles, (juce::Component*) &bank, (juce::Component*) &vis,
                     (juce::Component*) &drag, (juce::Component*) &tempo, (juce::Component*) &playBtn, (juce::Component*) &syncDaw,
                     (juce::Component*) &dawTempo, (juce::Component*) &exportBtn, (juce::Component*) &swing,
                     (juce::Component*) &humanize, (juce::Component*) &dynamics, (juce::Component*) &keys,
                     (juce::Component*) &pads, (juce::Component*) &padPanel })
        addChildComponent (*c);
    for (int i = 0; i < numPads; ++i)
        addChildComponent (mixer.add (new MixerStrip (proc, i)));

    swing.attach (proc.apvts, "swing");
    humanize.attach (proc.apvts, "humanize");
    dynamics.attach (proc.apvts, "dynamics");
    syncDaw.setClickingTogglesState (true);
    dawTempo.setClickingTogglesState (true);
    syncDaw.setToggleState (proc.followTransport.load(), juce::dontSendNotification);
    dawTempo.setToggleState (proc.followTempo.load(), juce::dontSendNotification);
    syncDaw.onClick = [this] { proc.followTransport = syncDaw.getToggleState(); };
    dawTempo.onClick = [this] { proc.followTempo = dawTempo.getToggleState(); tempo.repaint(); };
    playBtn.onClick = [this] { proc.player.togglePlay(); };
    playBtn.getProperties().set ("gold", true);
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
    pads.onSelect = [this] (int i) { padPanel.setPad (i); };

    setSize (1200, headerH + 22 + 616 + 10 + 104 + 12);
    showPage (0);
    startTimerHz (30);
}

ConstantineDrumsEditor::~ConstantineDrumsEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ConstantineDrumsEditor::showPage (int p)
{
    page = p;
    (p == 0 ? tabPlayer : p == 1 ? tabKit : tabMixer).setToggleState (true, juce::dontSendNotification);
    for (auto* c : { (juce::Component*) &kits, (juce::Component*) &styles, (juce::Component*) &bank, (juce::Component*) &vis,
                     (juce::Component*) &drag, (juce::Component*) &tempo, (juce::Component*) &playBtn, (juce::Component*) &syncDaw,
                     (juce::Component*) &dawTempo, (juce::Component*) &exportBtn, (juce::Component*) &swing,
                     (juce::Component*) &humanize, (juce::Component*) &dynamics })
        c->setVisible (p == 0);
    keys.setVisible (true);
    pads.setVisible (p == 1);
    padPanel.setVisible (p == 1);
    for (auto* m : mixer) m->setVisible (p == 2);
    resized();
    repaint();
}

void ConstantineDrumsEditor::refreshAll()
{
    shownKit = proc.getKit();
    shownStyle = proc.getStyle();
    styles.refresh();
    kits.repaint();
    bank.repaint();
    vis.repaint();
    keys.repaint();
    pads.repaint();
    padPanel.setPad (padPanel.pad);
    for (auto* m : mixer) m->repaint();
}

void ConstantineDrumsEditor::timerCallback()
{
    if (shownKit != proc.getKit() || shownStyle != proc.getStyle())
        refreshAll();
    bank.blink++;
    if (page == 0)
    {
        bank.repaint();
        vis.repaint();
        tempo.repaint();
        playBtn.setButtonText (proc.player.isRunning() ? "STOP" : "PLAY");
        playBtn.setToggleState (proc.player.isRunning(), juce::dontSendNotification);
    }
    keys.tick (bank.blink);
    pads.tick();
    if (page == 2)
        for (int i = 0; i < numPads; ++i)
        {
            auto* m = mixer[i];
            const float lvl = proc.engine.padLevel[(size_t) i].load();
            if (std::abs (lvl - m->meter) > 0.0005f) { m->meter = lvl; m->repaint(); }
        }
    repaint (getWidth() - 60, 30, 60, 60);
}

void ConstantineDrumsEditor::paint (juce::Graphics& g)
{
    // background: dark engraved dinanderie, vignette
    const auto& skin = Skin::get();
    g.fillAll (col::bg0);
    if (skin.texture.isValid())
        g.drawImage (skin.texture, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    juce::ColourGradient vig (juce::Colours::transparentBlack, (float) getWidth() * 0.5f, (float) getHeight() * 0.5f,
                              juce::Colours::black.withAlpha (0.75f), 0.f, 0.f, true);
    g.setGradientFill (vig);
    g.fillRect (getLocalBounds());

    // header: the Sidi M'Cid bridge of Constantine at night
    const float H = (float) headerH;
    if (skin.header.isValid())
        g.drawImage (skin.header, juce::Rectangle<float> (0, 0, (float) getWidth(), H), juce::RectanglePlacement::fillDestination);
    if (skin.engrave.isValid())
    {
        auto band = juce::Rectangle<float> (0, H, (float) getWidth(), 8.f);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (band.toNearestInt());
        g.drawImage (skin.engrave, band, juce::RectanglePlacement::fillDestination);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRect (band);
    }
    g.setColour (col::gold.withAlpha (0.8f));
    g.fillRect (0.f, H - 1.f, (float) getWidth(), 1.f);
    g.setColour (col::green.withAlpha (0.6f));
    g.fillRect (0.f, H + 8.f, (float) getWidth(), 1.f);

    if (logo.isValid())
        g.drawImage (logo, juce::Rectangle<float> (22, 32, 52, 52), juce::RectanglePlacement::centred);
    g.setFont (Fonts::get().title (40.f).withExtraKerningFactor (0.06f));
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawText ("CONSTANTINE DRUMS", 92, 26, 620, 46, juce::Justification::centredLeft);
    juce::ColourGradient goldG (col::gold.brighter (0.3f), 0, 30, col::green.darker (0.25f), 0, 70, false);
    g.setGradientFill (goldG);
    g.drawText ("CONSTANTINE DRUMS", 90, 24, 620, 46, juce::Justification::centredLeft);
    const auto& lib = Library::get();
    g.setColour (col::text.withAlpha (0.85f));
    g.setFont (Fonts::get().bold (11.f).withExtraKerningFactor (0.12f));
    g.drawText (U8("HUMPIRE PLUGINS   \xc2\xb7   ") + juce::String ((int) lib.kits.size()) + U8(" KITS   \xc2\xb7   ") + juce::String ((int) lib.styles.size()) + U8(" STYLES   \xc2\xb7   ")
                    + juce::String (lib.totalPatterns()) + " MIDI PATTERNS",
                93, 72, 600, 16, juce::Justification::centredLeft);

    // output meter
    auto meter = [&] (float x, float lvl) {
        auto m = juce::Rectangle<float> (x, 36.f, 6.f, 46.f);
        g.setColour (col::bg0);
        g.fillRoundedRectangle (m, 2.f);
        const float frac = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (lvl, -60.f) + 60.f) / 60.f);
        juce::ColourGradient gr (col::gold, m.getX(), m.getY(), col::green, m.getX(), m.getBottom(), false);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.f);
    };
    meter ((float) getWidth() - 40.f, proc.outLevelL.load());
    meter ((float) getWidth() - 30.f, proc.outLevelR.load());

    if (page == 0)
    {
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (11.5f));
        g.drawFittedText ("Drag the pattern into your DAW or export the 13 MIDI files of the style. Keys C-1 to C0 switch patterns, C1 to D#2 play the pads.",
                          exportBtn.getRight() + 16, exportBtn.getY(), getWidth() - exportBtn.getRight() - 32, exportBtn.getHeight(),
                          juce::Justification::centredLeft, 2);
    }
    if (page == 2)
    {
        auto r = juce::Rectangle<float> (1112.f, (float) headerH + 22.f, 72.f, 616.f);
        panelBox (g, r);
        g.setColour (col::gold);
        g.setFont (Fonts::get().title (12.f));
        g.drawText ("MAIN", r.withHeight (34.f), juce::Justification::centred);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto m = juce::Rectangle<float> (r.getCentreX() - 10.f + ch * 12.f, r.getY() + 48.f, 8.f, r.getHeight() - 150.f);
            g.setColour (col::bg0);
            g.fillRoundedRectangle (m, 2.f);
            const float lvl = ch == 0 ? proc.outLevelL.load() : proc.outLevelR.load();
            const float frac = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (lvl, -60.f) + 60.f) / 60.f);
            juce::ColourGradient gr (col::gold, m.getX(), m.getY(), col::green, m.getX(), m.getBottom(), false);
            g.setGradientFill (gr);
            g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * frac), 2.f);
        }
        g.setColour (col::textDim);
        g.setFont (Fonts::get().body (10.f));
        g.drawFittedText ("Enable outputs 2-16 in your DAW to give pads their own channels.", r.reduced (4.f, 0).withTop (r.getBottom() - 92.f).withHeight (84.f).toNearestInt(),
                          juce::Justification::centred, 3);
    }
}

void ConstantineDrumsEditor::resized()
{
    tabPlayer.setBounds (690, 42, 104, 34);
    tabKit.setBounds (800, 42, 104, 34);
    tabMixer.setBounds (910, 42, 104, 34);
    masterKnob.setBounds (getWidth() - 132, 26, 66, 72);

    const int y0 = headerH + 22, hgt = 616;
    kits.setBounds (16, y0, 200, hgt);
    styles.setBounds (226, y0, 280, hgt);
    bank.setBounds (518, y0, 666, 172);
    playBtn.setBounds (518, y0 + 182, 100, 56);
    syncDaw.setBounds (628, y0 + 190, 104, 40);
    dawTempo.setBounds (738, y0 + 190, 104, 40);
    tempo.setBounds (850, y0 + 184, 112, 52);
    swing.setBounds (972, y0 + 176, 66, 70);
    humanize.setBounds (1044, y0 + 176, 66, 70);
    dynamics.setBounds (1116, y0 + 176, 66, 70);
    vis.setBounds (518, y0 + 252, 666, 306);
    drag.setBounds (518, y0 + 568, 220, 48);
    exportBtn.setBounds (748, y0 + 572, 130, 40);
    keys.setBounds (16, y0 + hgt + 10, 1168, 104);

    pads.setBounds (16, y0, 520, hgt);
    padPanel.setBounds (552, y0, 632, hgt);

    for (int i = 0; i < mixer.size(); ++i)
        mixer[i]->setBounds (16 + i * 68, y0, 64, hgt);
}
