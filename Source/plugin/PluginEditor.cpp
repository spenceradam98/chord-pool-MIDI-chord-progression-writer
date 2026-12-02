#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace cpl
{
// ---- ChordStrip ----------------------------------------------------------------------------------

ChordStrip::ChordStrip (ChordPoolProcessor& p, ChordPoolContent& o) : proc (p), owner (o)
{
    setTooltip ("The progression, one chord per bar. Click a chord to hear it, drag it to reorder, click the "
                "lock corner to keep it when you regenerate, right-click to swap it for another chord from the pool.");
}

Rectangle<float> ChordStrip::card (int i, int count) const
{
    const float gap = count > 4 ? 8.0f : 14.0f;
    const float w = (getWidth() - gap * (float) (count - 1)) / (float) jmax (1, count);
    return { i * (w + gap), 0.0f, w, (float) getHeight() - 6.0f };
}

int ChordStrip::cardAt (Point<float> p) const
{
    const int n = (int) proc.getProgression().size();
    for (int i = 0; i < n; ++i) if (card (i, n).contains (p)) return i;
    return -1;
}

void ChordStrip::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto& lnf = owner.lookAndFeel();
    const auto prog = proc.getProgression();
    const auto voiced = proc.getVoiced();
    const auto vs = proc.voicingSettings();
    const int n = (int) prog.size(), playing = proc.slotPlaying();

    for (int i = 0; i < n; ++i)
    {
        auto r = card (i, n);
        if (dragging && i == dragFrom) r = r.reduced (4).translated (0, 3);
        const bool isPlaying = i == playing;
        const bool locked = prog[(size_t) i].locked;
        lnf.paintCard (g, r, isPlaying, locked, i == hover);

        const bool sticker = t.cardStyle == 2;
        const auto ink = sticker ? (isPlaying ? Colours::white : Colours::black) : t.text;
        const auto dim = sticker ? ink.withAlpha (0.6f) : t.textDim;

        g.setColour (dim);
        g.setFont (Font (FontOptions (11.0f, Font::bold)));
        g.drawText ("BAR " + String (i + 1), r.reduced (8, 6).removeFromTop (14).toNearestInt(), Justification::topLeft);

        // lock corner
        auto la = lockArea (r).reduced (4);
        g.setColour (locked ? t.cardLocked : dim.withAlpha (0.5f));
        Path lock;
        lock.addRoundedRectangle (la.getX(), la.getCentreY() - 1, la.getWidth(), la.getHeight() * 0.55f, 1.5f);
        g.fillPath (lock);
        Path shackle;
        shackle.addCentredArc (la.getCentreX(), la.getCentreY() - 1, la.getWidth() * 0.3f, la.getHeight() * 0.35f, 0,
                               -MathConstants<float>::halfPi, MathConstants<float>::halfPi * (locked ? 1.0f : 0.4f), true);
        g.strokePath (shackle, PathStrokeType (1.8f));

        const auto name = chordName (prog[(size_t) i].chord, vs.key, vs.complexity);
        const float big = n > 4 ? 19.0f : 26.0f;
        g.setColour (isPlaying && t.cardStyle != 2 ? t.cardPlaying : ink);
        g.setFont (Font (FontOptions (big, Font::bold)));
        g.drawFittedText (name, r.reduced (6, 0).withTrimmedTop (r.getHeight() * 0.26f).withHeight (big + 6).toNearestInt(), Justification::centred, 1);
        g.setColour (dim);
        g.setFont (Font (FontOptions (12.5f)));
        g.drawText (romanName (prog[(size_t) i].chord, vs.complexity), r.withTrimmedTop (r.getHeight() * 0.26f + big + 6).withHeight (16).toNearestInt(), Justification::centred);

        // the voicing's notes as a tiny keyboard strip
        if (i < voiced.count)
        {
            const auto& v = voiced.chords[(size_t) i];
            auto kb = r.reduced (10, 0).withTop (r.getBottom() - 26).withHeight (16);
            const int lo = vs.center - 18, hi = vs.center + 18;
            const float kw = kb.getWidth() / (float) (hi - lo + 1);
            for (int note = lo; note <= hi; ++note)
            {
                bool on = false;
                for (int k = 0; k < v.count; ++k) on |= v.notes[(size_t) k] == note;
                const bool black = MidiMessage::isMidiNoteBlack (note);
                auto key = Rectangle<float> (kb.getX() + (note - lo) * kw, kb.getY() + (black ? 0.0f : 4.0f), jmax (1.0f, kw - 1.0f), black ? 10.0f : 12.0f);
                g.setColour (on ? (isPlaying ? t.cardPlaying : t.accent) : dim.withAlpha (black ? 0.35f : 0.18f));
                g.fillRect (key);
            }
        }
    }

    if (dragging && dragOver >= 0 && dragOver != dragFrom)
    {
        auto r = card (dragOver, n);
        const float x = dragOver > dragFrom ? r.getRight() + 3 : r.getX() - 4;
        g.setColour (t.accent);
        g.fillRoundedRectangle (x - 2, r.getY(), 4, r.getHeight(), 2);
    }
}

