// Renders the editor to PNGs (one per theme) for the docs, smoke-tests the processor (presets,
// regenerate with locks, state round trip, MIDI in -> chords out, clip export), and, if paths to
// built VST3 bundles are given, loads each one like a host would.
#include "../Source/plugin/PluginEditor.h"
#include "Presets.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    cpl::ChordPoolProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.setCurrentProgram (1);   // Vocal Space
    proc.refreshNow();
    check (proc.presetName == "Vocal Space", "factory preset loads");
    check (proc.getProgression().size() == 4, "preset progression has 4 chords");

    // regenerate keeps a locked chord
    proc.toggleLock (2);
    const auto locked = proc.getProgression()[2].chord;
    for (int i = 0; i < 5; ++i) proc.regenerate();
    check (proc.getProgression()[2].chord == locked && proc.getProgression()[2].locked, "regenerate keeps the locked chord");
    proc.setCurrentProgram (1);
    proc.refreshNow();

    // hold a key in Held Key mode: chord notes come out, the preview makes sound
    proc.setParam ("trigger", 0.0f);
    proc.setParam ("preview", 1.0f);
    juce::AudioBuffer<float> buf (2, 512);
    int notesOut = 0;
    double peak = 0;
    for (int b = 0; b < 40; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        buf.clear();
        proc.processBlock (buf, midi);
        for (const auto m : midi) if (m.getMessage().isNoteOn()) ++notesOut;
        peak = juce::jmax (peak, (double) buf.getMagnitude (0, 512));
    }
    check (notesOut >= 3, "a held key plays a chord (" + juce::String (notesOut) + " notes)");
    check (peak > 0.01, "preview keys sound (peak " + juce::String (peak, 3) + ")");

    // themes
    for (int t = 0; t < (int) cpl::themes().size(); ++t)
    {
        proc.themeIndex = t;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        if (auto* e = dynamic_cast<cpl::ChordPoolEditor*> (ed.get())) { e->setScale (1.0f); e->getContent().refreshNow(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto name = cpl::themes()[(size_t) t].name.toLowerCase().replaceCharacter (' ', '-');
        juce::FileOutputStream os (outDir.getChildFile ("theme-" + name + ".png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    }

    // state round trip keeps the progression, locks, parameters and UI settings
    {
        proc.toggleLock (1);
        proc.themeIndex = 2; proc.uiScale = 1.25f;
        proc.setParam ("spread", 0.66f);
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        cpl::ChordPoolProcessor p2;
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (cpl::progressionToText (p2.getProgression()) == cpl::progressionToText (proc.getProgression()), "progression and locks restored");
        check (p2.themeIndex == 2 && std::abs (p2.uiScale - 1.25f) < 1e-6f, "theme and scale restored");
        check (std::abs (p2.params.getRawParameterValue ("spread")->load() - 0.66f) < 1e-3f, "parameters restored");
        check (p2.getSeed() == proc.getSeed(), "seed restored");
    }
    // user preset save / load
    {
        const auto name = juce::String ("zz-snapshot-test-") + juce::String (juce::Time::currentTimeMillis());
        const auto before = cpl::progressionToText (proc.getProgression());
        check (proc.saveUserPreset (name), "user preset saves");
        proc.setCurrentProgram (0);
        const auto f = cpl::ChordPoolProcessor::userPresetFolder().getChildFile (name + ".cpool");
        check (proc.loadPresetFile (f) && cpl::progressionToText (proc.getProgression()) == before, "user preset loads with its progression");
        f.deleteFile();
    }
    // clip export
    {
        const auto f = proc.exportClip();
        juce::FileInputStream is (f);
        juce::MidiFile mf;
        check (f.existsAsFile() && mf.readFrom (is) && mf.getNumTracks() == 1, "clip exports as a MIDI file");
        int ons = 0;
        if (mf.getNumTracks() > 0) for (auto* ev : *mf.getTrack (0)) if (ev->message.isNoteOn()) ++ons;
        check (ons >= 12, "clip holds the chords (" + juce::String (ons) + " notes)");
        f.deleteFile();
    }

    juce::VST3PluginFormat vst3;
    for (int i = 2; i < argc; ++i)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        vst3.findAllTypesForFile (found, argv[i]);
        check (found.size() == 1, "found plugin in " + juce::String (argv[i]));
        if (found.isEmpty()) continue;
        juce::String err;
        auto inst = vst3.createInstanceFromDescription (*found[0], 48000.0, 512, err);
        check (inst != nullptr, "instantiated " + found[0]->name + " " + err);
        if (inst == nullptr) continue;
        std::printf ("      %s: instrument=%d outputs=%d midiIn=%d midiOut=%d programs=%d\n", found[0]->name.toRawUTF8(), (int) found[0]->isInstrument,
                     inst->getTotalNumOutputChannels(), (int) inst->acceptsMidi(), (int) inst->producesMidi(), inst->getNumPrograms());
        inst->prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> b (juce::jmax (2, inst->getTotalNumOutputChannels()), 512);
        juce::MidiBuffer m;
        int outNotes = 0;
        for (int k = 0; k < 20; ++k)
        {
            b.clear(); m.clear();
            if (k == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 110), 0);
            inst->processBlock (b, m);
            for (const auto mm : m) if (mm.getMessage().isNoteOn()) ++outNotes;
        }
        check (outNotes >= 3, found[0]->name + " sends chord notes (" + juce::String (outNotes) + ")");
        std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
        check (ed != nullptr, "editor opens");
        ed.reset();
        inst->releaseResources();
    }
    return failures == 0 ? 0 : 1;
}
