#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

//==============================================================================
// helpers
static void drawDrum (Graphics& g, Rectangle<float> r)
{
    auto body = r.withTrimmedLeft (r.getWidth() * 0.14f).reduced (0, r.getHeight() * 0.08f);
    ColourGradient gr (Colour (0xffd8372a), body.getX(), body.getY(), Colour (0xff5a0d0a), body.getX(), body.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (body, 5.0f);
    g.setColour (Th::gold.withAlpha (0.9f));
    for (int i = 0; i < 4; ++i)
    {
        const float x0 = body.getX() + body.getWidth() * (0.1f + 0.22f * (float) i);
        g.drawLine (x0, body.getY() + 1, x0 + body.getWidth() * 0.16f, body.getBottom() - 1, 1.1f);
        g.drawLine (x0 + body.getWidth() * 0.16f, body.getY() + 1, x0 + body.getWidth() * 0.32f, body.getBottom() - 1, 1.1f);
    }
    auto skin = Rectangle<float> (r.getX(), r.getY(), r.getWidth() * 0.3f, r.getHeight());
    g.setColour (Colour (0xfff2dcae));
    g.fillEllipse (skin);
    g.setColour (Colour (0xff7a4a22));
    g.drawEllipse (skin, 1.4f);
}

//==============================================================================
TribalLNF::TribalLNF()
{
    setColour (PopupMenu::backgroundColourId, Colour (0xff1a100a));
    setColour (PopupMenu::textColourId, Th::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff6a3d0c));
    setColour (PopupMenu::highlightedTextColourId, Th::gold);
    setColour (ComboBox::textColourId, Th::text);
    setColour (Label::textColourId, Th::text);
    setColour (TextButton::buttonColourId, Colour (0x66000000));
    setColour (TextButton::textColourOffId, Th::gold);
    setColour (TextButton::textColourOnId, Th::gold);
}

void TribalLNF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                  float sa, float ea, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float ringR = d * 0.5f - 2.5f;
    const float angle = sa + pos * (ea - sa);

    Path track;
    track.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, sa, ea, true);
    g.setColour (Colour (0xff3a2a18));
    g.strokePath (track, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? sa + (float) s.valueToProportionOfLength (0.0) * (ea - sa) : sa;
    Path val;
    val.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, jmin (from, angle), jmax (from, angle), true);
    g.setColour (Th::gold.withAlpha (0.22f));
    g.strokePath (val, PathStrokeType (8.5f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Th::gold);
    g.strokePath (val, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));

    const float br = ringR - 6.0f;
    ColourGradient grad (Colour (0xff5b5044), c.x - br * 0.35f, c.y - br * 0.5f,
                         Colour (0xff0b0907), c.x + br * 0.6f, c.y + br * 0.8f, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
    g.setColour (Colour (0xff8a7448).withAlpha (0.55f));
    g.drawEllipse (c.x - br, c.y - br, br * 2, br * 2, 1.2f);

    Path ptr;
    ptr.addRoundedRectangle (-1.7f, -br + 3.0f, 3.4f, br * 0.5f, 1.6f);
    g.setColour (Th::text);
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void TribalLNF::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Colour (0xff160d07));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (Th::gold.withAlpha (box.isPopupActive() ? 1.0f : 0.7f));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
    Path p;
    const float cx = (float) w - 12.0f, cy = (float) h * 0.5f;
    p.startNewSubPath (cx - 4, cy - 2); p.lineTo (cx, cy + 2.5f); p.lineTo (cx + 4, cy - 2);
    g.setColour (Th::gold);
    g.strokePath (p, PathStrokeType (1.8f));
}

void TribalLNF::positionComboBoxText (ComboBox& box, Label& l)
{
    l.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& a, const String& id, const String& text)
    : att (a, id, slider)
{
    slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    addAndMakeVisible (slider);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (Th::font (12.5f));
    label.setColour (Label::textColourId, Th::text);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    if (label.getText().isNotEmpty()) label.setBounds (r.removeFromBottom (17));
    slider.setBounds (r);
}

