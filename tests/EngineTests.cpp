// Chord Pool engine tests. Plain C++17, no framework: prints each check, exits non-zero on failure.
#include "Engine.h"
#include "Presets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

using namespace cpl;

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static ChordSpec C (const char* t) { ChordSpec c; parseChord (t, c); return c; }

static void testTheory()
{
    ChordSpec c;
    CHECK (parseChord ("bVI:M", c) && c.degree == 8 && c.family == Family::Major);
    CHECK (parseChord ("i:m", c) && c.degree == 0 && c.family == Family::Minor);
    CHECK (parseChord ("#iv:o", c) && c.degree == 6 && c.family == Family::Dim);
    CHECK (parseChord ("V:7", c) && c.degree == 7 && c.family == Family::Dominant);
    CHECK (! parseChord ("X:m", c));
    CHECK (! parseChord ("I:q", c));
    CHECK (! parseChord ("Im", c));
    CHECK (chordToken (C ("bVI:M")) == "bVI:M");
    CHECK (chordToken (C ("ii:h")) == "ii:h");
    CHECK (chordToken (C ("iv:m")) == "iv:m");

    CHECK (chordIntervals (Family::Minor, 0) == (std::vector<int> { 0, 3, 7 }));
    CHECK (chordIntervals (Family::Minor, 2) == (std::vector<int> { 0, 3, 7, 10, 14 }));
    CHECK (chordIntervals (Family::Major, 1) == (std::vector<int> { 0, 4, 7, 11 }));
    CHECK (chordIntervals (Family::Dim, 3) == (std::vector<int> { 0, 3, 6, 9 }));

    CHECK (chordName (C ("i:m"), 9, 2) == "Am9");
    CHECK (chordName (C ("bVI:M"), 9, 1) == "Fmaj7");
    CHECK (chordName (C ("V:7"), 0, 3) == "G13");
    CHECK (chordName (C ("IV:s"), 0, 1) == "F7sus4");
    CHECK (romanName (C ("i:m"), 2) == "i9");
    CHECK (romanName (C ("bVI:M"), 1) == "bVImaj7");
    CHECK (romanName (C ("ii:h"), 1) == "ii7b5");
}

static void testPools()
{
    CHECK (pools().size() == 6);
    for (int p = 0; p < (int) pools().size(); ++p)
    {
        for (const auto& t : pools()[(size_t) p].templates)
            for (auto* tok : t) { ChordSpec c; CHECK (parseChord (tok, c)); }
        for (const auto& s : pools()[(size_t) p].subs)
        {
            ChordSpec a, b;
            CHECK (parseChord (s.first, a) && parseChord (s.second, b));
        }
        CHECK (vocabulary (p).size() >= 4);
    }
}

static void testGenerator()
{
    for (int pool = 0; pool < (int) pools().size(); ++pool)
        for (int bars : { 2, 4, 8 })
        {
            auto a = generate (pool, bars, 1234);
            auto b = generate (pool, bars, 1234);
            CHECK ((int) a.size() == bars);
            CHECK (progressionToText (a) == progressionToText (b));   // same seed, same progression
            CHECK (a.front().chord.degree == 0);                       // opens on the tonic
        }

    // different seeds give variety
    std::set<std::string> seen;
    for (uint32_t s = 1; s <= 40; ++s) seen.insert (progressionToText (generate (0, 4, s)));
    CHECK (seen.size() >= 5);

    // locks survive regeneration
    auto p = generate (1, 4, 7);
    p[2].chord = C ("bII:7");
    p[2].locked = true;
    for (uint32_t s = 100; s < 120; ++s)
    {
        auto q = generate (1, 4, s, p);
        CHECK (q[2].chord == C ("bII:7") && q[2].locked);
    }
    // locks beyond a shorter length are dropped, the rest kept
    auto shorter = generate (1, 2, 5, p);
    CHECK (shorter.size() == 2);

    // text round trip, including locks
    Progression r;
    CHECK (progressionFromText (progressionToText (p), r));
    CHECK (progressionToText (r) == progressionToText (p));
    CHECK (! progressionFromText ("", r));
    CHECK (! progressionFromText ("i:m nonsense", r));

    // reorder
    Progression m;
    progressionFromText ("i:m iv:m bVII:7 bIII:M", m);
    moveSlot (m, 0, 3);
    CHECK (progressionToText (m) == "iv:m bVII:7 bIII:M i:m");
    moveSlot (m, 9, 0);   // out of range: no change
    CHECK (progressionToText (m) == "iv:m bVII:7 bIII:M i:m");
}

