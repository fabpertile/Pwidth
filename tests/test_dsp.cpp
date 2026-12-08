// Stand-alone tests of the DSP engine (no JUCE needed):  g++ -O2 -std=c++17 -I../Source test_dsp.cpp -o test_dsp && ./test_dsp
#include "Dsp.h"
#include <cstdio>
#include <random>
#include <vector>

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } else { std::printf("ok:   "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static void run (pw::Engine& e, std::vector<float>& L, std::vector<float>& R, const pw::Params& p)
{
    const int block = 256;
    for (size_t i = 0; i < L.size(); i += block)
        e.process (L.data() + i, R.data() + i, (int) std::min<size_t> (block, L.size() - i), p);
}

int main()
{
    const double fs = 48000.0;
    const int N = (int) (fs * 3);
    std::mt19937 rng (1);
    std::normal_distribution<float> nd (0.f, 0.2f);

    // 1. Hilbert: the two paths stay 90 degrees apart
    for (double f : { 100.0, 500.0, 2000.0, 8000.0 })
    {
        pw::Hilbert h; double sre = 0, sim = 0, cre = 0, cim = 0; // correlate with sin/cos of f
        float re, im;
        for (int n = 0; n < 48000; ++n)
        {
            const float x = (float) std::sin (2 * M_PI * f * n / fs);
            h.process (x, re, im);
            if (n > 4000) { const double s = std::sin (2 * M_PI * f * n / fs), c = std::cos (2 * M_PI * f * n / fs);
                            sre += re * s; cre += re * c; sim += im * s; cim += im * c; }
        }
        const double pr = std::atan2 (cre, sre), pi_ = std::atan2 (cim, sim);
        double diff = std::fmod (std::abs (pr - pi_) * 180 / M_PI, 360); if (diff > 180) diff = 360 - diff;
        CHECK (std::abs (diff - 90.0) < 3.0, "hilbert paths %.0f Hz differ by %.2f deg", f, diff);
    }

    // 2. neutral settings: the four bands sum to a flat magnitude (LR4 tree = allpass, so level matches
    //    the input but the waveform is phase-shifted; bypass is the bit-exact path)
    {
        pw::Engine e; e.prepare (fs); pw::Params p;
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; ++i) { L[i] = nd (rng); R[i] = nd (rng); }
        double pin = 0; for (int i = 4800; i < N; ++i) pin += L[i] * L[i] + R[i] * R[i];
        run (e, L, R, p);
        double pout = 0; for (int i = 4800; i < N; ++i) pout += L[i] * L[i] + R[i] * R[i];
        CHECK (std::abs (10 * std::log10 (pout / pin)) < 0.05, "neutral = same level (%.3f dB)", 10 * std::log10 (pout / pin));
        double worst = 0;
        for (double f : { 30.0, 100.0, 200.0, 500.0, 1000.0, 3000.0, 5000.0, 12000.0 })
        {
            pw::Engine e2; e2.prepare (fs);
            std::vector<float> a (N), c;
            for (int i = 0; i < N; ++i) a[i] = 0.5f * (float) std::sin (2 * M_PI * f * i / fs);
            c = a; run (e2, a, c, p);
            double s2 = 0; for (int i = N / 2; i < N; ++i) s2 += a[i] * a[i];
            worst = std::max (worst, std::abs (10 * std::log10 (s2 / (N / 2) / 0.125)));
        }
        CHECK (worst < 0.1, "neutral sine sweep flat within 0.1 dB (worst %.3f dB)", worst);
    }

    // 2b. band isolation: soloed band at 2 octaves from its crossover is >= 20 dB down for the neighbours' region
    {
        auto solo = [&] (int band, double f)
        {
            pw::Engine e; e.prepare (fs); pw::Params p; p.solo[band] = true;
            std::vector<float> L (N), R;
            for (int i = 0; i < N; ++i) L[i] = 0.5f * (float) std::sin (2 * M_PI * f * i / fs);
            R = L; run (e, L, R, p);
            double s2 = 0; for (int i = N / 2; i < N; ++i) s2 += L[i] * L[i];
            return 10 * std::log10 (s2 / (N / 2) / 0.125 + 1e-30);
        };
        CHECK (solo (3, 1000.0) < -40.0, "band 4 at 1 kHz is %.1f dB (LR4: > 40 dB down)", solo (3, 1000.0));
        CHECK (solo (0, 1000.0) < -40.0, "band 1 at 1 kHz is %.1f dB", solo (0, 1000.0));
        CHECK (solo (1, 50.0) < -12.0 && solo (1, 5000.0) < -12.0, "band 2 at 50 Hz / 5 kHz is %.1f / %.1f dB", solo (1, 50.0), solo (1, 5000.0));
        CHECK (std::abs (solo (1, 200.0) + 6.0) < 1.0 && std::abs (solo (2, 1000.0) + 6.0) < 1.0, "-6 dB at the corner (LR4): %.1f / %.1f dB", solo (1, 200.0), solo (2, 1000.0));
    }

    // 3. uncorrelated noise, target 0 amount 1 -> collapses to mono; output phase ~ 0
    {
        pw::Engine e; e.prepare (fs); pw::Params p;
        for (int b = 0; b < 4; ++b) { p.target[b] = 0.f; p.amount[b] = 1.f; }
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; ++i) { L[i] = nd (rng); R[i] = nd (rng); }
        run (e, L, R, p);
        for (int b = 0; b < 4; ++b)
            CHECK (e.outPhase[b].load() < 0.08f && e.inPhase[b].load() > 0.3f, "band %d: in %.2f -> out %.2f (collapse to mono)", b + 1, e.inPhase[b].load(), e.outPhase[b].load());
    }

    // 4. mono noise, target 1 amount 1 -> fully out of phase; output phase ~ 1
    {
        pw::Engine e; e.prepare (fs); pw::Params p;
        for (int b = 0; b < 4; ++b) { p.target[b] = 1.f; p.amount[b] = 1.f; }
        std::vector<float> L (N), R;
        for (int i = 0; i < N; ++i) L[i] = nd (rng);
        R = L; run (e, L, R, p);
        for (int b = 0; b < 4; ++b)
            CHECK (e.outPhase[b].load() > 0.92f && e.inPhase[b].load() < 0.08f, "band %d: in %.2f -> out %.2f (mono pushed out of phase)", b + 1, e.inPhase[b].load(), e.outPhase[b].load());
    }

    // 5. mono noise, target 0.75 amount 1 -> somewhere in between (wider than the input)
    {
        pw::Engine e; e.prepare (fs); pw::Params p;
        for (int b = 0; b < 4; ++b) { p.target[b] = 0.75f; p.amount[b] = 1.f; }
        std::vector<float> L (N), R;
        for (int i = 0; i < N; ++i) L[i] = nd (rng);
        R = L; run (e, L, R, p);
        for (int b = 0; b < 4; ++b)
            CHECK (e.outPhase[b].load() > 0.3f && e.outPhase[b].load() < 0.8f, "band %d: mono -> %.2f at target 0.75", b + 1, e.outPhase[b].load());
    }

    // 6. anti-phase noise, target 0.5 -> still anti-phase (R == -L) and same level
    {
        pw::Engine e; e.prepare (fs); pw::Params p; p.target[0] = 0.5f; p.amount[0] = 1.f;
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; ++i) { L[i] = nd (rng); R[i] = -L[i]; }
        double pin = 0; for (int i = 4800; i < N; ++i) pin += L[i] * L[i];
        run (e, L, R, p);
        double pout = 0, asym = 0; for (int i = 4800; i < N; ++i) { pout += L[i] * L[i]; asym += (L[i] + R[i]) * (L[i] + R[i]); }
        CHECK (asym / pout < 1e-9 && std::abs (10 * std::log10 (pout / pin)) < 0.05, "anti-phase input stays anti-phase at slider 0.5 (asym %.1e, level %.3f dB)", asym / pout, 10 * std::log10 (pout / pin));
    }

    // 7. solo: only the soloed band is heard; bypass returns the dry signal
    {
        pw::Engine e; e.prepare (fs); pw::Params p; p.solo[3] = true;
        std::vector<float> L (N), R (N);
        for (int i = 0; i < N; ++i) { L[i] = std::sin (2 * M_PI * 100 * i / fs) * 0.5f; R[i] = L[i]; }  // 100 Hz sits in band 1
        run (e, L, R, p);
        double rms = 0; for (int i = N / 2; i < N; ++i) rms += L[i] * L[i];
        CHECK (std::sqrt (rms / (N / 2)) < 0.04, "soloing band 4 attenuates a 100 Hz tone by >20 dB (rms %.4f)", std::sqrt (rms / (N / 2)));
        p.solo[3] = false; p.bypass = true;
        for (int i = 0; i < N; ++i) { L[i] = nd (rng); R[i] = nd (rng); }
        auto L0 = L; run (e, L, R, p);
        double err = 0; for (int i = 4800; i < N; ++i) err += (L[i] - L0[i]) * (L[i] - L0[i]);
        CHECK (err < 1e-9, "bypass = dry signal");
    }

    // 8. pan (all bands): centre is neutral, hard right silences L, -0.5 turns R down 3 dB; one band alone leaves the rest
    {
        auto levels = [&] (int band, float pan, double f, double& lDb, double& rDb)
        {
            pw::Engine e; e.prepare (fs); pw::Params p;
            for (int b = 0; b < 4; ++b) if (band < 0 || b == band) p.pan[b] = pan;     // band -1 = all bands
            std::vector<float> L (N), R;
            for (int i = 0; i < N; ++i) L[i] = 0.5f * (float) std::sin (2 * M_PI * f * i / fs);
            R = L; run (e, L, R, p);
            double sl = 0, sr = 0; for (int i = N / 2; i < N; ++i) { sl += L[i] * L[i]; sr += R[i] * R[i]; }
            lDb = 10 * std::log10 (sl / (N / 2) / 0.125 + 1e-30); rDb = 10 * std::log10 (sr / (N / 2) / 0.125 + 1e-30);
        };
        double l, r;
        levels (-1, 0.f, 500.0, l, r);   CHECK (std::abs (l) < 0.05 && std::abs (r) < 0.05, "pan centre is neutral (L %.3f, R %.3f dB)", l, r);
        levels (-1, 1.f, 500.0, l, r);   CHECK (l < -90.0 && std::abs (r) < 0.05, "all bands hard right: L %.1f dB, R %.3f dB", l, r);
        levels (-1, -1.f, 500.0, l, r);  CHECK (r < -90.0 && std::abs (l) < 0.05, "all bands hard left: L %.3f dB, R %.1f dB", l, r);
        levels (-1, -0.5f, 500.0, l, r); CHECK (std::abs (r + 3.01) < 0.1 && std::abs (l) < 0.05, "all bands pan -0.5: R %.2f dB (expect -3.01)", r);
        levels (1, 1.f, 50.0, l, r);    CHECK (std::abs (l) < 0.1 && std::abs (r) < 0.1, "band 2 pan leaves 50 Hz (band 1) alone: L %.2f, R %.2f dB", l, r);
        levels (1, 1.f, 5000.0, l, r);  CHECK (std::abs (l) < 0.1 && std::abs (r) < 0.1, "band 2 pan leaves 5 kHz (band 4) alone: L %.2f, R %.2f dB", l, r);
    }

    // 8b. pan only affects its own band: pan band 4 hard right, a 500 Hz tone (band 2/3) stays centred
    {
        pw::Engine e; e.prepare (fs); pw::Params p; p.pan[3] = 1.f;
        std::vector<float> L (N), R;
        for (int i = 0; i < N; ++i) L[i] = 0.5f * (float) std::sin (2 * M_PI * 500.0 * i / fs);
        R = L; run (e, L, R, p);
        double sl = 0, sr = 0; for (int i = N / 2; i < N; ++i) { sl += L[i] * L[i]; sr += R[i] * R[i]; }
        CHECK (std::abs (10 * std::log10 (sl / sr)) < 0.05, "pan on band 4 leaves a 500 Hz tone centred (L/R %.3f dB)", 10 * std::log10 (sl / sr));
        p.pan[3] = 0.f; p.pan[0] = 0.4f; p.bypass = true;                       // bypass ignores pan
        std::vector<float> a (N), c;
        for (int i = 0; i < N; ++i) a[i] = nd (rng);
        c = a; auto a0 = a; run (e, a, c, p);
        double err = 0; for (int i = 4800; i < N; ++i) err += (a[i] - a0[i]) * (a[i] - a0[i]) + (c[i] - a0[i]) * (c[i] - a0[i]);
        CHECK (err < 1e-9, "bypass ignores pan");
    }

    std::printf ("%s (%d failures)\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED", fails);
    return fails ? 1 : 0;
}
