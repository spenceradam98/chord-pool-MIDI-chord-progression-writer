#include "Theory.h"

#include <cctype>

namespace cpl
{
namespace
{
    struct FamilyDef
    {
        const char* code;               // token suffix after ':'
        int triad[3];
        int seventh, ninth, top;        // -1 when the family has no such tone
        const char* names[4];           // suffix per complexity level
    };

    const FamilyDef& def (Family f)
    {
        static const FamilyDef defs[] = {
            { "M",  { 0, 4, 7 }, 11, 14, 21, { "", "maj7", "maj9", "maj13" } },
            { "m",  { 0, 3, 7 }, 10, 14, 17, { "m", "m7", "m9", "m11" } },
            { "7",  { 0, 4, 7 }, 10, 14, 21, { "", "7", "9", "13" } },
            { "h",  { 0, 3, 6 }, 10, 14, 17, { "dim", "m7b5", "m9b5", "m11b5" } },
            { "o",  { 0, 3, 6 },  9, -1, -1, { "dim", "dim7", "dim7", "dim7" } },
            { "s",  { 0, 5, 7 }, 10, 14, 21, { "sus4", "7sus4", "9sus4", "13sus4" } },
            { "6",  { 0, 4, 7 },  9, 14, -1, { "", "6", "6/9", "6/9" } },
            { "m6", { 0, 3, 7 },  9, 14, -1, { "m", "m6", "m6/9", "m6/9" } },
        };
        const int i = (int) f;
        return defs[i >= 0 && i < (int) Family::Count ? i : 1];
    }

    int clampLevel (int c) { return c < 0 ? 0 : c > 3 ? 3 : c; }

    const char* romanUpper[] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };

    bool lowerCaseFamily (Family f) { return f == Family::Minor || f == Family::HalfDim || f == Family::Dim || f == Family::MinorSix; }
}

bool parseChord (const std::string& token, ChordSpec& out)
{
    const auto colon = token.find (':');
    if (colon == std::string::npos || colon == 0) return false;
    std::string num = token.substr (0, colon), fam = token.substr (colon + 1);

    int acc = 0;
    size_t i = 0;
    while (i < num.size() && (num[i] == 'b' || num[i] == '#')) { acc += num[i] == 'b' ? -1 : 1; ++i; }
    std::string roman;
    for (; i < num.size(); ++i) roman += (char) std::toupper ((unsigned char) num[i]);
    static const char* numerals[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const int semis[] = { 0, 2, 4, 5, 7, 9, 11 };
    int deg = -1;
    for (int k = 0; k < 7; ++k) if (roman == numerals[k]) deg = semis[k];
    if (deg < 0) return false;

    for (int f = 0; f < (int) Family::Count; ++f)
    {
        if (fam == def ((Family) f).code)
        {
            out.degree = wrap12 (deg + acc);
            out.family = (Family) f;
            return true;
        }
    }
    return false;
}

std::string chordToken (const ChordSpec& c)
{
    std::string r = romanUpper[wrap12 (c.degree)];
    if (lowerCaseFamily (c.family))
        for (auto& ch : r) if (ch != 'b' && ch != '#') ch = (char) std::tolower ((unsigned char) ch);
    return r + ":" + def (c.family).code;
}

std::vector<int> chordIntervals (Family f, int complexity)
{
    const auto& d = def (f);
    const int lvl = clampLevel (complexity);
    std::vector<int> v { d.triad[0], d.triad[1], d.triad[2] };
    if (lvl >= 1 && d.seventh >= 0) v.push_back (d.seventh);
    if (lvl >= 2 && d.ninth >= 0) v.push_back (d.ninth);
    if (lvl >= 3 && d.top >= 0) v.push_back (d.top);
    return v;
}

const char* noteName (int pc)
{
    static const char* n[] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    return n[wrap12 (pc)];
}

std::string chordName (const ChordSpec& c, int keyRoot, int complexity)
{
    return std::string (noteName (keyRoot + c.degree)) + def (c.family).names[clampLevel (complexity)];
}

std::string romanName (const ChordSpec& c, int complexity)
{
    std::string r = chordToken (c);
    r = r.substr (0, r.find (':'));
    std::string suffix = def (c.family).names[clampLevel (complexity)];
    // the numeral's case already says minor; drop the redundant leading "m"
    if (lowerCaseFamily (c.family) && ! suffix.empty() && suffix[0] == 'm' && suffix.rfind ("maj", 0) != 0) suffix = suffix.substr (1);
    if (c.family == Family::HalfDim && complexity == 0) suffix = "o";
    if (c.family == Family::Dim) suffix = complexity == 0 ? "o" : "o7";
    return r + suffix;
}

} // namespace cpl
