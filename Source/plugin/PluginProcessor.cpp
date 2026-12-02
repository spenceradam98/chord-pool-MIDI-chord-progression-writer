#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace cpl
{
namespace
{
    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }
    juce::String ms (float v, int) { return juce::String (v, 1) + " ms"; }
    juce::String noteLabel (int n, int) { return juce::String (noteName (n)) + juce::String (n / 12 - 1); }
    juce::String octLabel (int o, int) { return "C" + juce::String (o); }
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordPoolProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto id = [] (const char* s) { return ParameterID { s, 1 }; };
    auto fAttr = [] (auto fn) { return AudioParameterFloatAttributes().withStringFromValueFunction (fn); };
    auto iAttr = [] (auto fn) { return AudioParameterIntAttributes().withStringFromValueFunction (fn); };

    StringArray keys, poolNames, rhythmNames;
    for (int k = 0; k < 12; ++k) keys.add (noteName (k));
    for (const auto& pl : pools()) poolNames.add (pl.name);
    for (const auto& r : rhythms()) rhythmNames.add (r.name);

    l.add (std::make_unique<AudioParameterBool> (id ("enabled"), "On", true));
    l.add (std::make_unique<AudioParameterChoice> (id ("key"), "Key", keys, 9));
    l.add (std::make_unique<AudioParameterChoice> (id ("pool"), "Pool", poolNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (id ("length"), "Length", StringArray { "2 bars", "4 bars", "8 bars" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (id ("complexity"), "Complexity", StringArray { "Triads", "7ths", "9ths", "11ths" }, 2));
    l.add (std::make_unique<AudioParameterFloat> (id ("voiceLead"), "Voice Leading", NormalisableRange<float> (0.0f, 1.0f), 0.8f, fAttr (pct)));
    l.add (std::make_unique<AudioParameterFloat> (id ("spread"), "Spread", NormalisableRange<float> (0.0f, 1.0f), 0.0f, fAttr (pct)));
    l.add (std::make_unique<AudioParameterChoice> (id ("invLock"), "Inversion Lock", StringArray { "Off", "Root", "1st", "2nd", "3rd" }, 0));
    l.add (std::make_unique<AudioParameterInt> (id ("register"), "Register", 40, 80, 60, iAttr (noteLabel)));
    l.add (std::make_unique<AudioParameterChoice> (id ("trigger"), "Trigger", StringArray { "Held Key", "Rhythm", "Follow Host" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (id ("rhythm"), "Rhythm", rhythmNames, 0));
    l.add (std::make_unique<AudioParameterFloat> (id ("gate"), "Gate", NormalisableRange<float> (0.1f, 1.0f), 0.9f, fAttr (pct)));
    l.add (std::make_unique<AudioParameterInt> (id ("velocity"), "Velocity", 1, 127, 96));
    l.add (std::make_unique<AudioParameterBool> (id ("keyVel"), "Key Velocity", false));
    l.add (std::make_unique<AudioParameterFloat> (id ("strum"), "Strum", NormalisableRange<float> (0.0f, 40.0f), 0.0f, fAttr (ms)));
    l.add (std::make_unique<AudioParameterInt> (id ("outChannel"), "Output Channel", 1, 16, 1));
    l.add (std::make_unique<AudioParameterChoice> (id ("bassFeed"), "Bass Feed", StringArray { "Off", "Roots", "Chords" }, 0));
    l.add (std::make_unique<AudioParameterInt> (id ("bassChannel"), "Bass Channel", 1, 16, 2));
    l.add (std::make_unique<AudioParameterInt> (id ("bassOctave"), "Bass Octave", 0, 3, 1, iAttr (octLabel)));
    l.add (std::make_unique<AudioParameterBool> (id ("sync"), "Host Sync", true));
    l.add (std::make_unique<AudioParameterFloat> (id ("bpm"), "Internal BPM", NormalisableRange<float> (60.0f, 200.0f, 0.1f), 130.0f));
    l.add (std::make_unique<AudioParameterBool> (id ("preview"), "Preview Keys", false));
    l.add (std::make_unique<AudioParameterFloat> (id ("previewLevel"), "Preview Level", NormalisableRange<float> (0.0f, 1.0f), 0.7f, fAttr (pct)));
    return l;
}

juce::AudioProcessor::BusesProperties ChordPoolProcessor::makeBuses()
{
#if JucePlugin_IsMidiEffect
    return BusesProperties();
#else
    return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
#endif
}

ChordPoolProcessor::ChordPoolProcessor()
    : AudioProcessor (makeBuses()),
      params (*this, nullptr, "ChordPoolParams", createLayout())
{
    midiIn.reserve (2048);
    midiOut.reserve (4096);
    loadPreset (factoryPresets().front());
    if (wrapperType == wrapperType_Standalone)
        setParam ("preview", 1.0f);   // standalone: audible out of the box
    refreshNow();
    startTimerHz (20);
}

ChordPoolProcessor::~ChordPoolProcessor() { stopTimer(); }

bool ChordPoolProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

bool ChordPoolProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
#else
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
#endif
}

void ChordPoolProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    preview.prepare (sampleRate);
    keyboardState.reset();
    voicedDirty = true;
}

void ChordPoolProcessor::setParam (const char* id, float plainValue)
{
    if (auto* prm = params.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
}

VoicingSettings ChordPoolProcessor::voicingSettings() const
{
    VoicingSettings v;
    v.key = (int) p ("key");
    v.complexity = (int) p ("complexity");
    v.voiceLeading = p ("voiceLead");
    v.spread = p ("spread");
    v.inversionLock = (int) p ("invLock") - 1;
    v.center = (int) p ("register");
    return v;
}

PlaySettings ChordPoolProcessor::playSettings() const
{
    PlaySettings s;
    s.enabled = p ("enabled") > 0.5f;
    s.trigger = (Trigger) juce::jlimit (0, 2, (int) p ("trigger"));
    s.rhythm = (int) p ("rhythm");
    s.gate = p ("gate");
    s.velocity = (int) p ("velocity");
    s.keyVelocity = p ("keyVel") > 0.5f;
    s.strumMs = p ("strum");
    s.outChannel = (int) p ("outChannel");
    s.bassFeed = (BassFeed) juce::jlimit (0, 2, (int) p ("bassFeed"));
    s.bassChannel = (int) p ("bassChannel");
    s.bassOctave = (int) p ("bassOctave");
    s.syncToHost = p ("sync") > 0.5f;
    s.internalBpm = p ("bpm");
    return s;
}

// ---- progression (message thread) --------------------------------------------------------------

Progression ChordPoolProcessor::getProgression() const
{
    const juce::SpinLock::ScopedLockType lock (progLock);
    return progression;
}

VoicedProgression ChordPoolProcessor::getVoiced() const
{
    const juce::SpinLock::ScopedLockType lock (progLock);
    return voiced;
}

void ChordPoolProcessor::revoice()
{
    const auto v = voiceProgression (getProgression(), voicingSettings());
    {
        const juce::SpinLock::ScopedLockType lock (progLock);
        voiced = v;
    }
    voicedDirty = true;
    ++progressionVersion;
}

void ChordPoolProcessor::setProgression (const Progression& np)
{
    {
        const juce::SpinLock::ScopedLockType lock (progLock);
        progression = np;
    }
    revoice();
}

void ChordPoolProcessor::regenerate()
{
    seed = seed * 1103515245u + 12345u;
    if (seed == 0) seed = 1;
    setProgression (generate (poolIndex(), barsCount(), seed, getProgression()));
}

void ChordPoolProcessor::toggleLock (int slot)
{
    auto pr = getProgression();
    if (juce::isPositiveAndBelow (slot, (int) pr.size())) { pr[(size_t) slot].locked = ! pr[(size_t) slot].locked; setProgression (pr); }
}

void ChordPoolProcessor::setChord (int slot, const ChordSpec& c)
{
    auto pr = getProgression();
    if (juce::isPositiveAndBelow (slot, (int) pr.size())) { pr[(size_t) slot].chord = c; pr[(size_t) slot].locked = true; setProgression (pr); }
}

void ChordPoolProcessor::moveChord (int from, int to)
{
    auto pr = getProgression();
    moveSlot (pr, from, to);
    setProgression (pr);
}

void ChordPoolProcessor::unlockAll()
{
    auto pr = getProgression();
    for (auto& s : pr) s.locked = false;
    setProgression (pr);
}

void ChordPoolProcessor::timerCallback()
{
    const int pool = poolIndex(), bars = barsCount();
    if (pool != lastPool || bars != lastBars)
    {
        const bool first = lastPool < 0;
        lastPool = pool; lastBars = bars;
        auto current = getProgression();
        if (! first || current.empty() || (int) current.size() != bars)
            setProgression (generate (pool, bars, seed, current));
    }
    const auto v = voicingSettings();
    const auto key = juce::String (v.key) + "/" + juce::String (v.complexity) + "/" + juce::String (v.voiceLeading, 3) + "/"
                   + juce::String (v.spread, 3) + "/" + juce::String (v.inversionLock) + "/" + juce::String (v.center);
    if (key != lastVoicingKey)
    {
        lastVoicingKey = key;
        revoice();
    }
}

// ---- audio ---------------------------------------------------------------------------------------

void ChordPoolProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (voicedDirty.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (progLock);
        if (lock.isLocked())
        {
            engine.setProgression (voiced);
            voicedDirty = false;
        }
    }
    const auto settings = playSettings();
    engine.setSettings (settings);

    TransportInfo tr;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            tr.hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) tr.ppq = *ppq;
            else tr.hostPlaying = false;
            if (auto bpm = pos->getBpm()) tr.bpm = *bpm;
        }
    }
    if (wrapperType == wrapperType_Standalone) { tr.hostPlaying = false; tr.bpm = 0.0; }
    lastBpm = (settings.syncToHost && tr.bpm > 1.0) ? tr.bpm : (double) settings.internalBpm;

    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    midiIn.clear();
    juce::MidiBuffer passThroughLong;   // sysex and other long messages pass straight through
    for (const auto m : midi)
    {
        if (m.numBytes >= 1 && m.numBytes <= 3)
            midiIn.push_back ({ m.samplePosition, m.data[0],
                                (uint8_t) (m.numBytes > 1 ? m.data[1] : 0),
                                (uint8_t) (m.numBytes > 2 ? m.data[2] : 0) });
        else
            passThroughLong.addEvent (m.data, m.numBytes, m.samplePosition);
    }

    midiOut.clear();
    engine.process (midiIn, midiOut, n, tr);

    midi.clear();
    midi.addEvents (passThroughLong, 0, n, 0);

    const bool usePreview = p ("preview") > 0.5f && buffer.getNumChannels() > 0;
    const float level = p ("previewLevel");
    int rendered = 0;
    float* left = buffer.getNumChannels() > 0 ? buffer.getWritePointer (0) : nullptr;
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;

    for (auto& e : midiOut)
    {
        const int type = e.status & 0xF0;
        const int len = juce::jlimit (1, 3, juce::MidiMessage::getMessageLengthFromFirstByte (e.status));
        const uint8_t bytes[3] = { e.status, e.data1, e.data2 };
        const int pos = juce::jlimit (0, juce::jmax (0, n - 1), e.sampleOffset);
        midi.addEvent (bytes, len, pos);

        if (type == 0x90 && e.data2 > 0) ++outputActivity;
        // the preview plays the chords only, not the bass feed
        const bool chordChannel = (e.status & 15) == settings.outChannel - 1;
        if (usePreview && chordChannel)
        {
            if (pos > rendered) { preview.render (left, right, rendered, pos - rendered, level); rendered = pos; }
            if (type == 0x90 && e.data2 > 0) preview.noteOn (e.status & 15, e.data1, e.data2);
            else if (type == 0x80 || type == 0x90) preview.noteOff (e.status & 15, e.data1);
        }
    }
    if (usePreview)
    {
        if (n > rendered) preview.render (left, right, rendered, n - rendered, level);
    }
    else
        preview.allOff();

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
}