static int totalMovement (const VoicedProgression& v)
{
    int sum = 0;
    for (int i = 1; i < v.count; ++i) sum += movement (v.chords[(size_t) (i - 1)], v.chords[(size_t) i]);
    return sum;
}

static void testVoicing()
{
    Progression p;
    progressionFromText ("i:m iv:m bVII:7 bIII:M bVI:M ii:h V:7 i:m", p);
    VoicingSettings s;
    s.key = 9; s.complexity = 2;

    // every voicing holds exactly the chord's pitch classes and sits near the register
    s.voiceLeading = 1.0f;
    auto v = voiceProgression (p, s);
    CHECK (v.count == 8);
    for (int i = 0; i < v.count; ++i)
    {
        const auto& ch = v.chords[(size_t) i];
        std::set<int> want, got;
        for (int iv : chordIntervals (p[(size_t) i].chord.family, s.complexity)) want.insert ((s.key + p[(size_t) i].chord.degree + iv) % 12);
        double mean = 0;
        for (int k = 0; k < ch.count; ++k) { got.insert (ch.notes[(size_t) k] % 12); mean += ch.notes[(size_t) k]; }
        mean /= ch.count;
        CHECK (want == got);
        CHECK (std::abs (mean - s.center) <= 10.0);
        for (int k = 1; k < ch.count; ++k) CHECK (ch.notes[(size_t) k] > ch.notes[(size_t) (k - 1)]);
    }

    // voice leading moves the voices less than root-position blocks
    s.voiceLeading = 0.0f;
    const int blocky = totalMovement (voiceProgression (p, s));
    s.voiceLeading = 1.0f;
    const int smooth = totalMovement (voiceProgression (p, s));
    std::printf ("      movement: root position %d, voice led %d semitones\n", blocky, smooth);
    CHECK (smooth < blocky);

    // with voice leading off, chords are in root position (lowest note is the root)
    s.voiceLeading = 0.0f;
    v = voiceProgression (p, s);
    for (int i = 0; i < v.count; ++i) CHECK (v.chords[(size_t) i].notes[0] % 12 == v.chords[(size_t) i].rootPc);

    // inversion lock: first inversion puts the 3rd in the bass on every chord
    s.inversionLock = 1; s.complexity = 0;
    v = voiceProgression (p, s);
    for (int i = 0; i < v.count; ++i)
    {
        const auto third = chordIntervals (p[(size_t) i].chord.family, 0)[1];
        CHECK (v.chords[(size_t) i].notes[0] % 12 == (v.chords[(size_t) i].rootPc + third) % 12);
    }
    s.inversionLock = -1;

    // spread widens the voicing
    s.complexity = 2; s.voiceLeading = 0.5f;
    s.spread = 0.0f;
    v = voiceProgression (p, s);
    const int closeWidth = v.chords[0].notes[(size_t) v.chords[0].count - 1] - v.chords[0].notes[0];
    s.spread = 1.0f;
    v = voiceProgression (p, s);
    const int openWidth = v.chords[0].notes[(size_t) v.chords[0].count - 1] - v.chords[0].notes[0];
    CHECK (closeWidth <= 14);
    CHECK (openWidth > closeWidth);
    CHECK (openWidth >= 19);

    // shape helper: close C major triad inversions
    CHECK (shapeFor ({ 0, 4, 7 }, 0, 0.0f) == (std::vector<int> { 0, 4, 7 }));
    CHECK (shapeFor ({ 0, 4, 7 }, 1, 0.0f) == (std::vector<int> { 4, 7, 12 }));
    CHECK (shapeFor ({ 0, 4, 7 }, 2, 0.0f) == (std::vector<int> { 7, 12, 16 }));
}