//==============================================================================
void Panel::drawPanel (Graphics& g, Rectangle<float> r, float radius)
{
    r = r.reduced (1.0f);
    g.setGradientFill (ColourGradient (Th::panelA, r.getX(), r.getY(), Th::panelB, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    g.setColour (Th::gold.withAlpha (0.14f));
    g.drawRoundedRectangle (r.reduced (3.0f), radius - 2.0f, 1.0f);
    g.setColour (Th::gold.withAlpha (0.62f));
    g.drawRoundedRectangle (r, radius, 1.5f);
}

void Panel::paint (Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat());
    if (title.isNotEmpty())
    {
        g.setColour (Th::text);
        g.setFont (Th::font (centred ? 17.0f : 14.0f));
        if (centred) g.drawText (title, getLocalBounds().removeFromTop (34), Justification::centred);
        else         g.drawText (title, 12, 6, getWidth() - 24, 22, Justification::centredLeft);
    }
}

//==============================================================================
SegmentedChoice::SegmentedChoice (AudioProcessorValueTreeState& a, const String& id, StringArray items)
    : names (items),
      att (*a.getParameter (id), [this] (float v) { current = (int) std::round (v); repaint(); })
{
    att.sendInitialUpdate();
}

void SegmentedChoice::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colour (0xcc0c0704));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    const float w = r.getWidth() / (float) names.size();
    for (int i = 0; i < names.size(); ++i)
    {
        auto seg = Rectangle<float> (r.getX() + w * (float) i, r.getY(), w, r.getHeight()).reduced (2.0f);
        if (i == current)
        {
            g.setGradientFill (ColourGradient (Th::gold, seg.getX(), seg.getY(), Th::orange, seg.getX(), seg.getBottom(), false));
            g.fillRoundedRectangle (seg, seg.getHeight() * 0.5f);
        }
        g.setColour (i == current ? Colour (0xff1a0e05) : Th::text);
        g.setFont (Th::font (11.0f));
        g.drawText (names[i].toUpperCase(), seg.toNearestInt(), Justification::centred);
    }
    g.setColour (Th::gold.withAlpha (0.7f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
}

void SegmentedChoice::mouseDown (const MouseEvent& e)
{
    const int i = jlimit (0, names.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) names.size())));
    att.setValueAsCompleteGesture ((float) i);
}

//==============================================================================
void PowerButton::paintButton (Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    const bool on = getToggleState();
    const auto col = on ? Th::orange : Colour (0xff7a5a3a);
    const auto c = r.getCentre();
    const float rad = jmin (r.getWidth(), r.getHeight()) * 0.5f;
    if (on)
    {
        g.setColour (Th::orange.withAlpha (0.25f));
        g.fillEllipse (c.x - rad - 2, c.y - rad - 2, rad * 2 + 4, rad * 2 + 4);
    }
    g.setColour (Colour (0xff1c110a));
    g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
    g.setColour (col.withAlpha (over ? 1.0f : 0.9f));
    g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.2f);
    Path p;
    p.addCentredArc (c.x, c.y + 0.5f, rad * 0.5f, rad * 0.5f, 0.0f, 0.7f, MathConstants<float>::twoPi - 0.7f, true);
    p.startNewSubPath (c.x, c.y - rad * 0.62f);
    p.lineTo (c.x, c.y - 0.5f);
    g.strokePath (p, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
void Wheel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setGradientFill (ColourGradient (Colour (0xff050302), r.getX(), 0, Colour (0xff050302), r.getRight(), 0, false));
    g.fillRoundedRectangle (r, 6.0f);
    ColourGradient gr (Colour (0xff15100c), r.getX(), 0, Colour (0xff15100c), r.getRight(), 0, false);
    gr.addColour (0.5, Colour (0xff5c5248));
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r.reduced (3.0f), 4.0f);
    g.setColour (Colour (0x55000000));
    for (float y = r.getY() + 6; y < r.getBottom() - 4; y += 6.0f)
        g.drawHorizontalLine ((int) y, r.getX() + 4, r.getRight() - 4);
    const float t = bip ? (1.0f - value) * 0.5f : 1.0f - value;
    const float ty = r.getY() + 10 + t * (r.getHeight() - 20);
    g.setColour (Th::gold.withAlpha (0.9f));
    g.fillRoundedRectangle (r.getX() + 3, ty - 3, r.getWidth() - 6, 6, 3.0f);
    g.setColour (Th::gold.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 6.0f, 1.3f);
}