// ---- clip ----------------------------------------------------------------------------------------

void ChordPoolProcessor::writeClip (const std::vector<ClipNote>& notes, double bpm, int bars, juce::OutputStream& out)
{
    constexpr int ppq = 960;
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / juce::jmax (1.0, bpm))), 0.0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);
    for (const auto& nt : notes)
    {
        const double on = std::round (nt.beat * ppq);
        const double off = juce::jmax (on + 1.0, std::round ((nt.beat + nt.length) * ppq));
        seq.addEvent (juce::MidiMessage::noteOn (nt.channel, nt.note, (juce::uint8) nt.velocity), on);
        seq.addEvent (juce::MidiMessage::noteOff (nt.channel, nt.note), off);
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), (double) bars * 4 * ppq);
    seq.sort();
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ppq);
    mf.addTrack (seq);
    mf.writeTo (out, 1);
}

juce::File ChordPoolProcessor::exportClip()
{
    const auto v = getVoiced();
    const int bars = juce::jmax (1, v.count);
    auto s = playSettings();
    const auto notes = Engine::renderClip (v, s, bars);

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Chord Pool");
    dir.createDirectory();
    const auto vs = voicingSettings();
    juce::String name = juce::String (noteName (vs.key)) + (pools()[(size_t) juce::jlimit (0, (int) pools().size() - 1, poolIndex())].majorKey ? "" : "m")
                      + " " + pools()[(size_t) juce::jlimit (0, (int) pools().size() - 1, poolIndex())].name + " " + juce::String (bars) + " bars";
    auto f = dir.getChildFile (juce::File::createLegalFileName (name) + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return {};
    writeClip (notes, lastBpm.load(), bars, os);
    os.flush();
    return f;
}

// ---- presets -------------------------------------------------------------------------------------

void ChordPoolProcessor::loadPreset (const Preset& pr)
{
    setParam ("key", (float) pr.voicing.key);
    setParam ("pool", (float) pr.pool);
    setParam ("length", (float) (pr.bars == 2 ? 0 : pr.bars == 8 ? 2 : 1));
    setParam ("complexity", (float) pr.voicing.complexity);
    setParam ("voiceLead", pr.voicing.voiceLeading);
    setParam ("spread", pr.voicing.spread);
    setParam ("invLock", (float) (pr.voicing.inversionLock + 1));
    setParam ("register", (float) pr.voicing.center);
    setParam ("trigger", (float) pr.trigger);
    setParam ("rhythm", (float) pr.rhythm);
    setParam ("gate", pr.gate);
    setParam ("velocity", (float) pr.velocity);
    setParam ("strum", (float) pr.strumMs);
    // On/off, channels, bass feed, sync, tempo and preview are setup, not part of a preset.
    seed = pr.seed;
    lastPool = (int) pr.pool;
    lastBars = pr.bars;
    setProgression (pr.progression.empty() ? generate (pr.pool, pr.bars, pr.seed) : pr.progression);
    presetName = pr.name;
}

Preset ChordPoolProcessor::makePreset (const juce::String& name) const
{
    Preset pr;
    pr.name = name.toStdString();
    pr.category = "User";
    pr.pool = poolIndex();
    pr.bars = barsCount();
    pr.seed = seed;
    pr.voicing = voicingSettings();
    const auto s = playSettings();
    pr.trigger = (int) s.trigger;
    pr.rhythm = s.rhythm;
    pr.gate = s.gate;
    pr.velocity = s.velocity;
    pr.strumMs = juce::roundToInt (s.strumMs);
    pr.progression = getProgression();
    return pr;
}

int ChordPoolProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

void ChordPoolProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, (int) factoryPresets().size()))
    {
        currentProgram = index;
        loadPreset (factoryPresets()[(size_t) index]);
    }
}

