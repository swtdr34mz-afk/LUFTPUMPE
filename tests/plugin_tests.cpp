#include "fxtest.h"
static double clicks(const Buf &b, size_t from = 4800) { fx::Biquad h1, h2; h1.hp(6000, 0.7, 48000); h2.hp(6000, 0.7, 48000); double m = 0; for (size_t i = 0; i < b.size(); i++) { const float y = h2(h1(b[i])); if (i > from) m = std::max(m, (double)std::fabs(y)); } return m; }
enum { PUMP, RATE, SMOOTH, SWING, PHASE, LOWONLY, TRIG, MIX, P1 };
void pluginTests()
{
    auto v = values(); v[PUMP] = 1; v[SMOOTH] = 0; auto o = run(v, sine(48000, 3, 440, -6), 48000);      /* 120 bpm: a beat is 24000 samples */
    const double a = rms(o.L, 48000 + 300, 48000 + 1000), b = rms(o.L, 48000 + 18000, 48000 + 23000); std::printf("  on the beat %.0f dB, before the next %.1f dB, clicks %.4f\n", a, b, clicks(o.L)); CHECK(a < -26 && b > -9.5, "does not pump on the beat"); CHECK(clicks(o.L) < 0.02, "clicks");
    v[LOWONLY] = 200; o = run(v, sine(48000, 3, 3000, -6), 48000); CHECK(rms(o.L, 48000 + 300, 48000 + 1000) > -9.5, "LOW ONLY pumps the highs"); o = run(v, sine(48000, 3, 50, -6), 48000); CHECK(rms(o.L, 48000 + 300, 48000 + 1000) < -20, "LOW ONLY does not pump the lows");
    v[LOWONLY] = 40; v[TRIG] = 1; auto e = fxMakeEngine(); e->prepare(48000, 256); auto t = sine(48000, 2, 440, -6); fx::Host h; for (size_t i = 0; i + 256 <= t.L.size(); i += 256) { h.hitAt = i / 256 == 200 ? 100 : -1; e->process(t.L.data() + i, t.R.data() + i, 256, v.data(), h); } CHECK(rms(t.L, 40000, 51000) > -9.5 && rms(t.L, 51300 + 300, 51300 + 1000) < -20 && rms(t.L, 80000) > -9.5, "MIDI trigger");
}