void ChordStrip::mouseMove (const MouseEvent& e)
{
    const int i = cardAt (e.position);
    if (i != hover) { hover = i; repaint(); }
}

void ChordStrip::mouseDown (const MouseEvent& e)
{
    const int i = cardAt (e.position);
    dragFrom = i;
    dragging = false;
    if (i < 0) return;
    if (e.mods.isPopupMenu()) { showMenu (i); dragFrom = -1; return; }
    const int n = (int) proc.getProgression().size();
    if (lockArea (card (i, n)).contains (e.position)) { proc.toggleLock (i); dragFrom = -1; return; }
}

void ChordStrip::mouseDrag (const MouseEvent& e)
{
    if (dragFrom < 0) return;
    if (! dragging && e.getDistanceFromDragStart() > 6) dragging = true;
    if (dragging)
    {
        const int n = (int) proc.getProgression().size();
        int over = -1;
        for (int i = 0; i < n; ++i) if (e.position.x >= card (i, n).getX() - 7) over = i;
        dragOver = jlimit (0, n - 1, over);
        repaint();
    }
}

void ChordStrip::mouseUp (const MouseEvent& e)
{
    if (dragFrom >= 0)
    {
        if (dragging && dragOver >= 0 && dragOver != dragFrom) proc.moveChord (dragFrom, dragOver);
        else if (! dragging && ! e.mods.isPopupMenu()) proc.audition (dragFrom);
    }
    dragging = false;
    dragFrom = dragOver = -1;
    repaint();
}

void ChordStrip::showMenu (int slot)
{
    const auto prog = proc.getProgression();
    if (! isPositiveAndBelow (slot, (int) prog.size())) return;
    const auto vs = proc.voicingSettings();
    const auto vocab = vocabulary (proc.poolIndex());
    PopupMenu m;
    m.addItem (1, prog[(size_t) slot].locked ? "Unlock" : "Lock");
    m.addSectionHeader ("Swap for (" + String (pools()[(size_t) jlimit (0, (int) pools().size() - 1, proc.poolIndex())].name) + ")");
    for (int i = 0; i < (int) vocab.size(); ++i)
        m.addItem (100 + i, String (chordName (vocab[(size_t) i], vs.key, vs.complexity)) + "   " + romanName (vocab[(size_t) i], vs.complexity),
                   true, vocab[(size_t) i] == prog[(size_t) slot].chord);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, slot, vocab] (int r)
    {
        if (r == 1) proc.toggleLock (slot);
        else if (r >= 100 && r - 100 < (int) vocab.size()) { proc.setChord (slot, vocab[(size_t) (r - 100)]); proc.audition (slot); }
    });
}

void ChordStrip::tick()
{
    const int s = proc.slotPlaying(), v = proc.progressionVersion.load();
    if (s != shownSlot || v != shownVersion) { shownSlot = s; shownVersion = v; repaint(); }
}