void Wheel::drag (const MouseEvent& e)
{
    dragging = true;
    const float t = jlimit (0.0f, 1.0f, e.position.y / (float) getHeight());
    value = bip ? 1.0f - 2.0f * t : 1.0f - t;
    if (std::abs (value) < 0.03f && bip) value = 0.0f;
    if (onChange) onChange (value);
    repaint();
}

void Wheel::mouseUp (const MouseEvent&)
{
    dragging = false;
    if (bip) { value = 0.0f; if (onChange) onChange (0.0f); repaint(); }
}

//==============================================================================
void TribalKeyboard::drawWhiteNote (int note, Graphics& g, Rectangle<float> a, bool down, bool over, Colour, Colour)
{
    const int idx = mappedIndex ? mappedIndex (note) : -1;
    Colour base = idx >= 0 ? Colour (0xfffbe3a8) : Colour (0xfff6f1e6);
    if (over) base = base.darker (0.06f);
    if (down) base = Th::gold;
    g.setGradientFill (ColourGradient (base.brighter (0.15f), a.getX(), a.getY(), base.darker (0.22f), a.getX(), a.getBottom(), false));
    g.fillRect (a);
    g.setColour (Colour (0xff2b1c0f));
    g.fillRect (a.getRight() - 1.0f, a.getY(), 1.0f, a.getHeight());

    if (idx >= 0)
    {
        g.setColour (Colour (0xff6b3a08));
        g.setFont (Th::font (11.0f));
        g.drawText (String (idx + 1), a.withTrimmedBottom (22.0f).toNearestInt(), Justification::centredBottom);
    }
    if (note % 12 == 0)
    {
        g.setColour (Colour (0xff5b4a35));
        g.setFont (Th::font (10.5f, false));
        g.drawText (MidiMessage::getMidiNoteName (note, true, true, 5), a.withTrimmedBottom (4.0f).toNearestInt(), Justification::centredBottom);
    }
}

void TribalKeyboard::drawBlackNote (int note, Graphics& g, Rectangle<float> a, bool down, bool over, Colour)
{
    const int idx = mappedIndex ? mappedIndex (note) : -1;
    Colour top = idx >= 0 ? Colour (0xff4a2c10) : Colour (0xff2a2119);
    if (down) top = Th::orange;
    else if (over) top = top.brighter (0.15f);
    g.setGradientFill (ColourGradient (top, a.getX(), a.getY(), Colour (0xff050302), a.getX(), a.getBottom(), false));
    g.fillRoundedRectangle (a.withTrimmedTop (-4.0f), 3.0f);
    g.setColour (Colour (0x33ffffff));
    g.fillRect (a.reduced (a.getWidth() * 0.22f, 2.0f).withHeight (a.getHeight() * 0.55f).withTrimmedBottom (a.getHeight() * 0.1f).withWidth (1.5f));
    if (idx >= 0)
    {
        g.setColour (Th::gold);
        g.setFont (Th::font (9.5f));
        g.drawText (String (idx + 1), a.withTrimmedBottom (6.0f).toNearestInt(), Justification::centredBottom);
    }
}

//==============================================================================
BankList::BankList (TribalProcessor& p)
    : proc (p),
      att (*p.apvts.getParameter ("bank"), [this] (float v) { current = (int) std::round (v); repaint(); })
{
    att.sendInitialUpdate();
}

