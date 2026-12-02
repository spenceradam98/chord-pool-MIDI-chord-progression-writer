#include "Presets.h"

#include <cstdlib>
#include <sstream>

namespace cpl
{
namespace
{
    Preset make (const char* name, const char* cat, int pool, int key, int bars, int complexity, float vl, float spread,
                 int center, int trigger, int rhythm, float gate, int strum, uint32_t seed, const char* prog = nullptr)
    {
        Preset p;
        p.name = name; p.category = cat;
        p.pool = pool; p.bars = bars; p.seed = seed;
        p.voicing.key = key; p.voicing.complexity = complexity; p.voicing.voiceLeading = vl;
        p.voicing.spread = spread; p.voicing.center = center;
        p.trigger = trigger; p.rhythm = rhythm; p.gate = gate; p.strumMs = strum;
        if (prog != nullptr) progressionFromText (prog, p.progression);
        return p;
    }
}

const std::vector<Preset>& factoryPresets()
{
    // pool: 0 2-Step, 1 Liquid, 2 Rave Piano, 3 Hardcore Minor, 4 Dub Vamp, 5 Electrofunk
    // trigger: 0 held key, 1 rhythm, 2 follow host. rhythm: see rhythms().
    static const std::vector<Preset> list = {
        make ("Init",               "Init",       0, 9, 4, 2, 0.8f, 0.0f, 60, 1, 0, 0.95f, 0,  1),
        make ("Vocal Space",        "Garage",     0, 9, 4, 2, 0.9f, 0.4f, 62, 1, 2, 0.85f, 6,  11, "i:m iv:m bVII:7 bIII:M"),
        make ("Late Bus Home",      "Garage",     0, 2, 8, 3, 1.0f, 0.5f, 60, 1, 3, 0.6f,  4,  27),
        make ("Skippy Nines",       "Garage",     0, 5, 4, 2, 0.8f, 0.2f, 64, 1, 2, 0.7f,  0,  43),
        make ("Rollers Lounge",     "Jungle",     1, 4, 4, 3, 1.0f, 0.6f, 60, 2, 0, 1.0f,  10, 5, "i:m iv:7 bVII:7 bIII:M"),
        make ("Two-Five Rain",      "Jungle",     1, 0, 8, 3, 0.9f, 0.7f, 58, 1, 6, 0.9f,  8,  71),
        make ("Amen Jazz",          "Jungle",     1, 7, 4, 2, 0.7f, 0.4f, 62, 1, 7, 0.95f, 5,  92),
        make ("Hands Up Piano",     "Rave",       2, 0, 4, 0, 0.6f, 0.3f, 66, 1, 4, 0.5f,  0,  3, "I:M V:M vi:m IV:M"),
        make ("Field At Dawn",      "Rave",       2, 7, 8, 1, 0.8f, 0.0f, 64, 1, 5, 0.45f, 0,  58),
        make ("Dark Stab",          "Rave",       3, 2, 4, 0, 0.5f, 0.0f, 60, 1, 4, 0.4f,  0,  7, "i:m bVI:M bIII:M bVII:M"),
        make ("Warehouse Minor",    "Rave",       3, 9, 4, 0, 0.7f, 0.3f, 62, 1, 3, 0.5f,  0,  19),
        make ("Yard Vamp",          "Dub",        4, 7, 4, 0, 0.9f, 0.0f, 60, 1, 8, 0.8f,  12, 4, "i:m i:m bVII:M* bVII:M"),
        make ("Two Chord Steppa",   "Dub",        4, 2, 2, 1, 1.0f, 0.3f, 58, 2, 0, 1.0f,  0,  31),
        make ("Mothership Groove",  "Electrofunk",5, 4, 4, 2, 0.9f, 0.4f, 60, 1, 9, 0.55f, 0,  8, "i:m IV:7 i:m IV:7"),
        make ("Robot Soul",         "Electrofunk",5, 0, 4, 2, 0.8f, 0.2f, 62, 1, 2, 0.7f,  3,  66),
    };
    return list;
}

std::string toText (const Preset& p)
{
    std::ostringstream os;
    os << "name=" << p.name << "\n"
       << "category=" << p.category << "\n"
       << "pool=" << p.pool << "\n"
       << "bars=" << p.bars << "\n"
       << "seed=" << p.seed << "\n"
       << "key=" << p.voicing.key << "\n"
       << "complexity=" << p.voicing.complexity << "\n"
       << "voiceLeading=" << p.voicing.voiceLeading << "\n"
       << "spread=" << p.voicing.spread << "\n"
       << "inversionLock=" << p.voicing.inversionLock << "\n"
       << "center=" << p.voicing.center << "\n"
       << "trigger=" << p.trigger << "\n"
       << "rhythm=" << p.rhythm << "\n"
       << "gate=" << p.gate << "\n"
       << "velocity=" << p.velocity << "\n"
       << "strum=" << p.strumMs << "\n"
       << "progression=" << progressionToText (p.progression) << "\n";
    return os.str();
}

bool fromText (const std::string& text, Preset& out)
{
    Preset p;
    std::istringstream is (text);
    std::string line;
    bool any = false;
    while (std::getline (is, line))
    {
        if (! line.empty() && line.back() == '\r') line.pop_back();
        const auto eq = line.find ('=');
        if (eq == std::string::npos) continue;
        const std::string k = line.substr (0, eq), v = line.substr (eq + 1);
        const int i = std::atoi (v.c_str());
        const float f = (float) std::atof (v.c_str());
        any = true;
        if (k == "name") p.name = v;
        else if (k == "category") p.category = v;
        else if (k == "pool") p.pool = i;
        else if (k == "bars") p.bars = (i == 2 || i == 8) ? i : 4;
        else if (k == "seed") p.seed = (uint32_t) std::strtoul (v.c_str(), nullptr, 10);
        else if (k == "key") p.voicing.key = wrap12 (i);
        else if (k == "complexity") p.voicing.complexity = i < 0 ? 0 : i > 3 ? 3 : i;
        else if (k == "voiceLeading") p.voicing.voiceLeading = f;
        else if (k == "spread") p.voicing.spread = f;
        else if (k == "inversionLock") p.voicing.inversionLock = i;
        else if (k == "center") p.voicing.center = i;
        else if (k == "trigger") p.trigger = i;
        else if (k == "rhythm") p.rhythm = i;
        else if (k == "gate") p.gate = f;
        else if (k == "velocity") p.velocity = i;
        else if (k == "strum") p.strumMs = i;
        else if (k == "progression") { if (! v.empty()) progressionFromText (v, p.progression); }
    }
    if (! any) return false;
    out = p;
    return true;
}

} // namespace cpl
