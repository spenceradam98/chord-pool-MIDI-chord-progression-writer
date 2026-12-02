#include "Themes.h"

using namespace juce;

namespace cpl
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Night Bus: deep navy, frosted glass cards, cyan and pink glow (2-step after hours)
        t = {};
        t.name = "Night Bus";
        t.bgTop = Colour (0xff0b1026); t.bgBottom = Colour (0xff1c1440);
        t.panel = Colour (0x9a141a38); t.panelEdge = Colour (0x6a7fd8ff);
        t.text = Colour (0xffe9f1ff); t.textDim = Colour (0xff8f9cc4);
        t.accent = Colour (0xff4de3ff); t.accent2 = Colour (0xffff5fb8);
        t.knobFace = Colour (0xff27305e); t.knobRim = Colour (0xff4de3ff); t.track = Colour (0xff222a4d);
        t.card = Colour (0x40ffffff); t.cardPlaying = Colour (0xff4de3ff); t.cardLocked = Colour (0xffff5fb8); t.voiceLine = Colour (0xff4de3ff);
        t.knobStyle = 0; t.texture = 0; t.cardStyle = 0; t.corner = 10.0f;
        v.push_back (t);

        // Canopy: jungle greens, carved wood tags, amber
        t = {};
        t.name = "Canopy";
        t.bgTop = Colour (0xff0f2a1c); t.bgBottom = Colour (0xff071a10);
        t.panel = Colour (0xd0173a26); t.panelEdge = Colour (0xff5d8a4a);
        t.text = Colour (0xfff2ead2); t.textDim = Colour (0xffa9c29a);
        t.accent = Colour (0xffffb238); t.accent2 = Colour (0xff9be15d);
        t.knobFace = Colour (0xff3b2a1a); t.knobRim = Colour (0xffc98f4a); t.track = Colour (0xff1f3d2a);
        t.card = Colour (0xff6b4a2b); t.cardPlaying = Colour (0xffffb238); t.cardLocked = Colour (0xff9be15d); t.voiceLine = Colour (0xffffb238);
        t.knobStyle = 1; t.texture = 1; t.cardStyle = 1; t.corner = 5.0f;
        v.push_back (t);

        // Flyer: acid yellow and magenta halftone, black type (rave flyer print)
        t = {};
        t.name = "Flyer";
        t.bgTop = Colour (0xfff5f03a); t.bgBottom = Colour (0xffffc928);
        t.panel = Colour (0xf2ffffff); t.panelEdge = Colour (0xff111111);
        t.text = Colour (0xff111111); t.textDim = Colour (0xff555555);
        t.accent = Colour (0xffff1f8f); t.accent2 = Colour (0xff1e5bff);
        t.knobFace = Colour (0xff111111); t.knobRim = Colour (0xffff1f8f); t.track = Colour (0x33000000);
        t.card = Colour (0xffffffff); t.cardPlaying = Colour (0xffff1f8f); t.cardLocked = Colour (0xff1e5bff); t.voiceLine = Colour (0xffff1f8f);
        t.knobStyle = 2; t.texture = 2; t.cardStyle = 2; t.corner = 2.0f;
        v.push_back (t);

        // Dub Plate: black vinyl grooves, red, gold and green label
        t = {};
        t.name = "Dub Plate";
        t.bgTop = Colour (0xff141414); t.bgBottom = Colour (0xff050505);
        t.panel = Colour (0xe01c1c1c); t.panelEdge = Colour (0xff3d3d3d);
        t.text = Colour (0xfff3e9d2); t.textDim = Colour (0xff9b9282);
        t.accent = Colour (0xffe8b923); t.accent2 = Colour (0xffd8352a);
        t.knobFace = Colour (0xff262626); t.knobRim = Colour (0xff8a8a8a); t.track = Colour (0xff2c2c2c);
        t.card = Colour (0xff2a7a3b); t.cardPlaying = Colour (0xffe8b923); t.cardLocked = Colour (0xffd8352a); t.voiceLine = Colour (0xffe8b923);
        t.knobStyle = 3; t.texture = 3; t.cardStyle = 3; t.corner = 3.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