void BankList::paint (Graphics& g)
{
    Panel::drawPanel (g, getLocalBounds().toFloat());
    drawDrum (g, Rectangle<float> (14.0f, 13.0f, 32.0f, 26.0f));
    g.setColour (Th::gold);
    g.setFont (Th::font (17.0f));
    g.drawText ("Instrument Library", 54, 10, getWidth() - 60, 32, Justification::centredLeft);

    const int n = proc.getNumBanks();
    for (int i = 0; i < n; ++i)
    {
        auto r = Rectangle<float> (8.0f, (float) (top + i * rowH), (float) getWidth() - 16.0f, (float) rowH - 5.0f);
        const bool sel = i == current;
        if (sel)
        {
            g.setGradientFill (ColourGradient (Colour (0xff6a400f), r.getX(), r.getY(), Colour (0xff2a1807), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (Th::gold);
            g.drawRoundedRectangle (r, 6.0f, 1.6f);
        }
        else
        {
            g.setColour (Colour (0xff170e08));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (Th::gold.withAlpha (0.22f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }
        drawDrum (g, Rectangle<float> (r.getX() + 8, r.getY() + 6, 34.0f, 25.0f));
        g.setColour (sel ? Th::text : Th::text.withAlpha (0.85f));
        g.setFont (Th::font (15.0f));
        g.drawText (proc.getBankName (i), (int) r.getX() + 50, (int) r.getY(), (int) r.getWidth() - 80, (int) r.getHeight(), Justification::centredLeft);
        g.setColour (Th::gold.withAlpha (0.75f));
        g.setFont (Th::font (11.0f, false));
        g.drawText (String (proc.getBankSize (i)), (int) r.getRight() - (sel ? 46 : 30), (int) r.getY(), 22, (int) r.getHeight(), Justification::centredRight);
        if (sel)
        {
            Path p;
            const float cx = r.getRight() - 14.0f, cy = r.getCentreY();
            p.startNewSubPath (cx - 3, cy - 5); p.lineTo (cx + 2, cy); p.lineTo (cx - 3, cy + 5);
            g.setColour (Th::gold);
            g.strokePath (p, PathStrokeType (2.2f));
        }
    }

    // mapping info
    const int size = proc.getBankSize (current);
    const int y0 = top + n * rowH + 4;
    g.setColour (Th::gold.withAlpha (0.25f));
    g.drawHorizontalLine (y0, 14.0f, (float) getWidth() - 14.0f);
    g.setColour (Th::text.withAlpha (0.85f));
    g.setFont (Th::font (11.5f, false));
    const int base = proc.getBankBase (current);
    const auto n0 = MidiMessage::getMidiNoteName (base, true, true, 5);
    const auto n1 = MidiMessage::getMidiNoteName (base + size - 1, true, true, 5);
    g.drawFittedText ("KIT: " + n0 + " to " + n1 + "  (" + String (size) + " samples)\n"
                      "KEYS: pick sample with < > , plays on any key",
                      14, y0 + 4, getWidth() - 28, getHeight() - y0 - 8, Justification::topLeft, 3);
}

void BankList::mouseDown (const MouseEvent& e)
{
    const int i = (e.y - top) / rowH;
    if (e.y >= top && i >= 0 && i < proc.getNumBanks())
        att.setValueAsCompleteGesture ((float) i);
}

//==============================================================================
HeroPanel::HeroPanel (TribalProcessor& p)
    : proc (p), modeSeg (p.apvts, "mode", { "Kit", "Keys" }), trigSeg (p.apvts, "trig", { "One-Shot", "Gate" })
{
    hero = ImageFileFormat::loadFrom (BinaryData::hero_jpg, (size_t) BinaryData::hero_jpgSize);
    addAndMakeVisible (modeSeg);
    addAndMakeVisible (trigSeg);
    for (auto* b : { &prevBtn, &nextBtn })
    {
        addAndMakeVisible (*b);
        b->setColour (TextButton::buttonColourId, Colour (0xaa0c0704));
    }
    prevBtn.onClick = [this] { step (-1); };
    nextBtn.onClick = [this] { step (+1); };
}

void HeroPanel::resized()
{
    modeSeg.setBounds (10, 8, 104, 22);
    trigSeg.setBounds (getWidth() - 10 - 130, 8, 130, 22);
    prevBtn.setBounds (10, getHeight() - 32, 28, 24);
    nextBtn.setBounds (getWidth() - 38, getHeight() - 32, 28, 24);
    waveArea = Rectangle<int> (12, getHeight() - 96, getWidth() - 24, 58);
}

void HeroPanel::step (int dir)
{
    const int n = proc.getBankSize (proc.getCurrentBank());
    if (n <= 0) return;
    const int cur = proc.isKitMode() ? jmax (0, shownIdx) : proc.getSelectedIndex();
    const int nx = (cur + dir + n) % n;
    if (auto* par = proc.apvts.getParameter ("sel"))
        par->setValueNotifyingHost (par->convertTo0to1 ((float) nx));
    proc.lastBank.store (proc.getCurrentBank());
    proc.lastIndex.store (nx);
}

void HeroPanel::buildPeaks (const LoadedSample* s)
{
    peaksFor = s;
    peaks.assign (120, 0.0f);
    if (s == nullptr) return;
    const int len = s->buf.getNumSamples();
    const float* l = s->buf.getReadPointer (0);
    const float* r = s->buf.getReadPointer (1);
    for (size_t i = 0; i < peaks.size(); ++i)
    {
        const int a = (int) ((int64) len * (int64) i / (int64) peaks.size());
        const int b = jmax (a + 1, (int) ((int64) len * (int64) (i + 1) / (int64) peaks.size()));
        float m = 0;
        for (int k = a; k < b && k < len; ++k) m = jmax (m, std::abs (l[k]), std::abs (r[k]));
        peaks[i] = m;
    }
}

void HeroPanel::tick()
{
    const int bank = proc.getCurrentBank();
    int idx = proc.isKitMode() ? (proc.lastBank.load() == bank ? proc.lastIndex.load() : 0)
                               : proc.getSelectedIndex();
    if (idx < 0 || idx >= proc.getBankSize (bank)) idx = 0;
    shownIdx = idx;
    shown = proc.getSample (bank, idx);
    if (shown != peaksFor) buildPeaks (shown);
    const float f = proc.playFrac.load();
    if (f != frac || true) { frac = f; repaint(); }
}

void HeroPanel::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    Path clip;
    clip.addRoundedRectangle (b.reduced (1.0f), 10.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    if (hero.isValid())
        g.drawImage (hero, b, RectanglePlacement::centred | RectanglePlacement::fillDestination);
    g.setGradientFill (ColourGradient (Colour (0x00000000), 0, b.getHeight() * 0.35f,
                                       Colour (0xdd050302), 0, b.getHeight(), false));
    g.fillRect (b);
    g.setGradientFill (ColourGradient (Colour (0x99000000), 0, 0, Colour (0x00000000), 0, 44.0f, false));
    g.fillRect (b.withHeight (44.0f));

    // waveform
    const float cy = (float) waveArea.getCentreY();
    const float bw = (float) waveArea.getWidth() / (float) jmax<size_t> (1, peaks.size());
    for (size_t i = 0; i < peaks.size(); ++i)
    {
        const float x = (float) waveArea.getX() + ((float) i + 0.5f) * bw;
        const float amp = jmax (1.5f, std::sqrt (peaks[i]) * (float) waveArea.getHeight() * 0.5f);
        const bool played = frac >= 0.0f && ((float) i / (float) peaks.size()) <= frac;
        const auto col = played ? Colour (0xfffff2a0) : Th::orange;
        g.setColour (col.withAlpha (0.22f));
        g.fillRoundedRectangle (x - bw * 0.7f, cy - amp - 2, bw * 1.4f, amp * 2 + 4, 2.0f);
        g.setColour (col.withAlpha (played ? 1.0f : 0.85f));
        g.fillRoundedRectangle (x - bw * 0.32f, cy - amp, bw * 0.64f, amp * 2, 1.2f);
    }

    g.setColour (Th::text);
    g.setFont (Th::font (16.0f));
    g.drawText (shown ? String (shown->name) : String ("-"), getLocalBounds().withTrimmedBottom (4).withTrimmedLeft (44).withTrimmedRight (44).removeFromBottom (36),
                Justification::centred);
    g.setColour (Th::text.withAlpha (0.6f));
    g.setFont (Th::font (10.0f, false));
    g.drawText ("click waveform to audition", waveArea.withY (waveArea.getY() - 14).withHeight (14), Justification::centredRight);
    g.restoreState();

    g.setColour (Th::gold);
    g.drawRoundedRectangle (b.reduced (1.0f), 10.0f, 2.2f);
}

void HeroPanel::mouseDown (const MouseEvent& e)
{
    if (waveArea.expanded (0, 12).contains (e.getPosition()) && shownIdx >= 0)
    {
        heldNote = proc.noteForIndex (shownIdx);
        proc.keyboardState.noteOn (1, heldNote, 0.9f);
    }
}

void HeroPanel::mouseUp (const MouseEvent&)
{
    if (heldNote >= 0) { proc.keyboardState.noteOff (1, heldNote, 0.0f); heldNote = -1; }
}

//==============================================================================
FxSettings::FxSettings (AudioProcessorValueTreeState& a, const std::vector<Item>& items)
{
    setLookAndFeel (&lnf.get());
    for (auto& it : items)
    {
        auto* k = knobs.add (new Knob (a, it.id, it.label));
        addAndMakeVisible (k);
    }
    setSize ((int) items.size() * 84 + 20, 112);
}

void FxSettings::resized()
{
    auto r = getLocalBounds().reduced (10);
    for (auto* k : knobs) k->setBounds (r.removeFromLeft (84));
}

FxRow::FxRow (AudioProcessorValueTreeState& a, const String& n, const String& onId, std::vector<FxSettings::Item> its)
    : apvts (a), name (n), items (std::move (its)), att (a, onId, power)
{
    addAndMakeVisible (power);
}

void FxRow::resized() { power.setBounds (4, 3, getHeight() - 6, getHeight() - 6); }

void FxRow::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setGradientFill (ColourGradient (Colour (0xff1e130b), r.getX(), r.getY(), Colour (0xff0d0805), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Th::gold.withAlpha (power.getToggleState() ? 0.8f : 0.35f));
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
    g.setColour (power.getToggleState() ? Th::text : Th::text.withAlpha (0.7f));
    g.setFont (Th::font (15.0f));
    g.drawText (name, getHeight() + 6, 0, getWidth() - getHeight() - 40, getHeight(), Justification::centredLeft);
    Path p;
    const float cx = (float) getWidth() - 18.0f, cy = (float) getHeight() * 0.5f;
    p.startNewSubPath (cx - 3, cy - 5); p.lineTo (cx + 2, cy); p.lineTo (cx - 3, cy + 5);
    g.setColour (Th::gold);
    g.strokePath (p, PathStrokeType (2.4f));
}

void FxRow::mouseDown (const MouseEvent& e)
{
    if (e.x < power.getRight()) return;
    CallOutBox::launchAsynchronously (std::make_unique<FxSettings> (apvts, items), getScreenBounds(), nullptr);
}

MasterPanel::MasterPanel (AudioProcessorValueTreeState& a) : Panel ("MASTER", true), knob (a, "master", "")
{
    addAndMakeVisible (knob);
}

void MasterPanel::resized() { knob.setBounds (getWidth() / 2 - 48, 30, 96, 96); }

void MasterPanel::paint (Graphics& g)
{
    Panel::paint (g);
    auto meter = [&] (float x, float level)
    {
        const float db = Decibels::gainToDecibels (level, -60.0f);
        const int lit = (int) std::round (jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f) * 14.0f);
        for (int i = 0; i < 14; ++i)
        {
            const float y = (float) getHeight() - 24.0f - (float) (i + 1) * 6.4f;
            Colour c = i < 8 ? Colour (0xff35d84a) : (i < 11 ? Colour (0xffe6d42c) : Colour (0xffe8402a));
            g.setColour (i < lit ? c : c.withAlpha (0.14f));
            g.fillRect (x, y, 11.0f, 4.6f);
        }
    };
    meter (16.0f, lvlL); meter (28.0f, lvlR);
    meter ((float) getWidth() - 40.0f, lvlL); meter ((float) getWidth() - 28.0f, lvlR);
    g.setColour (Th::text);
    g.setFont (Th::font (12.0f));
    g.drawText (String::fromUTF8 ("-\xe2\x88\x9e"), getWidth() / 2 - 62, getHeight() - 26, 40, 16, Justification::centred);
    g.drawText ("0 dB", getWidth() / 2 + 22, getHeight() - 26, 40, 16, Justification::centred);
}

//==============================================================================
TribalEditor::TribalEditor (TribalProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      bankList (p),
      volume (p.apvts, "vol", "VOLUME"), pan (p.apvts, "pan", "PAN"),
      glide (p.apvts, "glide", "GLIDE"), pitch (p.apvts, "pitch", "PITCH"),
      hero (p),
      atk (p.apvts, "atk", "ATTACK"), dec (p.apvts, "dec", "DECAY"),
      sus (p.apvts, "sus", "SUSTAIN"), rel (p.apvts, "rel", "RELEASE"),
      cutoff (p.apvts, "cutoff", "CUTOFF"), res (p.apvts, "res", "RESONANCE"),
      lrate (p.apvts, "lrate", "RATE"), ldepth (p.apvts, "ldepth", "DEPTH"),
      fxEq (p.apvts, "EQ", "eq_on", { { "eq_lo", "LOW" }, { "eq_mid", "MID" }, { "eq_hi", "HIGH" } }),
      fxComp (p.apvts, "COMP", "cp_on", { { "cp_th", "THRESH" }, { "cp_ratio", "RATIO" }, { "cp_gain", "MAKEUP" } }),
      fxChorus (p.apvts, "CHORUS", "ch_on", { { "ch_rate", "RATE" }, { "ch_depth", "DEPTH" }, { "ch_mix", "MIX" } }),
      fxDelay (p.apvts, "DELAY", "dl_on", { { "dl_time", "TIME" }, { "dl_fb", "FEEDBACK" }, { "dl_mix", "MIX" } }),
      fxReverb (p.apvts, "REVERB", "rv_on", { { "rv_size", "SIZE" }, { "rv_damp", "DAMP" }, { "rv_mix", "MIX" } }),
      master (p.apvts),
      keyboard (p.keyboardState)
{
    setLookAndFeel (&lnf.get());
    header = ImageFileFormat::loadFrom (BinaryData::header_jpg, (size_t) BinaryData::header_jpgSize);

    ftype.addItemList ({ "Low Pass", "High Pass", "Band Pass" }, 1);
    lshape.addItemList ({ "Sine", "Triangle", "Square", "Saw" }, 1);
    ltarget.addItemList ({ "Pitch", "Filter", "Volume" }, 1);
    // attach AFTER the items exist, otherwise the boxes stay blank
    ftypeAtt   = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "ftype", ftype);
    lshapeAtt  = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "lshape", lshape);
    ltargetAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "ltarget", ltarget);

    for (Component* c : std::initializer_list<Component*> {
            &bankList, &volume, &pan, &glide, &pitch, &hero, &envPanel, &filterPanel, &lfoPanel, &fxPanel,
            &atk, &dec, &sus, &rel, &cutoff, &res, &lrate, &ldepth, &ftype, &lshape, &ltarget,
            &fxEq, &fxComp, &fxChorus, &fxDelay, &fxReverb, &master, &modWheel, &pitchWheel,
            &modLbl, &pitchLbl, &keyboard })
        addAndMakeVisible (*c);

    for (auto* l : { &modLbl, &pitchLbl })
    {
        l->setJustificationType (Justification::centred);
        l->setFont (Th::font (12.0f));
        l->setColour (Label::textColourId, Th::text);
    }
    modLbl.setText ("MOD", dontSendNotification);
    pitchLbl.setText ("PITCH", dontSendNotification);

    pitchWheel.onChange = [this] (float v) { proc.bendValue.store (v); };
    modWheel.onChange   = [this] (float v) { proc.modValue.store (v); };

    keyboard.setAvailableRange (36, 84);
    keyboard.setLowestVisibleKey (36);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setKeyWidth (1074.0f / 29.0f);
    keyboard.setVelocity (0.9f, true);
    keyboard.setWantsKeyboardFocus (false);
    keyboard.mappedIndex = [this] (int n) { return proc.getMappedIndex (n); };

    setSize (1200, 675);
    hero.tick();
    startTimerHz (30);
}

TribalEditor::~TribalEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void TribalEditor::timerCallback()
{
    hero.tick();
    master.lvlL = jmax (proc.meterL.exchange (0.0f), master.lvlL * 0.86f);
    master.lvlR = jmax (proc.meterR.exchange (0.0f), master.lvlR * 0.86f);
    master.repaint();
    pitchWheel.setValue (proc.bendValue.load());
    modWheel.setValue (proc.modValue.load());

    static thread_local int lastKey = -1;
    const int key = proc.getCurrentBank() * 16 + (proc.isKitMode() ? 1 : 0) + proc.getSelectedIndex() * 2000;
    if (key != lastKey) { lastKey = key; keyboard.repaint(); }
}

void TribalEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff1b0f08), 0, 0, Th::deep, 0, (float) getHeight(), false));
    g.fillAll();
    g.setGradientFill (ColourGradient (Colour (0x33ff8a1f), (float) getWidth() * 0.5f, 330.0f, Colour (0x00000000), 0, 0, true));
    g.fillAll();
    if (header.isValid())
        g.drawImage (header, 0.0f, 0.0f, 1200.0f, 129.0f, 0, 0, header.getWidth(), header.getHeight());
    g.setColour (Th::gold.withAlpha (0.8f));
    g.fillRect (0, 129, getWidth(), 2);

    g.setColour (Th::text);
    g.setFont (Th::font (12.0f));
    g.drawText ("L", 262, 335, 18, 16, Justification::centred);
    g.drawText ("R", 350, 335, 18, 16, Justification::centred);
    g.drawText ("-12", 826, 335, 30, 16, Justification::centred);
    g.drawText ("+12", 902, 335, 30, 16, Justification::centred);
}

