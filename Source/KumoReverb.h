// Kumo Hall – reverb engine
// A 16-line feedback delay network with input diffusion, early reflections,
// frequency-dependent decay (3-band, Jot-style) and subtle delay modulation.
// No JUCE dependency so it can be tested offline.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace kumo
{

constexpr double kPi = 3.14159265358979323846;

//==============================================================================
// Fixed parameters of the "voice". Tuned for a smooth, dark-ish concert hall.
struct HallSettings
{
    double preDelayMs    = 21.0;   // gap before the reverb sets in
    double rt60Low       = 2.35;   // s, below lowXover
    double rt60Mid       = 2.00;   // s
    double rt60High      = 1.10;   // s, above highXover
    double lowXoverHz    = 240.0;
    double highXoverHz   = 3800.0;
    double inputHpHz     = 85.0;   // keeps the hall clear of rumble
    double inputLpHz     = 9500.0; // soft top end, no fizz
    double modDepthMs    = 0.32;   // tiny – removes metallic ringing, no chorus
    double earlyLevel    = 0.55;   // early reflections vs late tail
};

//==============================================================================
class DelayLine
{
public:
    void setMaxDelay (int samples)
    {
        int size = 1;
        while (size < samples + 4) size <<= 1;
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writePos = 0;
    }

    void clear() { std::fill (buffer.begin(), buffer.end(), 0.0f); }

    inline void push (float x)
    {
        writePos = (writePos + 1) & mask;
        buffer[(size_t) writePos] = x;
    }

    // delay >= 1 : sample written `delay` pushes ago
    inline float read (int delay) const
    {
        return buffer[(size_t) ((writePos - delay) & mask)];
    }

    // fractional read, 4-point cubic Hermite
    inline float readFrac (float delay) const
    {
        const int   d    = (int) delay;
        const float frac = delay - (float) d;
        const float xm1 = read (d - 1);
        const float x0  = read (d);
        const float x1  = read (d + 1);
        const float x2  = read (d + 2);
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * frac + c2) * frac + c1) * frac + x0;
    }

private:
    std::vector<float> buffer;
    int mask = 0, writePos = 0;
};

//==============================================================================
// Schroeder allpass, used for diffusion
class Allpass
{
public:
    void prepare (int delaySamples, float gain)
    {
        delay = std::max (1, delaySamples);
        g = gain;
        line.setMaxDelay (delay + 1);
    }
    void clear() { line.clear(); }

    inline float process (float x)
    {
        const float d = line.read (delay - 1); // value delayed by `delay` samples
        const float v = x + g * d;
        line.push (v);
        return d - g * v;
    }

private:
    DelayLine line;
    int delay = 1;
    float g = 0.5f;
};

//==============================================================================
// RBJ biquad (transposed direct form II)
class Biquad
{
public:
    void setHighpass (double fs, double f, double q = 0.7071) { design (fs, f, q, true); }
    void setLowpass  (double fs, double f, double q = 0.7071) { design (fs, f, q, false); }
    void clear() { z1 = z2 = 0.0f; }

    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    void design (double fs, double f, double q, bool hp)
    {
        f = std::min (f, fs * 0.45);
        const double w = 2.0 * kPi * f / fs;
        const double cw = std::cos (w), sw = std::sin (w);
        const double alpha = sw / (2.0 * q);
        const double a0 = 1.0 + alpha;
        double nb0, nb1, nb2;
        if (hp) { nb0 = (1.0 + cw) * 0.5; nb1 = -(1.0 + cw); nb2 = nb0; }
        else    { nb0 = (1.0 - cw) * 0.5; nb1 =  (1.0 - cw); nb2 = nb0; }
        b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0);
        a1 = (float) (-2.0 * cw / a0);
        a2 = (float) ((1.0 - alpha) / a0);
    }

    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;
};

