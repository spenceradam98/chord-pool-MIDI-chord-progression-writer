#pragma once

#include "Engine.h"
#include "Presets.h"
#include "PreviewKeys.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace cpl
{
class ChordPoolProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    ChordPoolProcessor();
    ~ChordPoolProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Chord Pool"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- used by the editor (message thread) ----
    juce::AudioProcessorValueTreeState params;
    juce::MidiKeyboardState keyboardState;

    Progression getProgression() const;
    void setProgression (const Progression& p);       // edits: reorder, lock, replace a chord
    void regenerate();                                // new seed; locked chords stay
    void toggleLock (int slot);
    void setChord (int slot, const ChordSpec& c);
    void moveChord (int from, int to);
    void unlockAll();
    void audition (int slot) { engine.audition (slot); }
    VoicedProgression getVoiced() const;
    std::atomic<int> progressionVersion { 0 };       // bumps on every change, for the editor

    VoicingSettings voicingSettings() const;
    PlaySettings playSettings() const;
    int poolIndex() const { return (int) p ("pool"); }
    int barsCount() const { static const int b[] = { 2, 4, 8 }; return b[juce::jlimit (0, 2, (int) p ("length"))]; }
    int slotPlaying() const { return engine.uiSlot.load(); }
    bool isRunning() const { return engine.uiRunning.load(); }

    void loadPreset (const Preset& p);
    Preset makePreset (const juce::String& name) const;
    void setParam (const char* id, float plainValue);
    static juce::File userPresetFolder();
    juce::Array<juce::File> userPresetFiles() const;
    bool saveUserPreset (const juce::String& name);
    bool loadPresetFile (const juce::File& f);

    juce::File exportClip();                         // writes the progression as a .mid to the temp folder
    static void writeClip (const std::vector<ClipNote>& notes, double bpm, int bars, juce::OutputStream& out);

    void refreshNow() { timerCallback(); }           // apply parameter changes at once (tests)

    juce::String presetName { "Init" };
    int themeIndex = 0;
    float uiScale = 1.0f;
    std::atomic<double> lastBpm { 130.0 };
    std::atomic<int> outputActivity { 0 };
    uint32_t getSeed() const { return seed; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties makeBuses();
    float p (const char* id) const { return params.getRawParameterValue (id)->load(); }
    void timerCallback() override;                   // watches pool/length and voicing params
    void revoice();

    Engine engine;
    PreviewKeys preview;

    mutable juce::SpinLock progLock;
    Progression progression;                         // guarded by progLock (message thread writes)
    VoicedProgression voiced;                        // guarded by progLock
    std::atomic<bool> voicedDirty { true };
    uint32_t seed = 1;
    int lastPool = -1, lastBars = -1;
    juce::String lastVoicingKey;

    std::vector<MidiEvent> midiIn, midiOut;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordPoolProcessor)
};
} // namespace cpl