PoolLookAndFeel::PoolLookAndFeel() { setTheme (themes().front()); }

void PoolLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    const bool lightPanel = t.panel.getPerceivedBrightness() > 0.55f && t.panel.getFloatAlpha() > 0.8f;
    const auto popupBg = lightPanel ? Colours::white : t.bgTop.darker (0.3f).withAlpha (1.0f);
    const auto popupText = lightPanel ? Colours::black : Colour (0xfff2f2f2);
    setColour (ComboBox::backgroundColourId, Colours::transparentBlack);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, popupBg);
    setColour (PopupMenu::textColourId, popupText);
    setColour (PopupMenu::headerTextColourId, t.accent);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.4f));
    setColour (PopupMenu::highlightedTextColourId, lightPanel ? Colours::black : Colours::white);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, Colours::transparentBlack);
    setColour (Label::textColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, popupBg);
    setColour (TextEditor::textColourId, popupText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (TextEditor::highlightColourId, t.accent.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, t.accent);
    setColour (AlertWindow::backgroundColourId, popupBg);
    setColour (AlertWindow::textColourId, popupText);
    setColour (TooltipWindow::backgroundColourId, popupBg);
    setColour (TooltipWindow::textColourId, popupText);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.7f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.25f));
    setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfff4f1ea));
    setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff1a1a1a));
    setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0x55000000));
    setColour (MidiKeyboardComponent::shadowColourId, Colour (0x33000000));
}

void PoolLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rnd (11);
    switch (t.texture)
    {
        case 0:   // night glow: blurred street lights along the bottom, faint scan lines
            for (int i = 0; i < 14; ++i)
            {
                const float x = rnd.nextFloat() * w, y = h * (0.55f + 0.45f * rnd.nextFloat()), r = 60.0f + 120.0f * rnd.nextFloat();
                const auto c = (i % 2 ? t.accent : t.accent2).withAlpha (0.10f);
                g.setGradientFill (ColourGradient (c, x, y, c.withAlpha (0.0f), x + r, y, true));
                g.fillEllipse (x - r, y - r, r * 2, r * 2);
            }
            g.setColour (Colours::white.withAlpha (0.025f));
            for (int y = 0; y < h; y += 3) g.drawHorizontalLine (y, 0.0f, (float) w);
            break;
        case 1:   // leaf canopy: overlapping leaf shapes in darker and lighter greens
            for (int i = 0; i < 70; ++i)
            {
                const float x = rnd.nextFloat() * w, y = rnd.nextFloat() * h, s = 30.0f + 70.0f * rnd.nextFloat();
                Path leaf;
                leaf.startNewSubPath (0, 0);
                leaf.quadraticTo (s * 0.5f, -s * 0.28f, s, 0);
                leaf.quadraticTo (s * 0.5f, s * 0.28f, 0, 0);
                leaf.applyTransform (AffineTransform::rotation (rnd.nextFloat() * MathConstants<float>::twoPi).translated (x, y));
                g.setColour ((rnd.nextBool() ? Colour (0xff2f6b3a) : Colour (0xff0a2413)).withAlpha (0.35f));
                g.fillPath (leaf);
            }
            break;
        case 2:   // halftone dots fading down the page, flyer style
            for (int y = 0; y < h; y += 12)
                for (int x = (y / 12) % 2 ? 6 : 0; x < w; x += 12)
                {
                    const float d = 1.0f + 5.0f * (float) y / (float) h * (0.6f + 0.4f * std::sin (x * 0.01f));
                    g.setColour (t.accent.withAlpha (0.22f));
                    g.fillEllipse ((float) x - d * 0.5f, (float) y - d * 0.5f, d, d);
                }
            break;
        case 3:   // vinyl: concentric grooves from a centre off to the right, label glow
        {
            const float cx = w * 0.85f, cy = h * 1.1f;
            for (float r = 40.0f; r < (float) (w + h); r += 3.0f)
            {
                g.setColour (Colours::white.withAlpha (rnd.nextFloat() < 0.1f ? 0.05f : 0.02f));
                g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 1.0f);
            }
            g.setColour (t.accent2.withAlpha (0.08f));
            g.fillEllipse (cx - 160, cy - 160, 320, 320);
            break;
        }
        default: break;
    }
}

