// DSP de Nion Double: C++17 puro, sin JUCE. Sin asignaciones ni locks en process().
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace nion {
constexpr int   kVoices  = 4;
constexpr float kPi      = 3.14159265358979f;
constexpr float kMuteDb  = -60.0f;   // -60 dB = -inf

inline float dbToGain(float db) { return db <= kMuteDb ? 0.0f : std::pow(10.0f, db * 0.05f); }

struct SineTable {
    float t[1025];
    SineTable() { for (int i = 0; i <= 1024; ++i) t[i] = std::sin(2.0f * kPi * (float) i / 1024.0f); }
    float operator()(float phase) const {           // phase >= 0, en ciclos
        phase -= (float) (int) phase;
        const float x = phase * 1024.0f;
        const int i = (int) x;
        return t[i] + (t[i + 1] - t[i]) * (x - (float) i);
    }
};

// Válido también con -ffast-math (mira los bits del exponente)
inline bool isBad(float v) {
    std::uint32_t u; std::memcpy(&u, &v, sizeof u);
    return (u & 0x7f800000u) == 0x7f800000u;
}

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] {}, z2[2] {};
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    float process(float x, int ch) {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch] + 1.0e-20f;
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
    void set(float nb0, float nb1, float nb2, float a0, float na1, float na2) {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
    void highPass(float f, float sr) {
        const float w = 2 * kPi * f / sr, c = std::cos(w), al = std::sin(w) * 0.7071f;
        set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void shelf(bool high, float f, float db, float sr) {   // RBJ, pendiente 1
        const float A = std::pow(10.0f, db / 40.0f), w = 2 * kPi * std::min(f, sr * 0.45f) / sr;
        const float c = std::cos(w), k = 2 * std::sqrt(A) * std::sin(w) * 0.7071f;
        const float s = high ? -1.0f : 1.0f;
        set(A * ((A + 1) - s * (A - 1) * c + k),
            s * 2 * A * ((A - 1) - s * (A + 1) * c),
            A * ((A + 1) - s * (A - 1) * c - k),
            (A + 1) + s * (A - 1) * c + k,
            -s * 2 * ((A - 1) + s * (A + 1) * c),
            (A + 1) + s * (A - 1) * c - k);
    }
    float magnitude(float f, float sr) const {   // solo para la GUI
        const float w = 2 * kPi * f / sr;
        const float c1 = std::cos(w), c2 = std::cos(2 * w), s1 = std::sin(w), s2 = std::sin(2 * w);
        const float nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2;
        const float dr = 1 + a1 * c1 + a2 * c2,  di = a1 * s1 + a2 * s2;
        return std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di));
    }
};

struct VoiceParams { float gainDb, pan, delayMs, fdbk, oct, detune, depth, rate; };
struct Params {
    bool direct = true, align = true, bypass = false;
    float directDb = 0, directPan = 0, hpfHz = 80;   // hpfHz 0 = Off
    float lowDb = 0, highHz = 4000, highDb = 0, outputDb = 0;
    VoiceParams v[kVoices] {};
};

struct Voice {
    std::vector<float> buf;
    int write = 0;
    float gl = 0, gr = 0, delay = 0, fb = 0, depth = 0, shift = 0;
    float lfo = 0, grain = 0;
    bool dirty = false;
};

class Engine {
public:
    float lfoValue[kVoices] {};   // LFO actual * depth, para la GUI

    void prepare(double sampleRate) {   // único sitio donde se reserva memoria
        sr = (float) sampleRate;
        int size = 1;
        while (size < (int) (sr * 0.14f) + 8) size <<= 1;
        mask = size - 1;
        for (auto& v : voices) { v.buf.assign((size_t) size, 0.0f); v.dirty = false; v.write = 0; }
        smooth = 1.0f - std::exp(-1.0f / (0.02f * sr));
        window = 0.030f * sr;
        reset();
    }

    void reset() {
        for (auto& v : voices) {
            if (v.dirty) { std::fill(v.buf.begin(), v.buf.end(), 0.0f); v.dirty = false; }
            v.gl = v.gr = 0; v.delay = 0; v.grain = 0; v.shift = 0;
        }
        hpf.reset(); low.reset(); high.reset();
        resetLfos(lastAlign);
        first = true;
    }

    void resetLfos(bool align) {
        for (int i = 0; i < kVoices; ++i) voices[i].lfo = align ? 0.0f : 0.25f * (float) i;
    }