// ---- VoiceView -----------------------------------------------------------------------------------

void VoiceView::paint (Graphics& g)
{
    const auto& t = owner.theme();
    const auto v = proc.getVoiced();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, t.corner);
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), t.corner, 1.0f);
    if (v.count == 0) return;

    int lo = 127, hi = 0;
    for (int i = 0; i < v.count; ++i)
        for (int k = 0; k < v.chords[(size_t) i].count; ++k) { lo = jmin (lo, (int) v.chords[(size_t) i].notes[(size_t) k]); hi = jmax (hi, (int) v.chords[(size_t) i].notes[(size_t) k]); }
    lo -= 2; hi += 2;
    auto area = r.reduced (14, 10).withTrimmedLeft (60);
    const float colW = area.getWidth() / (float) v.count;
    auto yOf = [&] (int note) { return area.getBottom() - (float) (note - lo) / (float) jmax (1, hi - lo) * area.getHeight(); };
    auto xOf = [&] (int i) { return area.getX() + colW * ((float) i + 0.5f); };

    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (11.0f, Font::bold)));
    g.drawText ("VOICE", r.getX() + 10, r.getY() + 10, 56, 14, Justification::left);
    g.drawText ("LEADING", r.getX() + 10, r.getY() + 24, 56, 14, Justification::left);
    int total = 0;
    for (int i = 1; i < v.count; ++i) total += movement (v.chords[(size_t) (i - 1)], v.chords[(size_t) i]);
    g.setFont (Font (FontOptions (11.0f)));
    g.drawText (String (total) + " st moved", r.getX() + 10, r.getBottom() - 24, 70, 14, Justification::left);

    // octave guide lines at each C
    for (int note = (lo / 12 + 1) * 12; note < hi; note += 12)
    {
        g.setColour (t.textDim.withAlpha (0.2f));
        g.drawHorizontalLine ((int) yOf (note), area.getX(), area.getRight());
        g.setColour (t.textDim.withAlpha (0.6f));
        g.drawText ("C" + String (note / 12 - 1), (int) area.getX() - 30, (int) yOf (note) - 7, 26, 14, Justification::right);
    }

    // lines from each note to the nearest note of the next chord
    for (int i = 0; i + 1 < v.count; ++i)
    {
        const auto& a = v.chords[(size_t) i];
        const auto& b = v.chords[(size_t) (i + 1)];
        for (int k = 0; k < a.count; ++k)
        {
            int best = b.notes[0];
            for (int j = 0; j < b.count; ++j)
                if (std::abs ((int) b.notes[(size_t) j] - (int) a.notes[(size_t) k]) < std::abs (best - (int) a.notes[(size_t) k])) best = b.notes[(size_t) j];
            const bool held = best == a.notes[(size_t) k];
            g.setColour (t.voiceLine.withAlpha (held ? 0.7f : 0.35f));
            g.drawLine (xOf (i) + 8, yOf (a.notes[(size_t) k]), xOf (i + 1) - 8, yOf (best), held ? 2.0f : 1.2f);
        }
    }
    const int playing = proc.slotPlaying();
    for (int i = 0; i < v.count; ++i)
        for (int k = 0; k < v.chords[(size_t) i].count; ++k)
        {
            const int note = v.chords[(size_t) i].notes[(size_t) k];
            const bool root = note % 12 == v.chords[(size_t) i].rootPc;
            auto dot = Rectangle<float> (14, 8).withCentre ({ xOf (i), yOf (note) });
            g.setColour (i == playing ? t.cardPlaying : (root ? t.accent2 : t.accent));
            g.fillRoundedRectangle (dot, 3);
        }
}

// ---- DragOutButton -------------------------------------------------------------------------------

