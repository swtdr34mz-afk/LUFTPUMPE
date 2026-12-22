/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (LUFTPUMPE) */
/* LUFTPUMPE: the pump of a sidechain without a sidechain. A curve you draw yourself runs in time with the song (or starts
 * with every MIDI note) and shapes the volume - all of it, or only the low end. */
#include "FxCore.h"
using namespace fx;

enum { PUMP, RATE, SMOOTH, SWING, PHASE, LOWONLY, TRIG, MIX, P1 };
static const char *const kRate[] = {"1/1", "1/2", "1/4", "1/8", "1/16"};
static const char *const kTrig[] = {"SONG", "MIDI"};
/* the curve: sixteen points, evenly spaced, and between them a smooth line that never overshoots (monotone cubic) */
constexpr int kPoints = 16;
float pumpCurve(const float *y, float t)
{
    const float x = clamp(t, 0, 0.999999f) * kPoints; const int k = (int)x; const float u = x - (float)k;
    const auto d = [y](int j) { return j < 0 || j >= kPoints - 1 ? 0.0f : y[j + 1] - y[j]; };
    const auto slope = [&](int j) { const float a = j == 0 ? d(0) : d(j - 1), b = d(j); return a * b <= 0 ? 0.0f : 2 * a * b / (a + b); };
    if (k >= kPoints - 1) return y[kPoints - 1];
    const float y0 = y[k], h = d(k), s0 = slope(k), s1 = slope(k + 1);
    return y0 + u * (s0 + u * (3 * h - 2 * s0 - s1 + u * (s0 + s1 - 2 * h)));
}
static std::vector<PresetValue> curve(std::vector<PresetValue> v, std::initializer_list<float> y) { int k = P1; for (float q : y) v.push_back({k++, q}); return v; }
const Spec &fxSpec()
{
    static const Spec s{
        "LUFTPUMPE", "LUFTPUMPE", "luftpumpe", "VOLUME SHAPER", 0xffff3fb4u, 1, Lay::L4,
        {{"pump", "Pump", 0, 1, 0.7f}, {"rate", "Rate", 0, 4, 2, Unit::Choice, 0, kRate}, {"smooth", "Smooth", 0, 1, 0.3f}, {"swing", "Swing", 0, 1, 0}, {"phase", "Phase", -0.5f, 0.5f, 0},
         {"lowonly", "Low Only", 40, 600, 40, Unit::Hz, 160, nullptr, "OFF"}, {"trigger", "Trigger", 0, 1, 0, Unit::Choice, 0, kTrig}, {"mix", "Mix", 0, 1, 1},
         {"p1", "Curve 1", 0, 1, 0}, {"p2", "Curve 2", 0, 1, 0.07f}, {"p3", "Curve 3", 0, 1, 0.28f}, {"p4", "Curve 4", 0, 1, 0.46f}, {"p5", "Curve 5", 0, 1, 0.6f}, {"p6", "Curve 6", 0, 1, 0.71f}, {"p7", "Curve 7", 0, 1, 0.8f}, {"p8", "Curve 8", 0, 1, 0.87f}, {"p9", "Curve 9", 0, 1, 0.92f}, {"p10", "Curve 10", 0, 1, 0.95f}, {"p11", "Curve 11", 0, 1, 0.97f}, {"p12", "Curve 12", 0, 1, 0.99f}, {"p13", "Curve 13", 0, 1, 1}, {"p14", "Curve 14", 0, 1, 1}, {"p15", "Curve 15", 0, 1, 1}, {"p16", "Curve 16", 0, 1, 1}},
        PUMP, "PUMP", {RATE, SMOOTH, SWING, MIX}, {RATE, SMOOTH, SWING, PHASE, LOWONLY, TRIG, MIX},
        {{"INIT", {}},
         {"BIG ROOM", curve({{PUMP, 1}, {SMOOTH, 0.25f}}, {0, 0, 0.06f, 0.16f, 0.3f, 0.45f, 0.59f, 0.71f, 0.81f, 0.89f, 0.94f, 0.98f, 1, 1, 1, 1})},
         {"ONLY THE BASS DUCKS", curve({{PUMP, 0.9f}, {LOWONLY, 150}, {SMOOTH, 0.3f}}, {0, 0.16f, 0.52f, 0.72f, 0.85f, 0.93f, 0.98f, 1, 1, 1, 1, 1, 1, 1, 1, 1})},
         {"BREATHING IN", curve({{PUMP, 0.8f}, {RATE, 1}, {SMOOTH, 0.7f}}, {1, 0.93f, 0.83f, 0.71f, 0.58f, 0.46f, 0.36f, 0.29f, 0.25f, 0.26f, 0.31f, 0.4f, 0.52f, 0.66f, 0.8f, 0.93f})}}};
    return s;
}
namespace
{
struct Pump : Engine {
    double sr = 48000, free = 1e9; Split sp[2]; Smooth sP, sMix, sLow; float g = 1, g1 = 1, g2 = 1, f = -1;
    void prepare(double r, int) override { sr = r; sP.prepare(sr); sMix.prepare(sr); sLow.prepare(sr, 40); reset(); }
    void reset() override { sP.first = sMix.first = sLow.first = true; g = g1 = g2 = 1; f = -1; free = 1e9; for (auto &s : sp) s.reset(); }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        static const double len[] = {4, 2, 1, 0.5, 0.25}; const double q = len[(int)(p[RATE] + 0.5f)], per = h.beats(sr), sw = 0.5 * p[SWING]; const bool midi = p[TRIG] > 0.5f;
        /* three soft steps after one another, never quicker than some milliseconds: no edge is heard, however steep the curve */
        const float ks = coef(1.6f + 22 * p[SMOOTH] * p[SMOOTH] * (float)std::min(1.0, q), sr); if (p[LOWONLY] != f) { f = p[LOWONLY]; for (auto &s : sp) s.set(std::max(60.0f, f), sr); }
        float gm = 1, in = 0; double t = 0;
        for (int i = 0; i < n; i++) {
            if (midi) { if (i == h.hitAt) free = 0; else free += per; t = std::min(0.9999, free / q); }
            else { const double u = (h.ppq + i * per) / (2 * q) - 0.5 * p[PHASE], a = 2 * (u - std::floor(u)); t = a < 1 + sw ? a / (1 + sw) : (a - 1 - sw) / (1 - sw); }
            const float c = pumpCurve(p + P1, (float)t), want = 1 - sP(p[PUMP]) * (1 - c); g = want + ks * (g - want); g1 = g + ks * (g1 - g); g2 = g1 + ks * (g2 - g1); gm = std::min(gm, g2); in = std::max(in, std::fabs(L[i]));
            const float w = sMix(p[MIX]), lo_ = sLow(f > 41 ? 1.0f : 0.0f); float *io[2] = {L, R};
            for (int k = 0; k < 2; k++) { const float x = io[k][i]; float l, u; sp[k](x, l, u); const float all = x * g2, low = l * g2 + u, y = all + lo_ * (low - all); io[k][i] = w < 1e-5f ? x : x + w * (y - x); }
        }
        m[0] = (float)t; m[1] = g2; m[2] = in; m[3] = (float)h.bpm; m[4] = (float)(h.ppq / q - std::floor(h.ppq / q / 4) * 4);
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Pump>(); }
