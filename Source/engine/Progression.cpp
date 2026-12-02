#include "Progression.h"

#include <algorithm>
#include <sstream>

namespace cpl
{

const std::vector<PoolDef>& pools()
{
    static const std::vector<PoolDef> list = {
        { "2-Step Garage", "Minor 7ths and 9ths that sit behind a vocal", false, Ninths,
          {
              { "i:m", "iv:m", "bVII:7", "bIII:M" },
              { "i:m", "bVI:M", "iv:m", "v:m" },
              { "i:m", "bVI:M", "bVII:s", "iv:m" },
              { "iv:m", "v:m", "i:m", "i:m" },
              { "i:m", "bIII:M", "iv:m", "bVI:M" },
              { "i:m", "v:m", "bVI:M", "iv:m" },
              { "i:m", "iv:m" },
          },
          { { "v:m", "bVII:s" }, { "iv:m", "ii:h" }, { "bIII:M", "bVI:M" }, { "bVII:7", "bVII:s" } } },

        { "Liquid Jungle", "Jazz changes: ii-V turns and borrowed colour", false, Elevenths,
          {
              { "i:m", "iv:7", "bVII:7", "bIII:M" },
              { "ii:h", "V:7", "i:m", "bVI:M" },
              { "i:m", "bVI:M", "ii:h", "V:7" },
              { "iv:m", "bVII:7", "bIII:M", "bVI:M" },
              { "i:m", "IV:7", "i:m", "IV:7" },
              { "bVI:M", "bVII:7", "i:m", "i:m" },
              { "i:m", "bIII:M", "bVI:M", "V:7" },
          },
          { { "V:7", "bII:7" }, { "iv:m", "ii:h" }, { "bVII:7", "bVII:s" }, { "bIII:M", "iii:m" }, { "bVI:M", "iv:m" } } },

        { "Rave Piano", "Big major piano changes for hands-in-the-air breakdowns", true, Triads,
          {
              { "I:M", "V:M", "vi:m", "IV:M" },
              { "vi:m", "IV:M", "I:M", "V:M" },
              { "I:M", "iii:m", "IV:M", "V:M" },
              { "IV:M", "V:M", "iii:m", "vi:m" },
              { "I:M", "bVII:M", "IV:M", "I:M" },
              { "vi:m", "V:M", "IV:M", "V:M" },
          },
          { { "V:M", "V:s" }, { "iii:m", "I:M" }, { "IV:M", "ii:m" }, { "vi:m", "IV:M" } } },

        { "Hardcore Minor", "Minor rave stabs: the darker side of the piano break", false, Triads,
          {
              { "i:m", "bVI:M", "bIII:M", "bVII:M" },
              { "i:m", "bVII:M", "bVI:M", "V:M" },
              { "i:m", "iv:m", "bVI:M", "V:M" },
              { "i:m", "bVI:M", "bVII:M", "i:m" },
              { "bVI:M", "bVII:M", "i:m", "i:m" },
          },
          { { "V:M", "v:m" }, { "bIII:M", "iv:m" }, { "bVII:M", "bVII:s" } } },

        { "Dub Vamp", "One- and two-chord vamps that leave room for the bass", false, Triads,
          {
              { "i:m", "bVII:M" },
              { "i:m", "iv:m" },
              { "i:m", "i:m", "bVII:M", "bVII:M" },
              { "i:m", "v:m" },
              { "i:m", "bVI:M" },
              { "i:m", "i:m", "iv:m", "iv:m" },
          },
          { { "bVII:M", "bVII:s" }, { "iv:m", "IV:M" } } },

        { "Electrofunk", "Minor 9 grooves, dorian fourths and sliding dominants", false, Ninths,
          {
              { "i:m", "i:m", "iv:m", "bVII:7" },
              { "i:m", "IV:7" },
              { "i:m", "bVII:M", "bVI:M", "bVII:M" },
              { "i:m", "IV:7", "i:m", "IV:7" },
              { "i:m", "iv:m", "bVII:7", "i:m" },
              { "i:m", "bIII:M", "iv:m", "V:7" },
          },
          { { "IV:7", "IV:s" }, { "bVII:7", "bVII:s" }, { "V:7", "bVI:7" }, { "iv:m", "ii:m" } } },
    };
    return list;
}

namespace
{
    ChordSpec parsed (const char* t)
    {
        ChordSpec c;
        parseChord (t, c);
        return c;
    }