void DragOutButton::mouseDrag (const MouseEvent& e)
{
    TextButton::mouseDrag (e);
    if (dragStarted || e.getDistanceFromDragStart() < 8) return;
    dragStarted = true;
    const auto f = proc.exportClip();
    if (f.existsAsFile())
        DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void DragOutButton::mouseUp (const MouseEvent& e)
{
    TextButton::mouseUp (e);
    if (! dragStarted && contains (e.getPosition()))
    {
        // a plain click reveals the exported clip instead
        const auto f = proc.exportClip();
        if (f.existsAsFile()) f.revealToUser();
    }
    dragStarted = false;
}

// ---- Content -------------------------------------------------------------------------------------

ChordPoolContent::ChordPoolContent (ChordPoolProcessor& p)
    : proc (p), strip (p, *this), voices (p, *this),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard), dragButton (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (strip);
    addAndMakeVisible (voices);

    // Harmony
    addBox ("KEY", "key", "The key. Minor pools name the minor tonic, Rave Piano names the major tonic.");
    addBox ("POOL", "pool", "Genre pool: which progressions and substitutions the writer draws from. Changing it rewrites the unlocked chords.");
    addBox ("LENGTH", "length", "Progression length: one chord per bar.");
    addBox ("COMPLEXITY", "complexity", "How far up each chord goes: triads, 7ths, 9ths or 11ths (13ths on dominants).");
    // Voicing
    addKnob ("VOICE LEAD", "voiceLead", "How hard the voicings try to move as little as possible. Low: root-position blocks. High: chords glide.");
    addKnob ("SPREAD", "spread", "Close position to drop-2 to wide open voicings with the root underneath.");
    addKnob ("REGISTER", "register", "Where the chords sit: the average note of each voicing stays near here.");
    addBox ("INVERSION", "invLock", "Lock every chord to one inversion, or Off to let voice leading choose.");
    // Play
    addBox ("TRIGGER", "trigger", "Held Key: each key press plays the next chord. Rhythm: hold a key and the chords play on the rhythm "
                                  "in time. Follow Host: the chords change on the bar while the host plays, no keys needed.");
    addBox ("RHYTHM", "rhythm", "The pattern used in Rhythm mode and for the dragged-out clip.");
    addKnob ("GATE", "gate", "Note length as a share of each rhythm hit.");
    addKnob ("VELOCITY", "velocity", "Output velocity (unless Key Velocity is on).");
    addKnob ("STRUM", "strum", "Spread the chord notes in time, low note first.");
    addToggle ("Key Velocity", "keyVel", "Use the velocity of the key you hold.");
    // Output
    addKnob ("CHANNEL", "outChannel", "MIDI channel for the chords.");
    addBox ("BASS FEED", "bassFeed", "Also send each chord's root (or the whole chord, root first) on the bass channel. "
                                    "Route that channel to Bassline Draft and it follows the progression.");
    addKnob ("BASS CH", "bassChannel", "MIDI channel for the bass feed.");
    addKnob ("BASS OCT", "bassOctave", "Octave of the bass feed root.");
    addToggle ("Host Sync", "sync", "Follow the host tempo and bar position. Off: run on the internal tempo.");
    addKnob ("BPM", "bpm", "Internal tempo, used when Host Sync is off or the host gives no tempo.");
    addToggle ("Preview", "preview", "A built-in keys sound so you can hear the chords without routing MIDI.");
    addKnob ("LEVEL", "previewLevel", "Preview keys level.");

    regenButton.setTooltip ("Write a new progression from the pool. Locked chords stay.");
    regenButton.onClick = [this] { proc.regenerate(); };
    unlockButton.setTooltip ("Unlock every chord.");
    unlockButton.onClick = [this] { proc.unlockAll(); };
    dragButton.setTooltip ("Drag into your DAW to drop the progression as a MIDI clip (with the bass feed if it's on). Click to reveal the file.");
    for (auto* b : { &regenButton, &unlockButton, (TextButton*) &dragButton }) addAndMakeVisible (b);

    keyboard.setAvailableRange (36, 96);
    keyboard.setKeyWidth (800.0f / 36.0f);
    keyboard.setLowestVisibleKey (36);
    addAndMakeVisible (keyboard);

    statusLabel.setJustificationType (Justification::centredRight);
    addAndMakeVisible (statusLabel);

    presetButton.setTooltip ("Presets");
    presetButton.onClick = [this] { showPresetMenu(); };
    prevButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + proc.getNumPrograms() - 1) % proc.getNumPrograms()); };
    nextButton.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    saveButton.onClick = [this] { savePresetDialog(); };
    for (auto* b : { &presetButton, &prevButton, &nextButton, &saveButton }) addAndMakeVisible (b);

    for (size_t i = 0; i < themes().size(); ++i) themeBox.addItem (themes()[i].name, (int) i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    themeBox.setTooltip ("UI theme");
    addAndMakeVisible (themeBox);
    const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
    for (int i = 0; i < 4; ++i) scaleBox.addItem (String (roundToInt (scales[i] * 100)) + "%", i + 1);
    scaleBox.setSelectedItemIndex (proc.uiScale < 0.9f ? 0 : proc.uiScale < 1.1f ? 1 : proc.uiScale < 1.4f ? 2 : 3, dontSendNotification);
    scaleBox.onChange = [this, scales]
    {
        proc.uiScale = scales[jlimit (0, 3, scaleBox.getSelectedItemIndex())];
        if (onScaleChange) onScaleChange (proc.uiScale);
    };
    scaleBox.setTooltip ("UI size");
    addAndMakeVisible (scaleBox);

    themeBox.setSelectedItemIndex (jlimit (0, (int) themes().size() - 1, proc.themeIndex), dontSendNotification);
    applyTheme (themeBox.getSelectedItemIndex());
    setSize (W, H);
    startTimerHz (30);
}