// ---- engine -----------------------------------------------------------------------------------

struct Run
{
    Engine e;
    std::vector<MidiEvent> out;
    long long t = 0;          // absolute samples processed
    struct Abs { long long at; MidiEvent ev; };
    std::vector<Abs> log;

    Run (const PlaySettings& s, int pool = 0, const char* prog = "i:m iv:m bVII:7 bIII:M")
    {
        e.prepare (48000.0);
        e.setSettings (s);
        Progression p;
        progressionFromText (prog, p);
        VoicingSettings vs;
        vs.key = 9;
        (void) pool;
        e.setProgression (voiceProgression (p, vs));
    }
    void block (const std::vector<MidiEvent>& in, int n, TransportInfo tr = {})
    {
        out.clear();
        e.process (in, out, n, tr);
        for (const auto& m : out) log.push_back ({ t + m.sampleOffset, m });
        t += n;
    }
    // runs `blocks` blocks of `n`, with the host playing from ppq at `bpm`
    void host (int blocks, int n, double startPpq, double bpm, std::vector<MidiEvent> firstIn = {})
    {
        for (int b = 0; b < blocks; ++b)
        {
            TransportInfo tr;
            tr.hostPlaying = true; tr.bpm = bpm;
            tr.ppq = startPpq + (double) b * n * bpm / 60.0 / 48000.0;
            block (b == 0 ? firstIn : std::vector<MidiEvent> {}, n, tr);
        }
    }
    int soundingAtEnd (int channel = -1) const
    {
        int count[16 * 128] = {};
        for (const auto& a : log)
        {
            const int type = a.ev.status & 0xF0, ch = a.ev.status & 15;
            if (channel >= 1 && ch != channel - 1) continue;
            if (type == 0x90 && a.ev.data2 > 0) ++count[ch * 128 + a.ev.data1];
            else if (type == 0x80 || type == 0x90) --count[ch * 128 + a.ev.data1];
        }
        int s = 0;
        for (int c : count) { CHECK (c >= 0); s += c; }
        return s;
    }
    std::vector<long long> onTimes (int channel = 1) const
    {
        std::vector<long long> v;
        for (const auto& a : log)
            if ((a.ev.status & 0xF0) == 0x90 && a.ev.data2 > 0 && (a.ev.status & 15) == channel - 1
                && (v.empty() || v.back() != a.at)) v.push_back (a.at);
        return v;
    }
};

static MidiEvent on (int n, int v = 100, int off = 0) { return { off, 0x90, (uint8_t) n, (uint8_t) v }; }
static MidiEvent offE (int n, int off = 0) { return { off, 0x80, (uint8_t) n, 0 }; }

static void testHeldKey()
{
    PlaySettings s;
    s.trigger = Trigger::HeldKey;
    Run r (s);
    r.block ({ on (60, 100, 10) }, 512);
    CHECK (r.e.uiSlot.load() == 0);
    CHECK (r.soundingAtEnd() >= 3);
    CHECK (r.log.front().at == 10);   // sample accurate
    r.block ({ offE (60, 5) }, 512);
    CHECK (r.soundingAtEnd() == 0);
    r.block ({ on (62) }, 512);
    CHECK (r.e.uiSlot.load() == 1);   // each press steps to the next chord
    r.block ({ offE (62) }, 512);
    r.block ({ on (60) }, 512); r.block ({ offE (60) }, 512);
    r.block ({ on (60) }, 512); r.block ({ offE (60) }, 512);
    r.block ({ on (60) }, 512);
    CHECK (r.e.uiSlot.load() == 0);   // wraps round
    r.block ({ offE (60) }, 512);
    CHECK (r.soundingAtEnd() == 0);

    // pass-through of non-note messages
    r.out.clear();
    r.block ({ { 3, 0xB0, 1, 64 } }, 512);
    CHECK (r.out.size() == 1 && r.out[0].status == 0xB0);
}

