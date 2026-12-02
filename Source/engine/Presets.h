// Factory presets and the user preset text format (key=value lines).
#pragma once

#include "Engine.h"

#include <string>
#include <vector>

namespace cpl
{

struct Preset
{
    std::string name = "Init", category = "User";
    int pool = 0, bars = 4;                 // bars: 2, 4 or 8
    uint32_t seed = 1;
    VoicingSettings voicing;                // key, complexity, voice leading, spread, inversion, register
    int trigger = 1, rhythm = 0, velocity = 96, strumMs = 0;
    float gate = 0.9f;
    Progression progression;                // empty: written from pool + seed
};

const std::vector<Preset>& factoryPresets();

std::string toText (const Preset& p);
bool fromText (const std::string& text, Preset& out);

} // namespace cpl