ChordPoolContent::~ChordPoolContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

ChordPoolContent::Knob& ChordPoolContent::addKnob (const String& label, const char* paramId, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 74, 16);
    k->slider.setTooltip (tip);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.params, paramId, k->slider);
    addAndMakeVisible (k->slider);
    byName[label] = &k->slider;
    knobs.push_back (std::move (k));
    return *knobs.back();
}

ChordPoolContent::Box& ChordPoolContent::addBox (const String& label, const char* paramId, const String& tip)
{
    auto b = std::make_unique<Box>();
    b->label = label;
    if (auto* prm = dynamic_cast<AudioParameterChoice*> (proc.params.getParameter (paramId)))
        b->box.addItemList (prm->choices, 1);
    b->box.setTooltip (tip);
    b->attach = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, paramId, b->box);
    addAndMakeVisible (b->box);
    byName[label] = &b->box;
    boxes.push_back (std::move (b));
    return *boxes.back();
}

ChordPoolContent::Toggle& ChordPoolContent::addToggle (const String& label, const char* paramId, const String& tip)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (label);
    t->button.setTooltip (tip);
    t->attach = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.params, paramId, t->button);
    addAndMakeVisible (t->button);
    byName[label] = &t->button;
    toggles.push_back (std::move (t));
    return *toggles.back();
}

void ChordPoolContent::placeRow (std::vector<Component*> items, Rectangle<int> area, int itemW)
{
    const int n = (int) items.size();
    if (n == 0) return;
    const int gap = n > 1 ? (area.getWidth() - n * itemW) / (n - 1) : 0;
    for (int i = 0; i < n; ++i) items[(size_t) i]->setBounds (area.getX() + i * (itemW + gap), area.getY(), itemW, area.getHeight());
}

