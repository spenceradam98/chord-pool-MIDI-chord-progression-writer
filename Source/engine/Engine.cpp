#include "Engine.h"

#include <algorithm>
#include <cmath>

namespace cpl
{

const std::vector<RhythmDef>& rhythms()
{
    static const std::vector<RhythmDef> r = {
        { "Whole Bar",      "X---------------" },
        { "Halves",         "X-------X-------" },
        { "2-Step Push",    "X-----X-----X---" },   // 3+3+... the skippy garage push
        { "Garage Stabs",   "X..X..X...X..X.." },
        { "Rave Stabs",     "X.X.X.X.X.X.X.X." },
        { "Offbeat Pump",   "..X...X...X...X." },
        { "Liquid Comp",    "X-----.X-----.X-" },
        { "Anticipate",     "X-------------X-" },   // pushes into the next bar
        { "Dub Hold",       "X-----------X---" },
        { "Funk 16ths",     "X.XX.X.XX.X.X.XX" },
    };
    return r;
}

Engine::Engine() { pending.reserve (256); }

void Engine::prepare (double sr)
{
    sampleRate = sr > 0 ? sr : 48000.0;
    reset();
}

void Engine::reset()
{
    held.fill (0);
    heldCount = 0;
    soundCount = 0;
    slot = 0;
    heldStarted = false;
    running = false;
    wasHost = false;
    lastStep = -1;
    freeBeat = 0;
    pending.clear();
    noteOnCount.fill (0);
    uiSlot = -1;
    uiRunning = false;
}

void Engine::setSettings (const PlaySettings& s)
{
    const bool routing = s.outChannel != settings.outChannel || s.bassChannel != settings.bassChannel
                      || s.bassFeed != settings.bassFeed || s.trigger != settings.trigger || s.enabled != settings.enabled;
    if (routing) pendingAllOff = true;
    settings = s;
    settings.outChannel = std::clamp (settings.outChannel, 1, 16);
    settings.bassChannel = std::clamp (settings.bassChannel, 1, 16);
    settings.rhythm = std::clamp (settings.rhythm, 0, (int) rhythms().size() - 1);
    settings.gate = std::clamp (settings.gate, 0.05f, 1.0f);
}

void Engine::schedule (long long at, uint8_t status, uint8_t note, uint8_t vel)
{
    if (pending.size() < pending.capacity()) pending.push_back ({ at, status, note, vel });
}

void Engine::emit (long long at, uint8_t status, uint8_t note, uint8_t vel, std::vector<MidiEvent>& out)
{
    const int ch = status & 15;
    auto& count = noteOnCount[(size_t) (ch * 128 + note)];
    const bool on = (status & 0xF0) == 0x90 && vel > 0;
    if (on) ++count;
    else
    {
        if (count == 0) return;   // never send an off for a note that is not on
        --count;
    }
    const int off = (int) std::clamp<long long> (at - now, 0, std::max (0, blockLen - 1));
    out.push_back ({ off, status, note, vel });
}

void Engine::flushUntil (long long until, std::vector<MidiEvent>& out)
{
    if (pending.empty()) return;
    std::stable_sort (pending.begin(), pending.end(), [] (const Pending& a, const Pending& b) {
        if (a.at != b.at) return a.at < b.at;
        return (a.status & 0xF0) == 0x80 && (b.status & 0xF0) != 0x80;   // offs before ons
    });
    size_t i = 0;
    for (; i < pending.size() && pending[i].at < until; ++i)
        emit (pending[i].at, pending[i].status, pending[i].note, pending[i].vel, out);
    pending.erase (pending.begin(), pending.begin() + (long) i);
}

void Engine::stopChord (long long at, std::vector<MidiEvent>& out)
{
    flushUntil (at, out);
    pending.clear();
    for (int i = 0; i < soundCount; ++i)
        while (noteOnCount[(size_t) ((soundChans[(size_t) i] - 1) * 128 + soundNotes[(size_t) i])] > 0)
            emit (at, (uint8_t) (0x80 | (soundChans[(size_t) i] - 1)), soundNotes[(size_t) i], 0, out);
    soundCount = 0;
    uiSlot = -1;
}

void Engine::allOff (long long at, std::vector<MidiEvent>& out)
{
    stopChord (at, out);
    for (int ch = 0; ch < 16; ++ch)
        for (int n = 0; n < 128; ++n)
            while (noteOnCount[(size_t) (ch * 128 + n)] > 0) emit (at, (uint8_t) (0x80 | ch), (uint8_t) n, 0, out);
}

int Engine::chordNotes (const Voiced& v, const PlaySettings& s, uint8_t* notes, uint8_t* chans)
{
    int n = 0;
    for (int i = 0; i < v.count; ++i) { notes[n] = v.notes[(size_t) i]; chans[n] = (uint8_t) s.outChannel; ++n; }
    if (s.bassFeed != BassFeed::Off && v.count > 0)
    {
        const int root = 12 * (std::clamp (s.bassOctave, 0, 3) + 1) + v.rootPc;
        notes[n] = (uint8_t) root; chans[n] = (uint8_t) s.bassChannel; ++n;
        if (s.bassFeed == BassFeed::Chords)
        {
            // the chord's other tones, close above the root, so a bass plugin can read the quality
            int pcs[12] = {};
            for (int i = 0; i < v.count; ++i) pcs[(v.notes[(size_t) i] - v.rootPc + 120) % 12] = 1;
            for (int iv = 1; iv < 12 && n < kMaxVoices * 2; ++iv)
                if (pcs[iv]) { notes[n] = (uint8_t) (root + 12 + iv); chans[n] = (uint8_t) s.bassChannel; ++n; }
        }
    }
    return n;
}

void Engine::startChord (int slotIndex, long long at, long long offAt, int vel, bool legato, std::vector<MidiEvent>& out)
{
    if (prog.count <= 0) return;
    slotIndex = ((slotIndex % prog.count) + prog.count) % prog.count;
    flushUntil (at, out);

    std::array<uint8_t, kMaxVoices * 2> notes {}, chans {};
    const int n = chordNotes (prog.chords[(size_t) slotIndex], settings, notes.data(), chans.data());

    auto contains = [] (const uint8_t* ns, const uint8_t* cs, int count, uint8_t note, uint8_t ch)
    {
        for (int i = 0; i < count; ++i) if (ns[i] == note && cs[i] == ch) return true;
        return false;
    };

    pending.clear();
    // offs for the old chord (legato keeps the common tones sounding: they glide through)
    for (int i = 0; i < soundCount; ++i)
    {
        const auto nt = soundNotes[(size_t) i], ch = soundChans[(size_t) i];
        if (legato && contains (notes.data(), chans.data(), n, nt, ch)) continue;
        while (noteOnCount[(size_t) ((ch - 1) * 128 + nt)] > 0) emit (at, (uint8_t) (0x80 | (ch - 1)), nt, 0, out);
    }
    const long long strum = (long long) std::llround (std::clamp (settings.strumMs, 0.0f, 40.0f) * 0.001 * sampleRate);
    int voice = 0;
    for (int i = 0; i < n; ++i)
    {
        const auto nt = notes[(size_t) i], ch = chans[(size_t) i];
        const bool keep = legato && contains (soundNotes.data(), soundChans.data(), soundCount, nt, ch)
                          && noteOnCount[(size_t) ((ch - 1) * 128 + nt)] > 0;
        const long long onAt = at + (ch == settings.outChannel ? strum * voice++ : 0);
        if (! keep) schedule (onAt, (uint8_t) (0x90 | (ch - 1)), nt, (uint8_t) std::clamp (vel, 1, 127));
        if (offAt >= 0) schedule (std::max (offAt, onAt + 1), (uint8_t) (0x80 | (ch - 1)), nt, 0);
    }
    soundNotes = notes;
    soundChans = chans;
    soundCount = n;
    slot = slotIndex;
    uiSlot = slotIndex;
}

void Engine::audition (int slotIndex, double seconds)
{
    auditionSlot = slotIndex;
    auditionSeconds = seconds;
}

int Engine::velocityNow() const
{
    return settings.keyVelocity ? lastVel : settings.velocity;
}

void Engine::fireStep (long long k, long long at, std::vector<MidiEvent>& out)
{
    const int step = (int) (((k % 16) + 16) % 16);
    const long long bar = (long long) std::floor ((double) k / 16.0);
    const int slotIndex = prog.count > 0 ? (int) (((bar % prog.count) + prog.count) % prog.count) : 0;

    if (settings.trigger == Trigger::FollowHost)
    {
        if (step == 0) startChord (slotIndex, at, -1, velocityNow(), true, out);
        return;
    }
    const char* pat = rhythms()[(size_t) settings.rhythm].steps;
    if (pat[step] != 'X') return;
    int len = 1;
    while (step + len < 16 && pat[step + len] == '-') ++len;
    const long long offAt = at + (long long) std::llround (stepToSamples (0.25 * len) * settings.gate);
    startChord (slotIndex, at, offAt, velocityNow(), false, out);
}

void Engine::runClock (long long from, long long to, const TransportInfo& tr, bool hostRun, std::vector<MidiEvent>& out)
{
    // which steps start in [from, to)?
    const bool active = settings.trigger == Trigger::FollowHost ? (hostRun || heldCount > 0)
                      : settings.trigger == Trigger::Rhythm ? heldCount > 0 : false;
    if (! active)
    {
        if (running)
        {
            stopChord (from, out);
            running = false;
        }
        return;
    }
    const double bps = bpm / 60.0 / sampleRate;   // beats per sample
    auto beatAt = [&] (long long s) { return hostRun ? tr.ppq + (double) (s - now) * bps : freeBeat + (double) (s - freeStart) * bps; };

    if (! running)
    {
        running = true;
        if (! hostRun) { freeStart = from; freeBeat = 0.0; }
        const double b = beatAt (from);
        const long long k = (long long) std::floor (b * 4.0 + 1e-9);
        lastStep = k - 1;
        // starting part-way through a bar: Follow Host comes in with that bar's chord at once
        if (settings.trigger == Trigger::FollowHost && (k % 16) != 0)
        {
            const long long bar = (long long) std::floor ((double) k / 16.0);
            if (prog.count > 0) startChord ((int) (((bar % prog.count) + prog.count) % prog.count), from, -1, velocityNow(), true, out);
        }
    }

    const double b0 = beatAt (from), b1 = beatAt (to);
    long long k = std::max (lastStep + 1, (long long) std::ceil (b0 * 4.0 - 1e-9));
    for (; (double) k / 4.0 < b1 - 1e-12; ++k)
    {
        const double stepBeat = (double) k / 4.0;
        long long at = from + (long long) std::llround ((stepBeat - b0) / bps);
        at = std::clamp (at, from, to - 1);
        fireStep (k, at, out);
        lastStep = k;
    }
}

void Engine::process (const std::vector<MidiEvent>& in, std::vector<MidiEvent>& out, int numSamples, const TransportInfo& tr)
{
    blockLen = std::max (1, numSamples);
    const bool hostRun = settings.syncToHost && tr.hostPlaying && tr.bpm > 0.0;
    bpm = (settings.syncToHost && tr.bpm > 0.0) ? tr.bpm : std::clamp ((double) settings.internalBpm, 30.0, 300.0);

    if (pendingAllOff)
    {
        allOff (now, out);
        running = false;
        heldStarted = false;
        pendingAllOff = false;
    }
    if (hostRun != wasHost && running)
    {
        // the transport started or stopped under us: re-sync from here
        stopChord (now, out);
        running = false;
    }
    if (hostRun && running && std::abs (tr.ppq - expectedPpq) > 0.01)
    {
        // the host jumped (loop or locate): drop the old step count
        lastStep = (long long) std::floor (tr.ppq * 4.0 - 1e-9);
        if (std::abs (tr.ppq * 4.0 - std::round (tr.ppq * 4.0)) < 1e-6) lastStep = (long long) std::llround (tr.ppq * 4.0) - 1;
    }
    wasHost = hostRun;

    if (! settings.enabled)
    {
        for (const auto& e : in) out.push_back (e);   // bypass: everything through
        now += numSamples;
        return;
    }

    long long segStart = now;
    for (const auto& e : in)
    {
        const long long at = now + std::clamp (e.sampleOffset, 0, std::max (0, numSamples - 1));
        const int type = e.status & 0xF0;
        const bool isOn = type == 0x90 && e.data2 > 0;
        const bool isOff = type == 0x80 || (type == 0x90 && e.data2 == 0);
        if (! isOn && ! isOff)
        {
            out.push_back (e);   // CCs, pitch bend, aftertouch pass through
            continue;
        }
        runClock (segStart, at, tr, hostRun, out);
        segStart = at;
        flushUntil (at, out);

        auto& h = held[e.data1 & 127];
        if (isOn)
        {
            ++h; ++heldCount;
            lastVel = e.data2;
            if (settings.trigger == Trigger::HeldKey && prog.count > 0)
            {
                const int next = heldStarted ? (slot + 1) % prog.count : 0;
                heldStarted = true;
                startChord (next, at, -1, velocityNow(), false, out);
            }
        }
        else if (h > 0)
        {
            --h; --heldCount;
            if (heldCount == 0 && settings.trigger == Trigger::HeldKey) stopChord (at, out);
        }
    }
    runClock (segStart, now + numSamples, tr, hostRun, out);

    // a click on a chord in the editor plays it when nothing else is
    if (auditionSlot >= 0)
    {
        if (! running && heldCount == 0)
        {
            stopChord (now, out);
            startChord (auditionSlot, now, now + (long long) (auditionSeconds * sampleRate), velocityNow(), false, out);
        }
        auditionSlot = -1;
    }

    flushUntil (now + numSamples, out);
    // once the chord's last note-off has gone, nothing is sounding
    if (soundCount > 0 && pending.empty())
    {
        bool any = false;
        for (int i = 0; i < soundCount && ! any; ++i)
            any = noteOnCount[(size_t) ((soundChans[(size_t) i] - 1) * 128 + soundNotes[(size_t) i])] > 0;
        if (! any) { soundCount = 0; uiSlot = -1; }
    }

    std::stable_sort (out.begin(), out.end(), [] (const MidiEvent& a, const MidiEvent& b) { return a.sampleOffset < b.sampleOffset; });
    expectedPpq = tr.ppq + (double) numSamples * bpm / 60.0 / sampleRate;
    uiRunning = running;
    now += numSamples;
}

std::vector<ClipNote> Engine::renderClip (const VoicedProgression& p, const PlaySettings& s, int bars)
{
    std::vector<ClipNote> out;
    if (p.count <= 0) return out;
    std::array<uint8_t, kMaxVoices * 2> notes {}, chans {};
    const char* pat = s.trigger == Trigger::Rhythm ? rhythms()[(size_t) std::clamp (s.rhythm, 0, (int) rhythms().size() - 1)].steps
                                                   : "X---------------";
    const float gate = s.trigger == Trigger::Rhythm ? std::clamp (s.gate, 0.05f, 1.0f) : 1.0f;
    for (int bar = 0; bar < bars; ++bar)
    {
        const int n = chordNotes (p.chords[(size_t) (bar % p.count)], s, notes.data(), chans.data());
        for (int step = 0; step < 16; ++step)
        {
            if (pat[step] != 'X') continue;
            int len = 1;
            while (step + len < 16 && pat[step + len] == '-') ++len;
            for (int i = 0; i < n; ++i)
                out.push_back ({ bar * 4.0 + step * 0.25, 0.25 * len * gate, notes[(size_t) i], std::clamp (s.velocity, 1, 127), chans[(size_t) i] });
        }
    }
    return out;
}

} // namespace cpl
