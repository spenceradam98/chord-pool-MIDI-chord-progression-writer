// Chord theory for Chord Pool: chord symbols written as scale degrees ("bVI:M"), chord
// families, and how many extensions each complexity level adds. Plain C++17, no JUCE.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cpl
{

// Chord families. The family says what kind of chord it is; the complexity setting says how
// far up the stack it goes (triad, 7th, 9th, 11th / 13th).
enum class Family : uint8_t
{
    Major,      // M     ->  maj7, maj9, maj13
    Minor,      // m     ->  m7, m9, m11
    Dominant,   // 7     ->  7, 9, 13
    HalfDim,    // h     ->  m7b5, m9b5, m11b5
    Dim,        // o     ->  dim7
    Sus,        // s     ->  7sus4, 9sus4, 13sus4
    Six,        // 6     ->  6, 6/9
    MinorSix,   // m6    ->  m6, m6/9
    Count
};

enum Complexity : int { Triads = 0, Sevenths = 1, Ninths = 2, Elevenths = 3 };

// One chord of a progression, relative to the key: `degree` semitones above the key's tonic.
struct ChordSpec
{
    int degree = 0;                 // 0..11
    Family family = Family::Minor;

    bool operator== (const ChordSpec& o) const { return degree == o.degree && family == o.family; }
    bool operator!= (const ChordSpec& o) const { return ! (*this == o); }
};

// Parses "i:m", "bVI:M", "V:7", "ii:h", "#iv:o", "IV:s", "I:6", "i:m6". Returns false on junk.
bool parseChord (const std::string& token, ChordSpec& out);
// The inverse of parseChord ("bVI:M"). Minor-family numerals are written in lower case.
std::string chordToken (const ChordSpec& c);

// Intervals above the root, ascending, for a family at a complexity (0..3).
std::vector<int> chordIntervals (Family f, int complexity);

// Note name for a pitch class (flats, the way these genres are usually written: Eb, Ab, Bb).
const char* noteName (int pitchClass);
// "Fm9", "Abmaj7", "Eb7sus4" for a chord in a key at a complexity.
std::string chordName (const ChordSpec& c, int keyRoot, int complexity);
// Roman numeral with suffix, relative to the key: "i9", "bVImaj7", "V7".
std::string romanName (const ChordSpec& c, int complexity);

inline int wrap12 (int v) { return ((v % 12) + 12) % 12; }

} // namespace cpl
