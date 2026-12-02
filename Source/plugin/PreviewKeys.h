// A small built-in keys sound so progressions can be heard without routing the MIDI to an
// instrument (on by default in the standalone app). A soft two-operator FM bell-piano with a
// slow decay and a gentle tremolo: enough to judge the voicings, not a finished instrument.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace cpl
{
class PreviewKeys
{
public:
    void prepare (double sr) { sampleRate = sr; for (auto& v : voices) v = {}; tremPhase = 0.0; }

    void noteOn (int ch, int pitch, int vel)
    {
        Voice* target = nullptr;
        for (auto& v : voices) if (! v.active) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices) if (v.age > target->age) target = &v;
        }
        *target = {};
        target->active = true;
        target->channel = ch;
        target->pitch = pitch;
        target->gain = 0.07f * (0.35f + 0.65f * (float) vel / 127.0f);
        target->inc = 440.0 * std::pow (2.0, (pitch - 69) / 12.0) / sampleRate;
        target->index = 1.2f + 1.6f * (float) vel / 127.0f;
        target->pan = 0.5f + 0.25f * (float) std::sin (pitch * 1.7);
    }

    void noteOff (int ch, int pitch)
    {
        for (auto& v : voices)
            if (v.active && ! v.releasing && v.channel == ch && v.pitch == pitch) v.releasing = true;
    }

    void allOff() { for (auto& v : voices) v.releasing = true; }

    void render (float* left, float* right, int start, int num, float level)
    {
        constexpr double twoPi = 6.283185307179586;
        const float release = (float) std::exp (-1.0 / (0.12 * sampleRate));
        const float decay = (float) std::exp (-1.0 / (2.5 * sampleRate));
        const float indexDecay = (float) std::exp (-1.0 / (0.25 * sampleRate));
        const double tremInc = 4.5 / sampleRate;
        double trem0 = tremPhase;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            ++v.age;
            double trem = trem0;
            for (int i = start; i < start + num; ++i)
            {
                v.env *= v.releasing ? release : decay;
                v.index *= indexDecay;
                v.phase += v.inc;
                if (v.phase >= 1.0) v.phase -= 1.0;
                const double ph = v.phase * twoPi;
                const float s = (float) std::sin (ph + v.index * std::sin (ph)) * v.env * v.gain * level;
                trem += tremInc;
                const float t = 0.12f * (float) std::sin (trem * twoPi);
                left[i] += s * (1.0f - v.pan + t);
                right[i] += s * (v.pan - t);
                if (v.env < 1.0e-4f) { v.active = false; break; }
            }
        }
        tremPhase = std::fmod (trem0 + tremInc * num, 1.0);
    }

private:
    struct Voice
    {
        bool active = false, releasing = false;
        int channel = 0, pitch = 0;
        uint32_t age = 0;
        float env = 1.0f, gain = 0.0f, index = 0.0f, pan = 0.5f;
        double phase = 0.0, inc = 0.0;
    };
    std::array<Voice, 24> voices {};
    double sampleRate = 44100.0, tremPhase = 0.0;
};
} // namespace cpl