void PoolLookAndFeel::paintCard (Graphics& g, Rectangle<float> r, bool playing, bool locked, bool hover) const
{
    const auto edge = playing ? t.cardPlaying : locked ? t.cardLocked : t.panelEdge;
    switch (t.cardStyle)
    {
        case 0:   // frosted glass
            g.setColour (t.card.withMultipliedAlpha (hover ? 1.4f : 1.0f));
            g.fillRoundedRectangle (r, t.corner);
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.18f), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getCentreY(), false));
            g.fillRoundedRectangle (r.reduced (2), t.corner);
            if (playing) { g.setColour (t.cardPlaying.withAlpha (0.25f)); g.fillRoundedRectangle (r.expanded (3), t.corner + 3); }
            g.setColour (edge);
            g.drawRoundedRectangle (r, t.corner, playing ? 2.5f : 1.0f);
            break;
        case 1:   // carved wood tag with a string hole
            g.setColour (t.card.brighter (hover ? 0.15f : 0.0f));
            g.fillRoundedRectangle (r, t.corner);
            g.setColour (Colours::black.withAlpha (0.15f));
            for (float y = r.getY() + 6; y < r.getBottom(); y += 7) g.drawHorizontalLine ((int) y, r.getX() + 4, r.getRight() - 4);
            g.setColour (t.bgBottom);
            g.fillEllipse (r.getCentreX() - 4, r.getY() + 5, 8, 8);
            g.setColour (edge);
            g.drawRoundedRectangle (r, t.corner, playing ? 3.0f : 1.5f);
            break;
        case 2:   // cut-out sticker with a hard drop shadow
            g.setColour (Colours::black);
            g.fillRect (r.translated (4, 4));
            g.setColour (playing ? t.cardPlaying : t.card);
            g.fillRect (r);
            g.setColour (locked ? t.cardLocked : Colours::black);
            g.drawRect (r, locked ? 3.0f : 2.0f);
            break;
        case 3:   // dub plate label: a round label inside the card
        default:
        {
            g.setColour (Colour (0xff0d0d0d));
            g.fillRoundedRectangle (r, t.corner);
            const float d = jmin (r.getWidth(), r.getHeight()) * 0.92f;
            auto lab = Rectangle<float> (d, d).withCentre (r.getCentre());
            g.setColour (t.card.withMultipliedBrightness (hover ? 1.2f : 1.0f));
            g.fillEllipse (lab);
            g.setColour (t.accent2.withAlpha (0.8f));
            g.drawEllipse (lab.reduced (5), 3.0f);
            g.setColour (edge);
            g.drawRoundedRectangle (r, t.corner, playing ? 2.5f : 1.0f);
            break;
        }
    }
}

void PoolLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;
    const float ang = start + pos * (end - start);

    // value arc
    Path track, val;
    track.addCentredArc (c.x, c.y, r - 1, r - 1, 0, start, end, true);
    val.addCentredArc (c.x, c.y, r - 1, r - 1, 0, start, ang, true);
    g.setColour (t.track);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (t.accent);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r * 0.74f;
    const auto knob = Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    auto pointer = [&] (float from, float to, float width, Colour col)
    {
        Path p;
        p.addRoundedRectangle (-width * 0.5f, -kr * to, width, kr * (to - from), width * 0.5f);
        g.setColour (col);
        g.fillPath (p, AffineTransform::rotation (ang).translated (c.x, c.y));
    };
    switch (t.knobStyle)
    {
        case 0:   // glass dome with a glowing dot
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.5f), c.x, knob.getY(), t.knobFace.darker (0.5f), c.x, knob.getBottom(), false));
            g.fillEllipse (knob);
            g.setColour (Colours::white.withAlpha (0.25f));
            g.fillEllipse (knob.reduced (kr * 0.35f).withY (knob.getY() + 2).withHeight (kr * 0.6f));
            {
                const Point<float> dot (c.x + std::sin (ang) * kr * 0.68f, c.y - std::cos (ang) * kr * 0.68f);
                g.setColour (t.accent.withAlpha (0.35f)); g.fillEllipse (Rectangle<float> (10, 10).withCentre (dot));
                g.setColour (t.accent); g.fillEllipse (Rectangle<float> (5, 5).withCentre (dot));
            }
            break;
        case 1:   // rubber grip: ridged edge
            g.setColour (t.knobRim.darker (0.4f));
            for (int i = 0; i < 18; ++i)
            {
                const float a = ang + i * MathConstants<float>::twoPi / 18.0f;
                g.fillEllipse (Rectangle<float> (kr * 0.38f, kr * 0.38f).withCentre ({ c.x + std::sin (a) * kr * 0.9f, c.y - std::cos (a) * kr * 0.9f }));
            }
            g.setColour (t.knobFace);
            g.fillEllipse (knob.reduced (kr * 0.12f));
            pointer (0.15f, 0.85f, 3.0f, t.accent);
            break;
        case 2:   // flat flyer disc: solid black with a pink wedge
            g.setColour (t.knobFace);
            g.fillEllipse (knob);
            {
                Path wedge;
                wedge.addPieSegment (knob.reduced (3), start, ang, 0.0f);
                g.setColour (t.knobRim);
                g.fillPath (wedge);
            }
            pointer (0.0f, 1.0f, 2.5f, Colours::white);
            break;
        case 3:   // bakelite pointer knob
        default:
            g.setColour (Colours::black.withAlpha (0.5f));
            g.fillEllipse (knob.translated (1.5f, 2.0f));
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.3f), knob.getX(), knob.getY(), t.knobFace.darker (0.3f), knob.getRight(), knob.getBottom(), false));
            g.fillEllipse (knob);
            g.setColour (t.knobRim);
            g.drawEllipse (knob.reduced (1), 1.2f);
            pointer (0.0f, 1.05f, 4.0f, t.accent);
            break;
    }
}

void PoolLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const float h = jmin (16.0f, r.getHeight() - 2);
    auto box = Rectangle<float> (h * 1.8f, h).withY (r.getCentreY() - h * 0.5f).withX (r.getX() + 2);
    const bool on = b.getToggleState();
    g.setColour (on ? t.accent : t.track);
    g.fillRoundedRectangle (box, h * 0.5f);
    g.setColour (on ? t.knobFace.contrasting (0.9f) : t.textDim);
    g.fillEllipse (Rectangle<float> (h - 4, h - 4).withCentre ({ on ? box.getRight() - h * 0.5f : box.getX() + h * 0.5f, box.getCentreY() }));
    g.setColour (highlighted ? t.text : t.text.withAlpha (0.85f));
    g.setFont (Font (FontOptions (12.5f)));
    g.drawText (b.getButtonText(), r.withLeft (box.getRight() + 6), Justification::centredLeft);
}

void PoolLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto fill = on ? t.accent : t.panel.withAlpha (jmax (0.6f, t.panel.getFloatAlpha()));
    if (highlighted) fill = fill.brighter (0.15f);
    if (down) fill = fill.darker (0.2f);
    if (t.cardStyle == 2) { g.setColour (Colours::black); g.fillRect (r.translated (2, 2)); }
    g.setColour (fill);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    g.setColour (on ? t.accent.brighter (0.3f) : t.panelEdge);
    g.drawRoundedRectangle (r, t.corner * 0.6f, 1.0f);
}

void PoolLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> ((float) w, (float) h).reduced (0.5f);
    g.setColour (t.panel.withAlpha (jmax (0.5f, t.panel.getFloatAlpha())));
    g.fillRoundedRectangle (r, t.corner * 0.5f);
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r, t.corner * 0.5f, 1.0f);
    Path arrow;
    const float ax = (float) w - 13.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.textDim);
    g.fillPath (arrow);
}

Font PoolLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (13.0f)); }
Font PoolLookAndFeel::getTextButtonFont (TextButton&, int h) { return Font (FontOptions (jmin (13.5f, (float) h * 0.55f), Font::bold)); }
Font PoolLookAndFeel::getPopupMenuFont() { return Font (FontOptions (14.0f)); }
Font PoolLookAndFeel::getLabelFont (Label&) { return Font (FontOptions (12.5f)); }

} // namespace cpl
