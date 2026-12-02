// Chord Pool's real-time MIDI engine: plays a voiced progression from held keys, on a rhythm,
// or following the host's bars, and sends the chords (or their roots) on a second channel for
// a bass-line plugin such as Bassline Draft. Plain C++17, no JUCE, no allocation in process().
#pragma once

#include "Voicing.h"

#include <atomic>
#include <vector>

namespace cpl
{

struct MidiEvent
{
    int sampleOffset = 0;
    uint8_t status = 0, data1 = 0, data2 = 0;
};

struct TransportInfo
{
    bool hostPlaying = false;
    double ppq = 0.0;     // quarter notes at block start (valid when playing)
    double bpm = 0.0;     // <= 0 when unknown
};

enum class Trigger : int { HeldKey = 0, Rhythm = 1, FollowHost = 2 };
enum class BassFeed : int { Off = 0, Roots = 1, Chords = 2 };

struct RhythmDef { const char* name; const char* steps; };   // 16 steps: X hit, - hold, . rest
const std::vector<RhythmDef>& rhythms();

struct PlaySettings
{
    bool enabled = true;
    Trigger trigger = Trigger::Rhythm;
    int rhythm = 0;
    float gate = 0.9f;            // 0.1..1 of the written length
    int velocity = 96;            // 1..127
    bool keyVelocity = false;     // use the held key's velocity instead
    float strumMs = 0.0f;         // 0..40, low note first
    int outChannel = 1;           // 1..16
    BassFeed bassFeed = BassFeed::Off;
    int bassChannel = 2;          // 1..16
    int bassOctave = 1;           // 0..3: the root sits in C0..C3
    bool syncToHost = true;
    float internalBpm = 130.0f;
};

struct ClipNote
{
    double beat = 0, length = 0;
    int note = 60, velocity = 96, channel = 1;
};

class Engine
{
public:
    Engine();
    void prepare (double sampleRate);
    void reset();

    void setSettings (const PlaySettings& s);
    const PlaySettings& getSettings() const { return settings; }
    void setProgression (const VoicedProgression& p) { prog = p; if (prog.count > 0) slot %= prog.count; }

    // Plays one slot now for `seconds` (clicking a chord in the editor).
    void audition (int slotIndex, double seconds = 0.8);

    // `in` must be sorted by sampleOffset. Output is appended in time order.
    void process (const std::vector<MidiEvent>& in, std::vector<MidiEvent>& out, int numSamples, const TransportInfo& tr);

    // An offline render of the progression as a clip: `bars` bars (one chord per bar).
    static std::vector<ClipNote> renderClip (const VoicedProgression& p, const PlaySettings& s, int bars);

    std::atomic<int> uiSlot { -1 };          // the slot sounding now (-1 when silent)
    std::atomic<bool> uiRunning { false };

private:
    struct Pending { long long at; uint8_t status, note, vel; };
    static int chordNotes (const Voiced& v, const PlaySettings& s, uint8_t* notes, uint8_t* chans);
    void schedule (long long at, uint8_t status, uint8_t note, uint8_t vel);
    void emit (long long at, uint8_t status, uint8_t note, uint8_t vel, std::vector<MidiEvent>& out);
    void flushUntil (long long until, std::vector<MidiEvent>& out);
    void startChord (int slotIndex, long long at, long long offAt, int vel, bool legato, std::vector<MidiEvent>& out);
    void stopChord (long long at, std::vector<MidiEvent>& out);
    void allOff (long long at, std::vector<MidiEvent>& out);
    void fireStep (long long k, long long at, std::vector<MidiEvent>& out);
    void runClock (long long from, long long to, const TransportInfo& tr, bool hostRun, std::vector<MidiEvent>& out);
    int velocityNow() const;
    double stepToSamples (double beats) const { return beats * 60.0 / bpm * sampleRate; }

    PlaySettings settings;
    VoicedProgression prog;
    double sampleRate = 48000.0, bpm = 120.0;
    long long now = 0;                      // samples since prepare at block start
    int blockLen = 1;
    bool pendingAllOff = false;

    std::array<uint8_t, 128> held {};
    int heldCount = 0, lastVel = 100;

    // the chord sounding
    std::array<uint8_t, kMaxVoices * 2> soundNotes {};
    std::array<uint8_t, kMaxVoices * 2> soundChans {};
    int soundCount = 0;
    int slot = 0;
    bool heldStarted = false;

    // clock
    bool running = false, wasHost = false;
    double freeBeat = 0.0, expectedPpq = -1.0e9;
    long long freeStart = 0, lastStep = -1;

    std::atomic<int> auditionSlot { -1 };
    double auditionSeconds = 0.8;

    std::array<int, 16 * 128> noteOnCount {};   // per channel, to close every note on a stop
    std::vector<Pending> pending;
};

} // namespace cpl
