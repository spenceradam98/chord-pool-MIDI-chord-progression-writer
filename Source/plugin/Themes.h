// UI themes. Each one changes the backdrop texture, the knob drawing and the chord-card style,
// not only the colours.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace cpl
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim, accent, accent2, knobFace, knobRim, track;
    juce::Colour card, cardPlaying, cardLocked, voiceLine;
    int knobStyle = 0;   // 0 glass dome, 1 rubber grip, 2 flat flyer disc, 3 bakelite pointer
    int texture = 0;     // 0 night glow, 1 leaf canopy, 2 halftone flyer, 3 vinyl grooves
    int cardStyle = 0;   // 0 frosted glass, 1 carved wood tag, 2 cut-out sticker, 3 dub plate label
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class PoolLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PoolLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;
    void paintCard (juce::Graphics&, juce::Rectangle<float> r, bool playing, bool locked, bool hover) const;

private:
    Theme t;
};
} // namespace cpl
