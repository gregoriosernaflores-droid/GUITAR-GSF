#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>
// MODO DEMOSTRACIÓN: cuerda por síntesis Karplus-Strong. NO son grabaciones.
class GuitarEngine
{
    struct Voice {
        std::array<float, 4096> buf{};
        float delay = 100, gain = 0, fb = 0.99f, last = 0, bright = 0.6f;
        int write = 0, wait = 0, life = 0, art = 0; bool fx = false, on = false;
    };
    std::array<Voice, 32> voices;
    juce::Random rnd; double sr = 44100; int next = 0;
public:
    void prepare(double rate) { sr = rate; for (auto& v : voices) v.on = false; }
    void damp(int art) {
        for (auto& v : voices) if (v.on && (art < 0 || v.art == art)) {
            if (v.wait > 0) v.on = false;
            else { v.fb = 0.90f; v.life = juce::jmin(v.life, (int)(0.06 * sr)); }
        }
    }
    void pluck(float midi, float gain, float t60, float bright, int wait, int art, bool fx)
    {
        Voice& v = voices[(size_t)next]; next = (next + 1) % (int)voices.size();
        const float f = 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
        v.delay = juce::jlimit(2.0f, 4090.0f, (float)sr / f - 0.5f);
        v.buf.fill(0.0f);
        float lp = 0;
        const int n = (int)v.delay + 2;
        for (int i = 0; i < n; ++i) {   // excitación distinta cada vez (ataque de púa)
            lp += bright * ((rnd.nextFloat() * 2 - 1) - lp);
            v.buf[(size_t)i] = lp;
        }
        v.write = n; v.gain = gain; v.fb = std::pow(0.001f, 1.0f / (f * t60));
        v.last = 0; v.bright = bright; v.wait = wait; v.life = (int)(t60 * sr);
        v.art = art; v.fx = fx; v.on = true;
    }
    void render(float& dry, float& fx)
    {
        for (auto& v : voices) {
            if (!v.on) continue;
            if (v.wait > 0) { --v.wait; continue; }
            float r = (float)v.write - v.delay; if (r < 0) r += 4096.0f;
            const int i = (int)r; const float a = r - (float)i;
            const float s = v.buf[(size_t)i] * (1 - a) + v.buf[(size_t)((i + 1) & 4095)] * a;
            v.buf[(size_t)v.write] = v.fb * 0.5f * (s + v.last);
            v.last = s; v.write = (v.write + 1) & 4095;
            (v.fx ? fx : dry) += s * v.gain;
            if (--v.life <= 0) v.on = false;
        }
    }
};