static void testRhythmHost()
{
    PlaySettings s;
    s.trigger = Trigger::Rhythm;
    s.rhythm = 1;   // halves
    s.gate = 0.5f;
    Run r (s);
    // host at 120 bpm: a beat is 24000 samples. Key held from the start, 2 bars = 192000 samples
    r.host (375, 512, 0.0, 120.0, { on (60) });
    auto t = r.onTimes();
    CHECK (t.size() == 4);
    if (t.size() == 4)
    {
        CHECK (t[0] == 0);
        CHECK (std::llabs (t[1] - 48000) <= 1);
        CHECK (std::llabs (t[2] - 96000) <= 1);
        CHECK (std::llabs (t[3] - 144000) <= 1);
    }
    // gate 0.5 of a half note: offs land 24000 samples after each hit
    long long firstOff = -1;
    for (const auto& a : r.log) if ((a.ev.status & 0xF0) == 0x80) { firstOff = a.at; break; }
    CHECK (std::llabs (firstOff - 24000) <= 1);

    // chords follow the bar: bar 0 -> slot 0, bar 1 -> slot 1
    CHECK (r.e.uiSlot.load() == 1 || r.e.uiSlot.load() == -1);

    // releasing the key stops everything
    TransportInfo tr; tr.hostPlaying = true; tr.bpm = 120.0; tr.ppq = 8.0;
    r.block ({ offE (60, 100) }, 512, tr);
    CHECK (r.soundingAtEnd() == 0);
}

static void testFollowHost()
{
    PlaySettings s;
    s.trigger = Trigger::FollowHost;
    Run r (s);
    // start mid bar 1 (ppq 6): the bar's chord (slot 1) comes in at once, then bar 2 at ppq 8
    r.host (110, 480, 6.0, 120.0);
    CHECK (! r.log.empty() && r.log.front().at == 0);
    const auto t = r.onTimes();
    CHECK (t.size() >= 2);
    if (t.size() >= 2) CHECK (std::llabs (t[1] - 48000) <= 1);
    CHECK (r.e.uiSlot.load() == 2);
    // host stops: no hanging notes
    r.block ({}, 512, {});
    CHECK (r.soundingAtEnd() == 0);
    CHECK (r.e.uiSlot.load() == -1);

    // a host loop jump restarts cleanly
    Run j (s);
    j.host (50, 512, 0.0, 120.0);
    j.host (50, 512, 0.0, 120.0);
    CHECK (j.soundingAtEnd() <= 8);
}

static void testLegatoKeepsCommonTones()
{
    // i:m -> iv:m in A minor share A (and C at 7ths): with Follow Host those notes are not retriggered
    PlaySettings s;
    s.trigger = Trigger::FollowHost;
    Run r (s, 0, "i:m iv:m");
    r.host (190, 512, 0.0, 120.0);   // just over one bar
    int offsAtChange = 0, onsAtChange = 0;
    for (const auto& a : r.log)
        if (std::llabs (a.at - 96000) <= 1)
        {
            if ((a.ev.status & 0xF0) == 0x80) ++offsAtChange;
            else ++onsAtChange;
        }
    CHECK (onsAtChange > 0);
    CHECK (onsAtChange < 5);
    CHECK (offsAtChange == onsAtChange);   // same voice count: one off per new note
}

static void testBassFeed()
{
    PlaySettings s;
    s.trigger = Trigger::HeldKey;
    s.bassFeed = BassFeed::Roots;
    s.bassChannel = 3;
    s.bassOctave = 1;
    Run r (s);
    r.block ({ on (60) }, 256);
    int bassNotes = 0, bassNote = -1;
    for (const auto& a : r.log)
        if ((a.ev.status & 15) == 2 && (a.ev.status & 0xF0) == 0x90) { ++bassNotes; bassNote = a.ev.data1; }
    CHECK (bassNotes == 1);
    CHECK (bassNote == 24 + 9);   // A1 for A minor
    r.block ({ offE (60) }, 256);
    CHECK (r.soundingAtEnd (3) == 0);

    s.bassFeed = BassFeed::Chords;
    Run c (s);
    c.block ({ on (60) }, 256);
    std::vector<int> notes;
    for (const auto& a : c.log) if ((a.ev.status & 15) == 2) notes.push_back (a.ev.data1);
    CHECK (notes.size() >= 3);
    CHECK (! notes.empty() && *std::min_element (notes.begin(), notes.end()) == 33);
}