void TribalEditor::resized()
{
    bankList.setBounds (13, 136, 226, 378);
    volume.setBounds (255, 138, 120, 128);
    pan.setBounds (275, 278, 80, 96);
    glide.setBounds (819, 138, 120, 128);
    pitch.setBounds (839, 278, 80, 96);
    hero.setBounds (389, 146, 422, 237);

    fxPanel.setBounds (954, 131, 230, 236);
    int y = 131 + 40;
    for (auto* r : { &fxEq, &fxComp, &fxChorus, &fxDelay, &fxReverb })
    {
        r->setBounds (964, y, 210, 33);
        y += 38;
    }
    master.setBounds (954, 373, 230, 141);

    envPanel.setBounds (250, 392, 273, 122);
    int x = 254;
    for (auto* k : { &atk, &dec, &sus, &rel }) { k->setBounds (x, 420, 65, 90); x += 66; }

    filterPanel.setBounds (535, 392, 200, 122);
    ftype.setBounds (535 + 80, 396, 110, 22);
    cutoff.setBounds (545, 420, 90, 90);
    res.setBounds (637, 420, 90, 90);

    lfoPanel.setBounds (746, 392, 200, 122);
    lshape.setBounds (746 + 44, 396, 70, 22);
    ltarget.setBounds (746 + 120, 396, 72, 22);
    lrate.setBounds (756, 420, 90, 90);
    ldepth.setBounds (848, 420, 90, 90);

    modWheel.setBounds (22, 530, 34, 102);
    pitchWheel.setBounds (62, 530, 34, 102);
    modLbl.setBounds (14, 636, 50, 18);
    pitchLbl.setBounds (56, 636, 50, 18);
    keyboard.setBounds (108, 526, 1074, 134);
}
