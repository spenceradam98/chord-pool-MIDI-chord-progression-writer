#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace cpl
{
class ChordPoolContent;

// The progression as a row of chord cards. Click to audition, drag to reorder, click the lock
// corner (or right-click) to lock, right-click for the pool's other chords.
class ChordStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChordStrip (ChordPoolProcessor&, ChordPoolContent&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void tick();

private:
    juce::Rectangle<float> card (int i, int count) const;
    juce::Rectangle<float> lockArea (juce::Rectangle<float> c) const { return c.removeFromTop (22).removeFromRight (22); }
    int cardAt (juce::Point<float>) const;
    void showMenu (int slot);

    ChordPoolProcessor& proc;
    ChordPoolContent& owner;
    int hover = -1, dragFrom = -1, dragOver = -1, shownSlot = -2, shownVersion = -1;
    bool dragging = false;
};

// The voicings drawn as notes on a pitch axis, with lines for how each voice moves.
class VoiceView : public juce::Component
{
public:
    VoiceView (ChordPoolProcessor& p, ChordPoolContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;
private:
    ChordPoolProcessor& proc;
    ChordPoolContent& owner;
};

// Drag this into the DAW to drop the progression as a MIDI clip.
class DragOutButton : public juce::TextButton
{
public:
    explicit DragOutButton (ChordPoolProcessor& p) : juce::TextButton ("DRAG OUT CLIP"), proc (p) {}
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    ChordPoolProcessor& proc;
    bool dragStarted = false;
};

class ChordPoolContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1000, H = 680;

    explicit ChordPoolContent (ChordPoolProcessor&);
    ~ChordPoolContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    PoolLookAndFeel& lookAndFeel() { return lnf; }
    void refreshNow() { timerCallback(); }
    std::function<void (float)> onScaleChange;

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Box
    {
        juce::String label;
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
    };
    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; };

    Knob& addKnob (const juce::String& label, const char* paramId, const juce::String& tip);
    Box& addBox (const juce::String& label, const char* paramId, const juce::String& tip);
    Toggle& addToggle (const juce::String& label, const char* paramId, const juce::String& tip);
    void placeRow (std::vector<juce::Component*> items, juce::Rectangle<int> area, int itemW);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;

    ChordPoolProcessor& proc;
    PoolLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Box>> boxes;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<Panel> panels;
    std::map<juce::String, juce::Component*> byName;

    ChordStrip strip;
    VoiceView voices;
    juce::MidiKeyboardComponent keyboard;
    juce::TextButton regenButton { "REGENERATE" }, unlockButton { "UNLOCK ALL" };
    DragOutButton dragButton;
    juce::ComboBox themeBox, scaleBox;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::Label statusLabel;

    juce::Image background;
    juce::String shownPreset;
    int shownVersion = -1, shownSlot = -2;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordPoolContent)
};

class ChordPoolEditor : public juce::AudioProcessorEditor
{
public:
    explicit ChordPoolEditor (ChordPoolProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    ChordPoolContent& getContent() { return content; }
    void setScale (float s);

private:
    ChordPoolProcessor& proc;
    ChordPoolContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordPoolEditor)
};
} // namespace cpl