static void testStrumAndVelocity()
{
    PlaySettings s;
    s.trigger = Trigger::HeldKey;
    s.strumMs = 10.0f;
    s.keyVelocity = true;
    Run r (s);
    r.block ({ on (60, 77) }, 2048);
    std::vector<long long> at;
    for (const auto& a : r.log) if ((a.ev.status & 0xF0) == 0x90) { at.push_back (a.at); CHECK (a.ev.data2 == 77); }
    CHECK (at.size() >= 3);
    if (at.size() >= 3) CHECK (at[1] - at[0] == 480 && at[2] - at[1] == 480);
    // releasing during the strum drops the notes that have not started
    Run q (s);
    q.block ({ on (60) }, 200);
    q.block ({ offE (60) }, 2048);
    CHECK (q.soundingAtEnd() == 0);
}

static void testSettingChangesCloseNotes()
{
    PlaySettings s;
    s.trigger = Trigger::HeldKey;
    Run r (s);
    r.block ({ on (60) }, 256);
    s.outChannel = 5;
    r.e.setSettings (s);
    r.block ({}, 256);
    CHECK (r.soundingAtEnd() == 0);
    // bypass passes notes straight through
    s.enabled = false;
    r.e.setSettings (s);
    r.out.clear();
    r.block ({ on (64) }, 256);
    CHECK (r.out.size() == 1 && r.out[0].data1 == 64);
}

static void testAudition()
{
    PlaySettings s;
    s.trigger = Trigger::Rhythm;
    Run r (s);
    r.e.audition (2, 0.1);
    r.block ({}, 512);
    CHECK (r.e.uiSlot.load() == 2);
    for (int i = 0; i < 20; ++i) r.block ({}, 512);
    CHECK (r.soundingAtEnd() == 0);
    CHECK (r.e.uiSlot.load() == -1);
}

static void testClip()
{
    Progression p;
    progressionFromText ("i:m iv:m bVII:7 bIII:M", p);
    VoicingSettings vs;
    const auto v = voiceProgression (p, vs);
    PlaySettings s;
    s.trigger = Trigger::FollowHost;
    auto notes = Engine::renderClip (v, s, 8);
    std::set<double> starts;
    for (const auto& n : notes) starts.insert (n.beat);
    CHECK (starts.size() == 8);
    CHECK (*starts.rbegin() == 28.0);
    s.trigger = Trigger::Rhythm; s.rhythm = 4; s.gate = 0.5f;   // rave stabs: 8 per bar
    notes = Engine::renderClip (v, s, 4);
    starts.clear();
    for (const auto& n : notes) { starts.insert (n.beat); CHECK (std::abs (n.length - 0.125) < 1e-9); }
    CHECK (starts.size() == 32);
    s.bassFeed = BassFeed::Roots;
    auto withBass = Engine::renderClip (v, s, 4);
    CHECK (withBass.size() == notes.size() + 32);
}

static void testPresets()
{
    CHECK (factoryPresets().size() >= 12);
    std::set<std::string> names;
    for (const auto& p : factoryPresets())
    {
        names.insert (p.name);
        CHECK (p.pool >= 0 && p.pool < (int) pools().size());
        CHECK (p.rhythm >= 0 && p.rhythm < (int) rhythms().size());
        Preset back;
        CHECK (fromText (toText (p), back));
        CHECK (back.name == p.name && back.pool == p.pool && back.seed == p.seed);
        CHECK (progressionToText (back.progression) == progressionToText (p.progression));
        CHECK (std::abs (back.voicing.spread - p.voicing.spread) < 1e-4f);
    }
    CHECK (names.size() == factoryPresets().size());
    Preset junk;
    CHECK (! fromText ("nothing useful", junk));
}

int main()
{
    testTheory();
    testPools();
    testGenerator();
    testVoicing();
    testHeldKey();
    testRhythmHost();
    testFollowHost();
    testLegatoKeepsCommonTones();
    testBassFeed();
    testStrumAndVelocity();
    testSettingChangesCloseNotes();
    testAudition();
    testClip();
    testPresets();
    std::printf ("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
