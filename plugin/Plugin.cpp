/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (LUFTPUMPE) */
/* LUFTPUMPE: the pump of a sidechain without a sidechain. A curve you draw yourself runs in time with the song (or starts
 * with every MIDI note) and shapes the volume - all of it, or only the low end. */
#include "FxCore.h"
using namespace fx;

enum { PUMP, RATE, SMOOTH, SWING, PHASE, LOWONLY, TRIG, MIX, P1 };
static const char *const kRate[] = {"1/1", "1/2", "1/4", "1/8", "1/16"};
static const char *const kTrig[] = {"SONG", "MIDI"};
/* the curve's points stand at fixed times, close together where it matters */
extern const float kAt[8]; const float kAt[8] = {0, 0.05f, 0.13f, 0.24f, 0.38f, 0.55f, 0.75f, 0.94f};
#define CURVE(a, b, c, d, e, f, g, h) {P1, a}, {P1 + 1, b}, {P1 + 2, c}, {P1 + 3, d}, {P1 + 4, e}, {P1 + 5, f}, {P1 + 6, g}, {P1 + 7, h}
const Spec &fxSpec()
{
    static const Spec s{
        "LUFTPUMPE", "LUFTPUMPE", "luftpumpe", "VOLUME SHAPER", 0xffff3fb4u, 1, Lay::L4,
        {{"pump", "Pump", 0, 1, 0.7f}, {"rate", "Rate", 0, 4, 2, Unit::Choice, 0, kRate}, {"smooth", "Smooth", 0, 1, 0.3f}, {"swing", "Swing", 0, 1, 0}, {"phase", "Phase", -0.5f, 0.5f, 0},
         {"lowonly", "Low Only", 40, 600, 40, Unit::Hz, 160, nullptr, "OFF"}, {"trigger", "Trigger", 0, 1, 0, Unit::Choice, 0, kTrig}, {"mix", "Mix", 0, 1, 1},
         {"p1", "Curve 1", 0, 1, 0}, {"p2", "Curve 2", 0, 1, 0.05f}, {"p3", "Curve 3", 0, 1, 0.30f}, {"p4", "Curve 4", 0, 1, 0.58f}, {"p5", "Curve 5", 0, 1, 0.80f}, {"p6", "Curve 6", 0, 1, 0.95f}, {"p7", "Curve 7", 0, 1, 1}, {"p8", "Curve 8", 0, 1, 1}},
        PUMP, "PUMP", {RATE, SMOOTH, SWING, MIX}, {RATE, SMOOTH, SWING, PHASE, LOWONLY, TRIG, MIX},
        {{"INIT", {}},
         {"BIG ROOM", {{PUMP, 1}, {SMOOTH, 0.2f}, CURVE(0, 0, 0.1f, 0.35f, 0.65f, 0.9f, 1, 1)}},
         {"ONLY THE BASS DUCKS", {{PUMP, 0.9f}, {LOWONLY, 150}, {SMOOTH, 0.25f}, CURVE(0, 0.1f, 0.55f, 0.85f, 1, 1, 1, 1)}},
         {"BREATHING IN", {{PUMP, 0.8f}, {RATE, 1}, {SMOOTH, 0.7f}, CURVE(1, 0.9f, 0.7f, 0.45f, 0.25f, 0.3f, 0.6f, 0.95f)}}}};
    return s;
}
namespace
{
struct Pump : Engine {
    double sr = 48000, free = 1e9; Split sp[2]; Smooth sP, sMix, sLow; float g = 1, g2 = 1, f = -1;
    void prepare(double r, int) override { sr = r; sP.prepare(sr); sMix.prepare(sr); sLow.prepare(sr, 40); reset(); }
    void reset() override { sP.first = sMix.first = sLow.first = true; g = g2 = 1; f = -1; free = 1e9; for (auto &s : sp) s.reset(); }
    static float curve(const float *p, float t)
    {
        for (int k = 0; k < 8; k++) { const float a = kAt[k], b = k < 7 ? kAt[k + 1] : 1.0f; if (t < b || k == 7) { const float u = clamp((t - a) / (b - a), 0, 1), y0 = p[P1 + k], y1 = k < 7 ? p[P1 + k + 1] : p[P1 + 7]; return y0 + (y1 - y0) * u; } }
        return 1;
    }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        static const double len[] = {4, 2, 1, 0.5, 0.25}; const double q = len[(int)(p[RATE] + 0.5f)], per = h.bpm / (60 * sr), sw = 0.5 * p[SWING]; const bool midi = p[TRIG] > 0.5f;
        /* never quicker than about a millisecond: no clicks, however steep the curve */
        const float ks = coef(0.6f + 28 * p[SMOOTH] * p[SMOOTH] * (float)std::min(1.0, q), sr); if (p[LOWONLY] != f) { f = p[LOWONLY]; for (auto &s : sp) s.set(std::max(60.0f, f), sr); }
        float gm = 1, in = 0; double t = 0;
        for (int i = 0; i < n; i++) {
            if (midi) { if (i == h.hitAt) free = 0; else free += per; t = std::min(0.9999, free / q); }
            else { const double u = (h.ppq + i * per) / (2 * q) - 0.5 * p[PHASE], a = 2 * (u - std::floor(u)); t = a < 1 + sw ? a / (1 + sw) : (a - 1 - sw) / (1 - sw); }
            const float c = curve(p, (float)t), want = 1 - sP(p[PUMP]) * (1 - c); g = want + ks * (g - want); g2 = g + ks * (g2 - g); gm = std::min(gm, g2); in = std::max(in, std::fabs(L[i]));
            const float w = sMix(p[MIX]), lo_ = sLow(f > 41 ? 1.0f : 0.0f); float *io[2] = {L, R};
            for (int k = 0; k < 2; k++) { const float x = io[k][i]; float l, u; sp[k](x, l, u); const float all = x * g2, low = l * g2 + u, y = all + lo_ * (low - all); io[k][i] = w < 1e-5f ? x : x + w * (y - x); }
        }
        m[0] = (float)t; m[1] = g2; m[2] = in; m[3] = (float)h.bpm; m[4] = (float)(h.ppq / q - std::floor(h.ppq / q / 4) * 4);
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Pump>(); }
