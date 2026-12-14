// Offline test of the reverb engine: renders an impulse response and measures
// RT60 per octave band, wet energy, L/R correlation and echo density.
// Build: g++ -O2 -std=c++17 -I../Source ir_test.cpp -o ir_test
#include "KumoReverb.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace kumo;

static void writeWav (const char* path, const std::vector<float>& l, const std::vector<float>& r, int fs)
{
    FILE* f = std::fopen (path, "wb");
    if (! f) return;
    const uint32_t n = (uint32_t) l.size();
    const uint32_t dataBytes = n * 2 * 4;
    auto w32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + dataBytes); std::fwrite ("WAVE", 1, 4, f);
    std::fwrite ("fmt ", 1, 4, f); w32 (16); w16 (3); w16 (2); w32 ((uint32_t) fs); w32 ((uint32_t) fs * 8); w16 (8); w16 (32);
    std::fwrite ("data", 1, 4, f); w32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i) { std::fwrite (&l[i], 4, 1, f); std::fwrite (&r[i], 4, 1, f); }
    std::fclose (f);
}

// band-pass by HP + LP biquads (2 each)
static std::vector<float> band (const std::vector<float>& x, double fs, double fc)
{
    Biquad h1, h2, l1, l2;
    const double lo = fc / std::sqrt (2.0), hi = fc * std::sqrt (2.0);
    h1.setHighpass (fs, lo); h2.setHighpass (fs, lo);
    l1.setLowpass (fs, hi);  l2.setLowpass (fs, hi);
    std::vector<float> y (x.size());
    for (size_t i = 0; i < x.size(); ++i) y[i] = l2.process (l1.process (h2.process (h1.process (x[i]))));
    return y;
}

static double rt60 (const std::vector<float>& x, double fs)
{
    std::vector<double> edc (x.size());
    double acc = 0.0;
    for (size_t i = x.size(); i-- > 0;) { acc += (double) x[i] * x[i]; edc[i] = acc; }
    const double total = edc[0];
    // T30: fit between -5 and -35 dB
    int i5 = -1, i35 = -1;
    for (size_t i = 0; i < edc.size(); ++i)
    {
        const double db = 10.0 * std::log10 (edc[i] / total + 1e-30);
        if (i5 < 0 && db <= -5.0) i5 = (int) i;
        if (i35 < 0 && db <= -35.0) { i35 = (int) i; break; }
    }
    if (i5 < 0 || i35 < 0) return -1.0;
    return 2.0 * (i35 - i5) / fs;
}

int main (int argc, char** argv)
{
    const int fs = argc > 1 ? std::atoi (argv[1]) : 48000;
    HallReverb rv;
    rv.prepare (fs);

    const int len = fs * 6;
    std::vector<float> outL (len), outR (len);
    for (int ch = 0; ch < 2; ++ch)
    {
        rv.reset();
        std::vector<float> l (len), r (len);
        for (int i = 0; i < len; ++i)
        {
            const float in = i == 0 ? 1.0f : 0.0f;
            rv.process (ch == 0 ? in : 0.0f, ch == 1 ? in : 0.0f, l[i], r[i]);
        }
        if (ch == 0) { outL = l; outR = r; }

        double eL = 0, eR = 0, cross = 0, peak = 0;
        for (int i = 0; i < len; ++i) { eL += l[i] * l[i]; eR += r[i] * r[i]; cross += l[i] * r[i]; peak = std::max (peak, (double) std::fabs (l[i])); }
        std::printf ("input %s: energy L %.3f R %.3f (sum %.3f)  corr %.3f  peak %.3f\n",
                     ch == 0 ? "L" : "R", eL, eR, eL + eR, cross / std::sqrt (eL * eR), peak);
    }

    std::printf ("RT60 (T30) per octave band, input L -> out L:\n");
    for (double fc : { 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0 })
        std::printf ("  %5.0f Hz: %.2f s\n", fc, rt60 (band (outL, fs, fc), fs));
    std::printf ("  broadband: %.2f s\n", rt60 (outL, fs));

    // echo density (normalised, Abel & Huang): fraction of samples outside 1 std in 20 ms windows
    std::printf ("echo density profile (1.0 = gaussian):\n  ");
    const int win = fs / 50;
    for (int t = 0; t < fs / 2; t += fs / 40)
    {
        double s2 = 0; for (int i = t; i < t + win; ++i) s2 += outL[i] * outL[i];
        const double sd = std::sqrt (s2 / win);
        int outside = 0; for (int i = t; i < t + win; ++i) if (std::fabs (outL[i]) > sd) ++outside;
        std::printf ("%.2f ", (double) outside / win / 0.3173);
    }
    std::printf ("\n");

    // stability with loud noise for 10 s
    {
        rv.reset();
        uint32_t seed = 1; double maxOut = 0;
        for (int i = 0; i < fs * 10; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const float n = ((float) (seed >> 8) / 8388608.0f - 1.0f);
            float a, b; rv.process (n, -n, a, b);
            maxOut = std::max (maxOut, (double) std::fabs (a));
        }
        std::printf ("noise test max |out| = %.3f\n", maxOut);
    }

    if (argc > 2) writeWav (argv[2], outL, outR, fs);
    return 0;
}