//==============================================================================
// First-order shelving filter: unity at one end, gain `k` at the other.
class OnePoleShelf
{
public:
    // lowShelf: gain k below fc, 1 above.  highShelf: 1 below, k above.
    void set (double fs, double fc, double k, bool lowShelf)
    {
        const double t = std::tan (kPi * std::min (fc, fs * 0.45) / fs);
        // analog prototypes: low shelf  (s + k*wc)/(s + wc)
        //                    high shelf (k*s + wc)/(s + wc)   (wc normalised -> t)
        double nb0, nb1, na0, na1;
        if (lowShelf) { nb0 = 1.0 + k * t; nb1 = -1.0 + k * t; na0 = 1.0 + t; na1 = -1.0 + t; }
        else          { nb0 = k + t;       nb1 = -k + t;       na0 = 1.0 + t; na1 = -1.0 + t; }
        b0 = (float) (nb0 / na0);
        b1 = (float) (nb1 / na0);
        a1 = (float) (na1 / na0);
    }
    void clear() { z = 0.0f; }

    inline float process (float x)
    {
        const float y = b0 * x + z;
        z = b1 * x - a1 * y;
        return y;
    }

private:
    float b0 = 1, b1 = 0, a1 = 0, z = 0;
};

//==============================================================================
class HallReverb
{
public:
    static constexpr int N = 16;

    void prepare (double sampleRate, const HallSettings& s = {})
    {
        fs = sampleRate;
        settings = s;
        const double msToSmp = fs / 1000.0;

        // ---- pre-delay
        preDelaySamples = std::max (1, (int) std::round (settings.preDelayMs * msToSmp));
        for (auto& p : preDelay) p.setMaxDelay (preDelaySamples + 1);

        // ---- input band limiting
        for (int c = 0; c < 2; ++c)
        {
            inHp[c].setHighpass (fs, settings.inputHpHz);
            inLp[c].setLowpass  (fs, settings.inputLpHz, 0.6);
        }

        // ---- input diffusion (per channel, slightly different lengths)
        static constexpr double diffMs[2][4] = { { 4.771, 3.595, 12.73, 9.307 },
                                                 { 5.013, 3.713, 12.29, 9.733 } };
        static constexpr float  diffG[4] = { 0.62f, 0.62f, 0.55f, 0.55f };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 4; ++i)
                inDiff[c][i].prepare (nextPrime ((int) (diffMs[c][i] * msToSmp)), diffG[i]);

        // ---- early reflections: tapped delay line, deterministic pseudo-random taps
        {
            const double maxErMs = 96.0;
            erMax = (int) (maxErMs * msToSmp) + 4;
            for (auto& l : erLine) l.setMaxDelay (erMax);

            uint32_t seed = 0x6b756d6f; // "kumo"
            auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (double) (seed >> 8) / 16777216.0; };