    const PoolDef& poolAt (int i)
    {
        const auto& p = pools();
        return p[(size_t) std::clamp (i, 0, (int) p.size() - 1)];
    }

    std::vector<ChordSpec> tiled (const std::vector<const char*>& tpl, int bars)
    {
        // A two-chord vamp stretched over 4 or 8 bars holds each chord for longer instead of
        // flipping every bar; a four-chord template repeats.
        std::vector<ChordSpec> out;
        const int n = (int) tpl.size();
        if (n <= 0) return out;
        const int span = (n == 2 && bars >= 4) ? 2 : 1;
        for (int b = 0; b < bars; ++b) out.push_back (parsed (tpl[(size_t) ((b / span) % n)]));
        return out;
    }
}

Progression generate (int pool, int bars, uint32_t seed, const Progression& keep)
{
    bars = std::clamp (bars, 1, kMaxSlots);
    const auto& def = poolAt (pool);
    Rng rng (seed);

    const auto& tplA = def.templates[(size_t) rng.below ((int) def.templates.size())];
    auto chords = tiled (tplA, bars);

    // 8 bars: the second half is usually a different template ending back on the tonic family,
    // so the phrase answers itself rather than looping.
    if (bars == 8 && rng.below (3) != 0)
    {
        const auto& tplB = def.templates[(size_t) rng.below ((int) def.templates.size())];
        auto second = tiled (tplB, 4);
        for (int b = 0; b < 4; ++b) chords[(size_t) (4 + b)] = second[(size_t) b];
    }

    // substitutions, never on the first chord (it sets the key)
    for (int b = 1; b < bars; ++b)
    {
        for (const auto& [from, to] : def.subs)
        {
            if (chords[(size_t) b] == parsed (from) && rng.unit() < 0.3f)
            {
                chords[(size_t) b] = parsed (to);
                break;
            }
        }
    }

    Progression p;
    for (int b = 0; b < bars; ++b)
    {
        Slot s;
        s.chord = chords[(size_t) b];
        if (b < (int) keep.size() && keep[(size_t) b].locked) s = keep[(size_t) b];
        p.push_back (s);
    }
    return p;
}

std::vector<ChordSpec> vocabulary (int pool)
{
    const auto& def = poolAt (pool);
    std::vector<ChordSpec> v;
    auto add = [&] (const char* t)
    {
        const auto c = parsed (t);
        if (std::find (v.begin(), v.end(), c) == v.end()) v.push_back (c);
    };
    for (const auto& t : def.templates) for (auto* c : t) add (c);
    for (const auto& [from, to] : def.subs) { add (from); add (to); }
    std::stable_sort (v.begin(), v.end(), [] (const ChordSpec& a, const ChordSpec& b) { return a.degree < b.degree; });
    return v;
}

void moveSlot (Progression& p, int from, int to)
{
    const int n = (int) p.size();
    if (from < 0 || from >= n || to < 0 || to >= n || from == to) return;
    const Slot s = p[(size_t) from];
    p.erase (p.begin() + from);
    p.insert (p.begin() + to, s);
}

std::string progressionToText (const Progression& p)
{
    std::string out;
    for (const auto& s : p)
    {
        if (! out.empty()) out += ' ';
        out += chordToken (s.chord);
        if (s.locked) out += '*';
    }
    return out;
}

bool progressionFromText (const std::string& text, Progression& out)
{
    std::istringstream is (text);
    std::string tok;
    Progression p;
    while (is >> tok)
    {
        Slot s;
        if (! tok.empty() && tok.back() == '*') { s.locked = true; tok.pop_back(); }
        if (! parseChord (tok, s.chord)) return false;
        p.push_back (s);
        if ((int) p.size() > kMaxSlots) return false;
    }
    if (p.empty()) return false;
    out = p;
    return true;
}

} // namespace cpl
