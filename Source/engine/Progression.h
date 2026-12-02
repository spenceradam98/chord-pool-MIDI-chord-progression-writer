// Genre pools and the progression writer. A pool is a set of progression templates written as
// scale degrees plus substitutions that are idiomatic for that genre. The writer is driven by a
// seed only, so the same seed, pool and locks always give the same progression.
#pragma once

#include "Theory.h"

#include <cstdint>
#include <string>
#include <vector>

namespace cpl
{

struct PoolDef
{
    const char* name;
    const char* blurb;
    bool majorKey;                                  // key names the major tonic (else the minor tonic)
    int defaultComplexity;
    std::vector<std::vector<const char*>> templates;
    std::vector<std::pair<const char*, const char*>> subs;   // from -> to, applied by chance
};

const std::vector<PoolDef>& pools();
constexpr int kMaxSlots = 8;

struct Slot
{
    ChordSpec chord;
    bool locked = false;
};

using Progression = std::vector<Slot>;

// Writes a progression of `bars` chords (one per bar; 2, 4 or 8). Locked slots of `keep`
// (matched by position) stay as they are; everything else is written fresh from the seed.
Progression generate (int pool, int bars, uint32_t seed, const Progression& keep = {});

// Every chord the pool uses, plus its substitutions: the menu offered for one slot.
std::vector<ChordSpec> vocabulary (int pool);

// Moves a slot from one position to another (drag to reorder).
void moveSlot (Progression& p, int from, int to);

// "i:m bVI:M* iv:m v:m" (a star marks a locked slot) and back.
std::string progressionToText (const Progression& p);
bool progressionFromText (const std::string& s, Progression& out);

// Small deterministic RNG (xorshift32) shared by the writer and the engine's humanise.
struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed) : s (seed ? seed * 2654435761u + 1u : 0x9e3779b9u) { next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int below (int n) { return n <= 0 ? 0 : (int) (next() % (uint32_t) n); }
    float unit() { return (float) (next() & 0xffffff) / 16777216.0f; }
};

} // namespace cpl
