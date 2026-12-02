// Voicing and voice leading: turns a progression into concrete MIDI notes. Each chord's
// voicing is picked from every inversion, spread and octave so that, with Voice Leading up,
// the notes move as little as possible from the chord before (they glide rather than jump).
#pragma once

#include "Progression.h"

#include <array>
#include <cstdint>

namespace cpl
{

constexpr int kMaxVoices = 8;

// Fixed-size chord so the audio thread can copy it without allocating.
struct Voiced
{
    std::array<uint8_t, kMaxVoices> notes {};
    int count = 0;
    int rootPc = 0;        // pitch class of the chord root

    std::vector<int> toVector() const { return std::vector<int> (notes.begin(), notes.begin() + count); }
};

struct VoicingSettings
{
    int key = 0;               // 0..11 tonic
    int complexity = 2;        // 0..3
    float voiceLeading = 0.8f; // 0 = every chord in root position, 1 = smallest movement
    float spread = 0.0f;       // 0 = close, 0.5 = drop-2, 1 = open with the root underneath
    int inversionLock = -1;    // -1 off, else 0..3: every chord uses this inversion
    int center = 60;           // register: the voicing's average note sits near here
};

struct VoicedProgression
{
    std::array<Voiced, kMaxSlots> chords {};
    int count = 0;
};

VoicedProgression voiceProgression (const Progression& p, const VoicingSettings& s);

// One chord's candidate voicing for an inversion and spread, before octave placement (helper,
// exposed for tests). Notes are ascending, relative to the chord root at 0.
std::vector<int> shapeFor (const std::vector<int>& intervals, int inversion, float spread);

// Total semitones the voices move between two chords (nearest-note matching both ways).
int movement (const Voiced& a, const Voiced& b);

} // namespace cpl
