/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (LUFTPUMPE) */
/* The curve that shapes the volume, four times in a row as it runs; its points can be dragged. Behind it the sound that is left. */
#include "FxCanvas.h"
#include "FxProcessor.h"
using juce::Colour;
float pumpCurve(const float *y, float t);        /* the same line the sound follows (Plugin.cpp), sixteen points */
static constexpr int N = 16;

namespace
{
struct Pic : FxDisplay {
    float p[N] = {}, pump = 0, hist[160] = {}, pos = 0, pg = 1, in = 0, shown = -1, A = 300, bpm = 120; int still = 0, drag = -1, rate = 2, hp = 0; bool midi = false, playing = false; float hover = 0;
    bool advance(const fx::View &v) override
    {
        float s = 0; for (int i = 0; i < N; i++) { p[i] += (v.value(8 + i) - p[i]) * 0.5f; s += p[i] * (float)(i + 3); } pump += (v.value(0) - pump) * 0.35f; rate = (int)(v.value(1) + 0.5f); midi = v.value(6) > 0.5f; if (v.meter(3) > 1) bpm = v.meter(3);
        const float now = midi ? v.meter(0) : v.meter(4); playing = v.meter(2) > 0.0005f; pos = now; const int k = juce::jlimit(0, 159, (int)(now / (midi ? 1.0f : 4.0f) * 160)); const float w = v.meter(2) * v.meter(1); if (k != hp) { for (int i = 0; i < 160 && hp != k; i++) { hp = (hp + 1) % 160; hist[hp] = w; } } else hist[k] = juce::jmax(hist[k], w); hover *= 0.95f;
        s += pump * 20 + now * 9 + (float)rate + (midi ? 50.0f : 0.0f) + w * 10 + (drag >= 0 ? 3.0f : 0.0f) + bpm; still = std::abs(s - shown) < 0.003f ? still + 1 : 0; shown = s; return still < 3;
    }
    float level(float t) const { return 1 - pump * (1 - pumpCurve(p, t)); }
    static constexpr float X0 = 8, Y0 = 20, Y1 = 82;
    void mouse(const juce::MouseEvent &e, float x, float y, int what) override
    {
        const float w = (A - 2 * X0) / (midi ? 1.0f : 4.0f);
        if (e.mods.isPopupMenu()) {   /* the point's menu: MIDI learn and the host's, as on a knob */
            const int k = (int)(std::fmod(juce::jmax(0.0f, x - X0), w) / w * N + 0.5f) % N;
            if (auto *c = e.eventComponent; what == 0 && c != nullptr)
                if (auto *ed = c->findParentComponentOfClass<juce::AudioProcessorEditor>())
                    if (auto *proc = dynamic_cast<FxProcessor *>(ed->getAudioProcessor())) swtd::MidiLearn::showMenuFor(*c, proc->param(8 + k));
            return;
        }
        if (what == 0) { const float t = std::fmod(juce::jmax(0.0f, x - X0), w) / w; drag = (int)(t * N + 0.5f) % N; edit(8 + drag, val(y), 0); edit(8 + drag, val(y), 1); }
        else if (drag >= 0) { edit(8 + drag, val(y), what); if (what == 2) drag = -1; }
    }
    float val(float y) const { return juce::jlimit(0.0f, 1.0f, 1 - (1 - (Y1 - y) / (Y1 - Y0)) / juce::jmax(0.05f, pump)); }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        const int n = midi ? 1 : 4;
        layer([&](fx::Canvas &c) { A = c.A; c.g.setGradientFill({c.a.withMultipliedBrightness(0.09f), 0, 0, c.a.withMultipliedBrightness(0.03f), 0, 100, false}); c.g.fillAll(); const float x1 = A - X0; for (int i = 0; i <= 16; i++) { const float x = X0 + (x1 - X0) * (float)i / 16; c.line(x, Y0, x, Y1, 0.22f, c.a.withAlpha(i % 4 ? 0.22f : 0.55f)); } for (int i = 0; i < 5; i++) c.line(X0, Y0 + (Y1 - Y0) * (float)i / 4, x1, Y0 + (Y1 - Y0) * (float)i / 4, 0.2f, c.a.withAlpha(0.2f)); }, 0);
        layer([&](fx::Canvas &c) { const float w = (A - 2 * X0) / 160; for (int i = 0; i < 160; i++) { const float h = 29 * juce::jmin(1.0f, hist[i] * 1.3f); c.rect(X0 + w * (float)i, 51 - h, w * 0.55f, 2 * h, c.a.withAlpha(0.42f)); } }, 0.25f);
        const auto curve = [&]() { juce::Path q; for (int i = 0; i <= 400; i++) { const float t = (float)i / 400 * (float)n, u = i == 400 ? 0.99999f : t - std::floor(t), x = X0 + (A - 2 * X0) * (float)i / 400, y = Y1 - (Y1 - Y0) * level(u); i ? q.lineTo(x, y) : q.startNewSubPath(x, y); } return q; };
        layer([&](fx::Canvas &c) { auto q = curve(); q.lineTo(A - X0, Y1); q.lineTo(X0, Y1); q.closeSubPath(); c.g.setGradientFill({c.a.withAlpha(0.30f), 0, Y0, c.a.withAlpha(0.0f), 0, Y1, false}); c.g.fillPath(q); }, 0);
        layer([&](fx::Canvas &c) { c.stroke(curve(), 1.3f, c.hi); }, 1.0f);
        layer([&](fx::Canvas &c) { for (int k = 0; k < n; k++) for (int i = 0; i < N; i++) { const float u = (float)i / N, x = X0 + (A - 2 * X0) * ((float)k + u) / (float)n, y = Y1 - (Y1 - Y0) * level(u), r = drag == i ? 2.5f : midi ? 1.7f : 1.15f; c.dot(x, y, r + 0.55f, juce::Colours::white); c.dot(x, y, r - 0.1f, drag == i ? c.a : Colour(0xff0a0408)); } }, 0.4f);
        layer([&](fx::Canvas &c) { if (playing) { const float x = X0 + (A - 2 * X0) * juce::jlimit(0.0f, 1.0f, pos / (float)n); c.line(x, Y0 - 3, x, Y1 + 3, 0.7f, juce::Colours::white.withAlpha(0.9f)); } }, 0.8f);
        layer([&](fx::Canvas &c) { const char *r[] = {"1/1", "1/2", "1/4", "1/8", "1/16"}; c.text(juce::String(r[rate]) + (midi ? "   MIDI" : "   " + juce::String(juce::roundToInt(bpm)) + " BPM"), X0, 13.5f, 7.6f, c.hi); c.text("DRAG THE POINTS", A - 17, 13.5f, 6.2f, c.a, 1); for (int k = 0; k < n; k++) c.text(juce::String(k + 1), X0 + (A - 2 * X0) * (float)k / (float)n + (k == 0 ? 6.0f : 1.0f), 93, 7.0f, c.a); }, 0.4f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