            for (int out = 0; out < 2; ++out)
            {
                double energy = 0.0;
                for (size_t k = 0; k < (size_t) kErTaps; ++k)
                {
                    // taps get denser with time, like a real room
                    const double u   = ((double) k + 0.25 + 0.5 * rnd()) / kErTaps;
                    const double tMs = 6.0 + (maxErMs - 8.0) * std::pow (u, 0.72);
                    const double amp = std::exp (-tMs / 38.0) * (0.55 + 0.45 * rnd());
                    erTap[out][k].delay   = std::max (1, (int) (tMs * msToSmp));
                    erTap[out][k].gain    = (float) (amp * (rnd() < 0.5 ? -1.0 : 1.0));
                    erTap[out][k].fromOpp = rnd() < 0.38; // some taps from the opposite side
                    energy += amp * amp;
                }
                const float norm = (float) (1.0 / std::sqrt (energy));
                for (auto& t : erTap[out]) t.gain *= norm;
            }
            for (int c = 0; c < 2; ++c)
            {
                erDiff[c].prepare (nextPrime ((int) ((c == 0 ? 2.31 : 2.57) * msToSmp)), 0.5f);
                erLp[c].setLowpass (fs, 7200.0, 0.6);
            }
        }

        // ---- late reverb: 16-line FDN
        static constexpr double baseMs[N] = { 31.3, 34.7, 37.9, 41.1, 44.6, 48.3, 52.1, 55.9,
                                              60.2, 64.7, 69.1, 73.8, 78.9, 84.2, 89.6, 95.3 };
        static constexpr double apMs[N]   = { 3.1, 5.3, 4.3, 6.7, 3.7, 7.9, 5.9, 4.7,
                                              8.3, 3.3, 6.1, 4.1, 7.3, 5.1, 8.9, 6.9 };
        // interleave short and long lines across the Hadamard groups
        static constexpr int order[N] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };

        const double modDepth = settings.modDepthMs * msToSmp;
        for (int i = 0; i < N; ++i)
        {
            const int idx = order[i];
            int len = nextPrime ((int) (baseMs[idx] * msToSmp));
            const int apLen = nextPrime ((int) (apMs[i] * msToSmp));
            delayLen[i] = (float) len;
            lines[i].setMaxDelay (len + (int) modDepth + 8);
            lineAp[i].prepare (apLen, (i & 1) ? 0.42f : -0.42f);

            // decay per pass, including the in-loop allpass delay
            const double loopSec = (len + apLen) / fs;
            const double gLow  = std::pow (10.0, -3.0 * loopSec / settings.rt60Low);
            const double gMid  = std::pow (10.0, -3.0 * loopSec / settings.rt60Mid);
            const double gHigh = std::pow (10.0, -3.0 * loopSec / settings.rt60High);
            midGain[i] = (float) gMid;
            lowShelf[i].set  (fs, settings.lowXoverHz,  gLow  / gMid, true);
            highShelf[i].set (fs, settings.highXoverHz, gHigh / gMid, false);

            // slow, incommensurate modulation
            modRate[i]  = 0.11 + 0.047 * i + 0.013 * (i % 3);
            modPhase[i] = 2.0 * kPi * std::fmod (0.618034 * (i + 1), 1.0);
            modAmp[i]   = (float) (modDepth * (0.6 + 0.4 * std::fmod (0.7548 * (i + 3), 1.0)));
            modInc[i]   = 2.0 * kPi * modRate[i] / fs;
        }

        // ---- output conditioning of the wet signal
        for (int c = 0; c < 2; ++c)
        {
            outHp[c].setHighpass (fs, 95.0, 0.6);
            outLp[c].setLowpass  (fs, 11000.0, 0.6);
        }

        reset();
    }

    void reset()
    {
        for (auto& p : preDelay) p.clear();
        for (int c = 0; c < 2; ++c)
        {
            inHp[c].clear(); inLp[c].clear();
            for (auto& a : inDiff[c]) a.clear();
            erLine[c].clear(); erDiff[c].clear(); erLp[c].clear();
            outHp[c].clear(); outLp[c].clear();
        }
        for (int i = 0; i < N; ++i)
        {
            lines[i].clear(); lineAp[i].clear();
            lowShelf[i].clear(); highShelf[i].clear();
            state[i] = 0.0f;
        }
    }

    // Processes one stereo sample, returns 100% wet signal (roughly unit energy gain).
    inline void process (float inL, float inR, float& outL, float& outR)
    {
        // pre-delay
        preDelay[0].push (inL);
        preDelay[1].push (inR);
        float x[2] = { preDelay[0].read (preDelaySamples), preDelay[1].read (preDelaySamples) };

        // band-limit
        for (int c = 0; c < 2; ++c)
            x[c] = inLp[c].process (inHp[c].process (x[c]));

        // early reflections
        erLine[0].push (x[0]);
        erLine[1].push (x[1]);
        float er[2];
        for (int o = 0; o < 2; ++o)
        {
            float acc = 0.0f;
            for (const auto& t : erTap[o])
                acc += t.gain * erLine[t.fromOpp ? 1 - o : o].read (t.delay);
            er[o] = erLp[o].process (erDiff[o].process (acc));
        }

        // diffused input to the late field (dry + a share of the early pattern)
        float d[2];
        for (int c = 0; c < 2; ++c)
        {
            float v = x[c] + 0.5f * er[c];
            for (auto& a : inDiff[c]) v = a.process (v);
            d[c] = v;
        }

        // ---- FDN
        // read lines (modulated)
        float y[N];
        for (int i = 0; i < N; ++i)
        {
            modPhase[i] += modInc[i];
            if (modPhase[i] > 2.0 * kPi) modPhase[i] -= 2.0 * kPi;
            const float dly = delayLen[i] + modAmp[i] * (float) std::sin (modPhase[i]) - modAmp[i] - 2.0f;
            float v = lines[i].readFrac (std::max (2.0f, dly));
            v = lineAp[i].process (v);
            // frequency dependent decay
            v = highShelf[i].process (lowShelf[i].process (v)) * midGain[i];
            y[i] = v;
        }

        // late output taps (before mixing), orthogonal sign patterns L / R
        float lateL = 0.0f, lateR = 0.0f;
        for (int i = 0; i < N; ++i)
        {
            lateL += kOutSignL[i] * y[i];
            lateR += kOutSignR[i] * y[i];
        }

        // Hadamard mixing (orthonormal)
        hadamard16 (y);

        // inject input and write back
        for (int i = 0; i < N; ++i)
        {
            const float in = kInSignL[i] * d[0] + kInSignR[i] * d[1];
            lines[i].push (y[i] + kInputGain * in);
        }

        float wl = kErOut * settings.earlyLevel * er[0] + kLateOut * lateL;
        float wr = kErOut * settings.earlyLevel * er[1] + kLateOut * lateR;
        outL = outLp[0].process (outHp[0].process (wl));
        outR = outLp[1].process (outHp[1].process (wr));
    }

    double getSampleRate() const { return fs; }

    // overall wet level trim, measured with tools/ir_test.cpp
    static constexpr float kErOut    = 0.70f;
    static constexpr float kLateOut  = 0.62f;
    static constexpr float kInputGain = 0.25f;