void ChordPoolContent::resized()
{
    // header
    presetButton.setBounds (250, 12, 220, 28);
    prevButton.setBounds (474, 12, 28, 28);
    nextButton.setBounds (504, 12, 28, 28);
    saveButton.setBounds (536, 12, 60, 28);
    statusLabel.setBounds (600, 12, 190, 28);
    themeBox.setBounds (800, 12, 110, 28);
    scaleBox.setBounds (916, 12, 66, 28);

    strip.setBounds (20, 56, 960, 150);
    regenButton.setBounds (20, 214, 140, 30);
    unlockButton.setBounds (168, 214, 110, 30);
    dragButton.setBounds (830, 214, 150, 30);
    voices.setBounds (20, 252, 960, 104);

    panels.clear();
    const int py = 366, ph = 222;
    panels.push_back ({ "HARMONY", { 20, py, 200, ph } });
    panels.push_back ({ "VOICING", { 228, py, 220, ph } });
    panels.push_back ({ "PLAY", { 456, py, 250, ph } });
    panels.push_back ({ "OUTPUT", { 714, py, 266, ph } });

    auto box = [this] (const char* n) { return byName[n]; };
    // Harmony: four stacked boxes
    {
        auto a = panels[0].bounds.reduced (12).withTrimmedTop (22);
        for (auto* n : { "KEY", "POOL", "LENGTH", "COMPLEXITY" })
        {
            auto row = a.removeFromTop (46);
            box (n)->setBounds (row.withTrimmedTop (16).withHeight (26));
        }
    }
    // Voicing: 2x2
    {
        auto a = panels[1].bounds.reduced (10).withTrimmedTop (30);
        placeRow ({ box ("VOICE LEAD"), box ("SPREAD") }, a.removeFromTop (86), 80);
        a.removeFromTop (22);
        placeRow ({ box ("REGISTER") }, a.removeFromTop (86).removeFromLeft (80), 80);
        box ("INVERSION")->setBounds (a.getX() + 104, a.getY() - 60, 96, 26);
    }
    // Play
    {
        auto a = panels[2].bounds.reduced (10).withTrimmedTop (22);
        auto top = a.removeFromTop (46);
        box ("TRIGGER")->setBounds (top.removeFromLeft (112).withTrimmedTop (16).withHeight (26));
        top.removeFromLeft (8);
        box ("RHYTHM")->setBounds (top.withTrimmedTop (16).withHeight (26));
        a.removeFromTop (22);
        placeRow ({ box ("GATE"), box ("VELOCITY"), box ("STRUM") }, a.removeFromTop (86), 70);
        a.removeFromTop (6);
        box ("Key Velocity")->setBounds (a.removeFromTop (24).withWidth (160));
    }
    // Output
    {
        auto a = panels[3].bounds.reduced (10).withTrimmedTop (22);
        auto top = a.removeFromTop (46);
        box ("BASS FEED")->setBounds (top.removeFromLeft (110).withTrimmedTop (16).withHeight (26));
        top.removeFromLeft (10);
        box ("Host Sync")->setBounds (top.withTrimmedTop (18).withHeight (24));
        a.removeFromTop (22);
        placeRow ({ box ("CHANNEL"), box ("BASS CH"), box ("BASS OCT") }, a.removeFromTop (86), 66);
        a.removeFromTop (6);
        auto bottom = a.removeFromTop (30);
        box ("Preview")->setBounds (bottom.removeFromLeft (92));
        box ("BPM")->setVisible (true);
    }
    // BPM and LEVEL live in the header row of the keyboard strip to save room
    box ("BPM")->setBounds (910, 608, 70, 66);
    box ("LEVEL")->setBounds (834, 608, 70, 66);
    keyboard.setBounds (20, 610, 800, 60);
    background = {};
}