    // inL/inR pueden ser los mismos punteros que outL/outR
    void process(const float* inL, const float* inR, float* outL, float* outR, int n, const Params& p) {
        if (p.align != lastAlign) { lastAlign = p.align; resetLfos(p.align); }
        const float bypTarget = p.bypass ? 0.0f : 1.0f;
        if (p.bypass && active < 1.0e-4f) {          // bypass total: casi sin CPU
            if (! idle) { reset(); idle = true; }
            active = 0;
            if (outL != inL) std::copy(inL, inL + n, outL);
            if (outR != inR) std::copy(inR, inR + n, outR);
            return;
        }
        idle = false;

        if (p.hpfHz > 0) hpf.highPass(p.hpfHz, sr);
        const bool useLow = std::abs(p.lowDb) > 0.05f, useHigh = std::abs(p.highDb) > 0.05f;
        if (useLow)  low.shelf(false, 62.0f, p.lowDb, sr);
        if (useHigh) high.shelf(true, p.highHz, p.highDb, sr);

        const float dg = p.direct ? dbToGain(p.directDb) : 0.0f;
        const float dlT = dg * (p.directPan <= 0 ? 1.0f : 1.0f - p.directPan);
        const float drT = dg * (p.directPan >= 0 ? 1.0f : 1.0f + p.directPan);
        const float outT = dbToGain(p.outputDb);
        if (first) { dl = dlT; dr = drT; out = outT; }

        struct T { float gl, gr, delay, fb, depth, shift, lfoInc, grainInc; bool on; } t[kVoices];
        for (int i = 0; i < kVoices; ++i) {
            const auto& q = p.v[i];
            auto& v = voices[i];
            const float g = dbToGain(q.gainDb), a = (q.pan + 1.0f) * kPi * 0.25f;
            const float ratio = std::pow(2.0f, q.oct + q.detune / 1200.0f);
            const bool shifted = std::abs(ratio - 1.0f) > 1.0e-5f;
            t[i] = { g * std::cos(a), g * std::sin(a), std::max(1.0f, q.delayMs * 0.001f * sr),
                     q.fdbk * 0.0095f, q.depth * 0.01f, shifted ? 1.0f : 0.0f,
                     q.rate / sr, (1.0f - ratio) / window, true };
            t[i].on = g > 0 || v.gl > 1.0e-5f || v.gr > 1.0e-5f;
            if (! t[i].on && v.dirty) {              // voz muda: limpiar una sola vez
                std::fill(v.buf.begin(), v.buf.end(), 0.0f);
                v.dirty = false; v.gl = v.gr = 0;
            }
            if (first || v.delay <= 0) { v.delay = t[i].delay; v.fb = t[i].fb; v.depth = t[i].depth; v.shift = t[i].shift; }
        }
        first = false;
        const float modRange = 0.002f * sr;          // depth 100 % = +/- 2 ms

        for (int s = 0; s < n; ++s) {
            const float l = isBad(inL[s]) ? 0.0f : inL[s];
            const float r = isBad(inR[s]) ? 0.0f : inR[s];
            const float mono = 0.5f * (l + r);
            float wl = 0, wr = 0;

            for (int i = 0; i < kVoices; ++i) {
                if (! t[i].on) continue;
                auto& v = voices[i];
                v.gl += smooth * (t[i].gl - v.gl);
                v.gr += smooth * (t[i].gr - v.gr);
                v.delay += smooth * 0.25f * (t[i].delay - v.delay);
                v.fb    += smooth * (t[i].fb - v.fb);
                v.depth += smooth * (t[i].depth - v.depth);
                v.shift += smooth * (t[i].shift - v.shift);

                float mod = 0;
                if (v.depth > 1.0e-4f) {
                    const float m = sine(v.lfo) * v.depth;
                    mod = m * modRange;
                    lfoValue[i] = m;
                } else lfoValue[i] = 0;
                v.lfo += t[i].lfoInc; if (v.lfo >= 1.0f) v.lfo -= 1.0f;

                const float base = std::max(1.0f, v.delay + mod);
                const float clean = read(v, base);
                float wet = clean;

                if (v.shift > 1.0e-3f) {             // pitch shift: 2 cabezales cruzados
                    v.grain += t[i].grainInc;
                    v.grain -= std::floor(v.grain);
                    float p2 = v.grain + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
                    float w = sine(v.grain * 0.5f); w *= w;
                    const float pitched = w * read(v, base + v.grain * window)
                                        + (1.0f - w) * read(v, base + p2 * window);
                    wet += v.shift * (pitched - clean);
                }

                const float f = std::max(-1.5f, std::min(1.5f, clean * v.fb));
                v.buf[(size_t) v.write] = mono + f - f * f * f * (4.0f / 27.0f) + 1.0e-20f;
                v.write = (v.write + 1) & mask;
                v.dirty = true;

                wl += wet * v.gl;
                wr += wet * v.gr;
            }

            if (p.hpfHz > 0) { wl = hpf.process(wl, 0); wr = hpf.process(wr, 1); }

            dl += smooth * (dlT - dl);
            dr += smooth * (drT - dr);
            out += smooth * (outT - out);
            active += smooth * (bypTarget - active);

            float yl = l * dl + wl, yr = r * dr + wr;
            if (useLow)  { yl = low.process(yl, 0);  yr = low.process(yr, 1); }
            if (useHigh) { yl = high.process(yl, 0); yr = high.process(yr, 1); }

            outL[s] = l + active * (yl * out - l);
            outR[s] = r + active * (yr * out - r);
        }
    }

private:
    float read(const Voice& v, float d) const {      // interpolación lineal, d >= 1
        const int i = (int) d;
        const float fr = d - (float) i;
        const float a = v.buf[(size_t) ((v.write - i) & mask)];
        const float b = v.buf[(size_t) ((v.write - i - 1) & mask)];
        return a + (b - a) * fr;
    }

    SineTable sine;
    Voice voices[kVoices];
    Biquad hpf, low, high;
    float sr = 44100, smooth = 0, window = 1323, dl = 1, dr = 1, out = 1, active = 1;
    int mask = 0;
    bool first = true, lastAlign = true, idle = false;
};
} // namespace nion
