#include "Voicing.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace cpl
{

std::vector<int> shapeFor (const std::vector<int>& intervals, int inversion, float spread)
{
    // close position: fold every tone into one octave above the root, then rotate
    std::vector<int> pcs;
    for (int iv : intervals) pcs.push_back (iv % 12);
    std::sort (pcs.begin(), pcs.end());
    pcs.erase (std::unique (pcs.begin(), pcs.end()), pcs.end());
    const int n = (int) pcs.size();
    if (n == 0) return {};
    inversion = std::clamp (inversion, 0, n - 1);

    std::vector<int> v;
    for (int i = 0; i < n; ++i)
    {
        int note = pcs[(size_t) ((i + inversion) % n)];
        while (! v.empty() && note <= v.back()) note += 12;
        v.push_back (note);
    }

    // spread: drop the 2nd voice from the top an octave (drop-2), then the 4th (drop-2-4),
    // and at the far end put the root an octave under everything.
    auto drop = [&v] (int fromTop)
    {
        const int idx = (int) v.size() - 1 - fromTop;
        if (idx < 0 || (int) v.size() < 3) return;
        v[(size_t) idx] -= 12;
        std::sort (v.begin(), v.end());
    };
    if (spread >= 0.33f) drop (1);
    if (spread >= 0.66f && n >= 4) drop (3);
    if (spread >= 0.85f)
    {
        const int lowest = v.front();
        int root = 0;
        while (root > lowest - 12) root -= 12;   // a root well below the lowest voice
        if (std::find (v.begin(), v.end(), root + 12) == v.end() || n >= 4)
            v.insert (v.begin(), root);
        if ((int) v.size() > kMaxVoices) v.resize ((size_t) kMaxVoices);
    }
    return v;
}

int movement (const Voiced& a, const Voiced& b)
{
    if (a.count == 0 || b.count == 0) return 0;
    auto nearestSum = [] (const Voiced& from, const Voiced& to)
    {
        int sum = 0;
        for (int i = 0; i < from.count; ++i)
        {
            int best = 1000;
            for (int j = 0; j < to.count; ++j) best = std::min (best, std::abs ((int) from.notes[(size_t) i] - (int) to.notes[(size_t) j]));
            sum += best;
        }
        return sum;
    };
    return nearestSum (a, b) + nearestSum (b, a);
}

VoicedProgression voiceProgression (const Progression& p, const VoicingSettings& s)
{
    VoicedProgression out;
    const float vl = std::clamp (s.voiceLeading, 0.0f, 1.0f);
    const int center = std::clamp (s.center, 36, 84);
    Voiced prev;

    for (const auto& slot : p)
    {
        if (out.count >= kMaxSlots) break;
        const auto intervals = chordIntervals (slot.chord.family, s.complexity);
        const int rootPc = wrap12 (s.key + slot.chord.degree);
        const int nInv = (int) intervals.size();

        Voiced best;
        float bestCost = std::numeric_limits<float>::max();
        for (int inv = 0; inv < nInv; ++inv)
        {
            if (s.inversionLock >= 0 && inv != std::min (s.inversionLock, nInv - 1)) continue;
            const auto shape = shapeFor (intervals, inv, s.spread);
            if (shape.empty()) continue;
            double avg = 0;
            for (int x : shape) avg += x;
            avg /= (double) shape.size();

            // try the octaves that put the shape's average within reach of the register
            const int base = rootPc + 12 * (int) std::floor ((center - avg - rootPc) / 12.0);
            for (int oct = -1; oct <= 2; ++oct)
            {
                Voiced v;
                v.rootPc = rootPc;
                bool ok = true;
                double mean = 0;
                for (int x : shape)
                {
                    const int note = base + 12 * oct + x;
                    if (note < 12 || note > 115 || v.count >= kMaxVoices) { ok = false; break; }
                    v.notes[(size_t) v.count++] = (uint8_t) note;
                    mean += note;
                }
                if (! ok) continue;
                mean /= v.count;

                const float regCost = (float) std::abs (mean - center);
                float cost = 0.6f * regCost;
                if (prev.count > 0)
                    cost += vl * (float) movement (prev, v) + (1.0f - vl) * 4.0f * (float) inv;
                else
                    cost += 3.0f * (float) inv * (1.0f - 0.5f * vl);   // the first chord prefers root position
                // keep the register from drifting away over a long progression
                if (regCost > 7.0f) cost += 3.0f * (regCost - 7.0f);
                if (cost < bestCost) { bestCost = cost; best = v; }
            }
        }
        out.chords[(size_t) out.count++] = best;
        prev = best;
    }
    return out;
}

} // namespace cpl