void ChordPoolContent::paint (Graphics& g)
{
    if (background.isNull() || background.getWidth() != W)
    {
        background = Image (Image::ARGB, W, H, true);
        Graphics bg (background);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (background, 0, 0);
    const auto& t = theme();

    // title
    g.setColour (t.text);
    g.setFont (Font (FontOptions (28.0f, Font::bold)));
    g.drawText ("CHORD POOL", 20, 8, 220, 34, Justification::left);
    g.setColour (t.accent);
    g.fillRect (20, 42, 64, 3);
    g.setColour (t.accent2);
    g.fillRect (86, 42, 32, 3);

    for (const auto& p : panels)
    {
        g.setColour (t.panel);
        g.fillRoundedRectangle (p.bounds.toFloat(), t.corner);
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (p.bounds.toFloat().reduced (0.5f), t.corner, 1.0f);
        g.setColour (t.accent);
        g.setFont (Font (FontOptions (12.0f, Font::bold)));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, 150, 16, Justification::left);
    }
    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (10.5f, Font::bold)));
    for (const auto& b : boxes)
    {
        const auto r = b->box.getBounds();
        g.drawText (b->label, r.getX(), r.getY() - 15, r.getWidth() + 40, 14, Justification::left);
    }
    for (const auto& k : knobs)
    {
        const auto r = k->slider.getBounds();
        g.drawText (k->label, r.getX() - 8, r.getY() - 14, r.getWidth() + 16, 14, Justification::centred);
    }
}

void ChordPoolContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    const auto& t = theme();
    for (auto& k : knobs)
    {
        k->slider.setColour (Slider::textBoxTextColourId, t.text);
        k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    }
    statusLabel.setColour (Label::textColourId, t.textDim);
    background = {};
    sendLookAndFeelChange();
    repaint();
}

void ChordPoolContent::showPresetMenu()
{
    PopupMenu m;
    const auto& f = factoryPresets();
    String lastCat;
    for (int i = 0; i < (int) f.size(); ++i)
    {
        if (String (f[(size_t) i].category) != lastCat) { lastCat = f[(size_t) i].category; m.addSectionHeader (lastCat); }
        m.addItem (i + 1, f[(size_t) i].name, true, proc.presetName == String (f[(size_t) i].name));
    }
    const auto users = proc.userPresetFiles();
    if (! users.isEmpty())
    {
        m.addSectionHeader ("User");
        for (int i = 0; i < users.size(); ++i) m.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    }
    m.addSeparator();
    m.addItem (2000, "Reveal preset folder");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton), [this, users] (int r)
    {
        if (r >= 1 && r < 1000) proc.setCurrentProgram (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadPresetFile (users[r - 1000]);
        else if (r == 2000) { auto d = ChordPoolProcessor::userPresetFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void ChordPoolContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name:", MessageBoxIconType::NoIcon, this);
    saveWindow->addTextEditor ("name", proc.presetName);
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

void ChordPoolContent::timerCallback()
{
    strip.tick();
    const int v = proc.progressionVersion.load(), s = proc.slotPlaying();
    if (v != shownVersion || s != shownSlot) { shownVersion = v; shownSlot = s; voices.repaint(); }
    if (proc.presetName != shownPreset) { shownPreset = proc.presetName; presetButton.setButtonText (shownPreset); }

    const auto ps = proc.playSettings();
    const bool rhythm = ps.trigger == Trigger::Rhythm;
    if (auto* r = byName["RHYTHM"]) r->setAlpha (rhythm ? 1.0f : 0.45f);
    if (auto* gk = byName["GATE"]) gk->setAlpha (rhythm ? 1.0f : 0.45f);
    const bool bass = ps.bassFeed != BassFeed::Off;
    for (auto* n : { "BASS CH", "BASS OCT" }) if (auto* c = byName[n]) c->setAlpha (bass ? 1.0f : 0.45f);
    const String status = String (proc.lastBpm.load(), 1) + " BPM  ·  " + (proc.isRunning() ? "playing" : "ready");
    if (statusLabel.getText() != status) statusLabel.setText (status, dontSendNotification);
}

// ---- Editor --------------------------------------------------------------------------------------

ChordPoolEditor::ChordPoolEditor (ChordPoolProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    content.onScaleChange = [this] (float s) { setScale (s); };
    setScale (proc.uiScale);
}

void ChordPoolEditor::setScale (float s)
{
    content.setTransform (AffineTransform::scale (s));
    setSize (roundToInt (ChordPoolContent::W * s), roundToInt (ChordPoolContent::H * s));
}

void ChordPoolEditor::resized() { content.setBounds (0, 0, ChordPoolContent::W, ChordPoolContent::H); }
} // namespace cpl