const juce::String ChordPoolProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) factoryPresets().size())
               ? juce::String (factoryPresets()[(size_t) index].name) : juce::String();
}

juce::File ChordPoolProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Chord Pool Audio").getChildFile ("Chord Pool").getChildFile ("Presets");
}

juce::Array<juce::File> ChordPoolProcessor::userPresetFiles() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.cpool");
    files.sort();
    return files;
}

bool ChordPoolProcessor::saveUserPreset (const juce::String& name)
{
    auto folder = userPresetFolder();
    if (! folder.createDirectory()) return false;
    const auto safe = juce::File::createLegalFileName (name.trim().isEmpty() ? "Untitled" : name.trim());
    presetName = safe;
    return folder.getChildFile (safe + ".cpool").replaceWithText (toText (makePreset (safe)));
}

bool ChordPoolProcessor::loadPresetFile (const juce::File& f)
{
    Preset pr;
    if (! fromText (f.loadFileAsString().toStdString(), pr)) return false;
    if (pr.name.empty() || pr.name == "Init") pr.name = f.getFileNameWithoutExtension().toStdString();
    loadPreset (pr);
    return true;
}

// ---- state ---------------------------------------------------------------------------------------

void ChordPoolProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    auto* extra = xml->createNewChildElement ("ChordPool");
    extra->setAttribute ("progression", juce::String (progressionToText (getProgression())));
    extra->setAttribute ("seed", juce::String ((juce::int64) seed));
    extra->setAttribute ("presetName", presetName);
    extra->setAttribute ("theme", themeIndex);
    extra->setAttribute ("scale", (double) uiScale);
    copyXmlToBinary (*xml, destData);
}

void ChordPoolProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;
    Progression pr;
    bool haveProg = false;
    if (auto* extra = xml->getChildByName ("ChordPool"))
    {
        haveProg = progressionFromText (extra->getStringAttribute ("progression").toStdString(), pr);
        seed = (uint32_t) extra->getStringAttribute ("seed", "1").getLargeIntValue();
        presetName = extra->getStringAttribute ("presetName", "Init");
        themeIndex = extra->getIntAttribute ("theme", 0);
        uiScale = (float) extra->getDoubleAttribute ("scale", 1.0);
        xml->removeChildElement (extra, true);
    }
    if (xml->hasTagName (params.state.getType()))
        params.replaceState (juce::ValueTree::fromXml (*xml));
    lastPool = poolIndex();
    lastBars = barsCount();
    if (haveProg) setProgression (pr);
    else setProgression (generate (lastPool, lastBars, seed));
    lastVoicingKey.clear();
    refreshNow();
}

juce::AudioProcessorEditor* ChordPoolProcessor::createEditor() { return new ChordPoolEditor (*this); }
} // namespace cpl

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new cpl::ChordPoolProcessor(); }