private:
    static inline void hadamard16 (float* v)
    {
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = v[j], b = v[j + h];
                    v[j] = a + b;
                    v[j + h] = a - b;
                }
        for (int i = 0; i < N; ++i) v[i] *= 0.25f; // 1/sqrt(16)
    }

    static int nextPrime (int n)
    {
        if (n < 3) return 3;
        auto isPrime = [] (int v) {
            if (v % 2 == 0) return false;
            for (int k = 3; k * k <= v; k += 2) if (v % k == 0) return false;
            return true;
        };
        while (! isPrime (n)) ++n;
        return n;
    }

    static constexpr float kInSignL[N]  = {  1,  1, -1,  1, -1,  1,  1, -1,  1, -1, -1,  1,  1, -1,  1, -1 };
    static constexpr float kInSignR[N]  = {  1, -1,  1,  1,  1, -1,  1, -1, -1,  1, -1, -1,  1,  1, -1, -1 };
    static constexpr float kOutSignL[N] = {  1, -1, -1,  1,  1,  1, -1, -1,  1, -1,  1,  1, -1,  1, -1, -1 };
    static constexpr float kOutSignR[N] = {  1,  1,  1, -1, -1,  1, -1,  1, -1, -1,  1, -1, -1,  1,  1, -1 };

    static constexpr int kErTaps = 22;
    struct Tap { int delay = 1; float gain = 0.0f; bool fromOpp = false; };

    double fs = 48000.0;
    HallSettings settings;

    DelayLine preDelay[2];
    int preDelaySamples = 1;
    Biquad inHp[2], inLp[2], outHp[2], outLp[2], erLp[2];
    Allpass inDiff[2][4];

    DelayLine erLine[2];
    int erMax = 0;
    std::array<Tap, kErTaps> erTap[2];
    Allpass erDiff[2];

    DelayLine lines[N];
    Allpass lineAp[N];
    OnePoleShelf lowShelf[N], highShelf[N];
    float midGain[N] {}, delayLen[N] {}, modAmp[N] {}, state[N] {};
    double modRate[N] {}, modPhase[N] {}, modInc[N] {};
};

} // namespace kumo
