#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include "../Analyzers/SpectrumAnalyzer.h"

struct ViewState
{
    StudioMasterProcessor& p;
    SpectrumAnalyzer spectrum;
    std::array<juce::Point<float>, 1024> scope {};
    std::array<float, 300> timeline;
    int scopePos = 0;
    bool english = false, midSide = false, lowZoom = false;
    int mode = 2; // 0 minimal, 1 estandar, 2 precision

    explicit ViewState (StudioMasterProcessor& pr) : p (pr) { timeline.fill (-100.0f); }
    juce::String tr (const char* es, const char* en) const { return juce::String::fromUTF8 (english ? en : es); }
    juce::String num (float v, const char* unit = "") const
    {
        return (v <= -90.0f ? juce::String ("--") : juce::String (v, mode == 2 ? 2 : 1)) + unit;
    }
};

struct Section : juce::Component
{
    ViewState& s;
    explicit Section (ViewState& v) : s (v) { setInterceptsMouseClicks (false, false); }
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (1); }
};

struct LevelSection : Section
{
    using Section::Section;
    void paint (juce::Graphics& g) override
    {
        using namespace theme;
        const auto& m = s.p.analyzer.out;
        auto r = box (g, area(), s.tr ("NIVELES", "LEVELS"));
        const float limit = s.p.presets.get ("tplimit");
        auto readout = [&] (const juce::String& label, const juce::String& value, juce::Colour c)
        {
            text (g, label, r.removeFromTop (18), 11, grey);
            text (g, value, r.removeFromTop (28), 22, c, juce::Justification::centredLeft, true);
        };
        readout ("TRUE PEAK MAX", s.num (m.truePeakMax, " dBTP"), m.truePeakMax > limit ? red : white);
        readout ("PEAK MAX", s.num (m.peakMax, " dBFS"), white);
        readout ("CLIPS", juce::String (m.clips.load()), m.clips > 0 ? red : teal);
        text (g, s.tr ("LÍMITE TP", "TP LIMIT"), r.removeFromTop (18), 11, grey);
        r.removeFromTop (40); // control
        auto meters = r.withTrimmedBottom (18);
        const float levels[] { m.levelL, m.levelR };
        for (int ch = 0; ch < 2; ++ch)
        {
            auto bar = juce::Rectangle<float> (meters.getX() + 30 + ch * 70.0f, meters.getY(), 44, meters.getHeight());
            const int segs = 40;
            for (int i = 0; i < segs; ++i)
            {
                const float db = -60.0f + 60.0f * (i + 1) / segs;
                const auto c = db > -3 ? red : db > -9 ? amber : teal;
                g.setColour (levels[ch] >= db - 1.5f ? c : c.withAlpha (0.12f));
                g.fillRect (bar.getX(), bar.getBottom() - (i + 1) * bar.getHeight() / segs, bar.getWidth(), bar.getHeight() / segs - 2);
            }
            text (g, ch == 0 ? "L" : "R", { bar.getX(), bar.getBottom() + 2, bar.getWidth(), 16 }, 12, white, juce::Justification::centred, true);
        }
    }
};

struct LoudnessSection : Section
{
    using Section::Section;
    void paint (juce::Graphics& g) override
    {
        using namespace theme;
        const auto& m = s.p.analyzer.out;
        auto r = box (g, area(), s.tr ("SONORIDAD Y DINÁMICA", "LOUDNESS & DYNAMICS"));
        const float target = s.p.presets.get ("target"), tol = s.p.presets.get ("tolerance"), st = m.shortTerm;

        auto dial = r.removeFromTop (190);
        const auto c = juce::Point<float> (dial.getCentreX(), dial.getY() + 105);
        auto angle = [] (float lufs) { return juce::jmap (juce::jlimit (-36.0f, 0.0f, lufs), -36.0f, 0.0f, -2.4f, 2.4f); };
        auto arc = [&] (float a, float b, juce::Colour col, float w)
        {
            juce::Path path; path.addCentredArc (c.x, c.y, 88, 88, 0, a, b, true);
            g.setColour (col); g.strokePath (path, juce::PathStrokeType (w));
        };
        const bool ok = std::abs (st - target) <= tol;
        arc (-2.4f, 2.4f, line, 12);
        if (st > -90) arc (-2.4f, angle (st), ok ? teal : st > target ? red : amber, 12);
        arc (angle (target - tol), angle (target + tol), white, 3);
        text (g, s.num (st), { c.x - 80, c.y - 30, 160, 44 }, 38, white, juce::Justification::centred, true);
        text (g, "LUFS SHORT TERM", { c.x - 80, c.y + 14, 160, 16 }, 11, grey, juce::Justification::centred);
        const auto verdict = st <= -90 ? s.tr ("SIN SEÑAL", "NO SIGNAL") : ok ? s.tr ("EN META", "ON TARGET")
                             : st > target ? s.tr ("▲ ALTO", "▲ HIGH") : s.tr ("▼ BAJO", "▼ LOW");
        text (g, verdict, { c.x - 80, c.y + 58, 160, 18 }, 14, ok ? teal : amber, juce::Justification::centred, true);

        auto row = r.removeFromTop (48);
        const juce::String labels[] { "INTEGRATED", s.tr ("MOMENTÁNEO", "MOMENTARY"), "PSR" };
        const juce::String values[] { s.num (m.integrated), s.num (m.momentary), juce::String (m.psr.load(), 1) + " dB" };
        for (int i = 0; i < 3; ++i)
        {
            auto cell = row.removeFromLeft (row.getWidth() / (float) (3 - i));
            text (g, labels[i], cell.removeFromTop (18), 11, grey, juce::Justification::centred);
            text (g, values[i], cell, 21, white, juce::Justification::centred, true);
        }
        r.removeFromTop (6);
        auto names = r.removeFromTop (16);
        text (g, s.tr ("META (LUFS)", "TARGET (LUFS)"), names.removeFromLeft (names.getWidth() / 2), 11, grey);
        text (g, s.tr ("TOLERANCIA (LU)", "TOLERANCE (LU)"), names, 11, grey);
        r.removeFromTop (36); // controles

        if (s.mode == 2)
        {
            auto graph = r.removeFromTop (74).reduced (0, 6);
            g.setColour (line); g.drawRect (graph);
            auto y = [&] (float v) { return juce::jmap (juce::jlimit (-36.0f, 0.0f, v), -36.0f, 0.0f, graph.getBottom(), graph.getY()); };
            g.setColour (white.withAlpha (0.35f)); g.drawHorizontalLine ((int) y (target), graph.getX(), graph.getRight());
            g.setColour (teal);
            for (size_t i = 0; i < s.timeline.size(); ++i)
                if (s.timeline[i] > -90)
                    g.fillRect (graph.getX() + graph.getWidth() * (float) i / s.timeline.size(), y (s.timeline[i]), 1.5f, 2.0f);
            text (g, s.tr ("Short term, último minuto", "Short term, last minute"), graph.reduced (4).removeFromTop (12), 10, grey);
        }

        auto warn = area().reduced (14).removeFromBottom (134).withTrimmedBottom (36);
        text (g, s.tr ("AVISOS", "ALERTS") + "  " + juce::String (juce::BigInteger (s.p.active).countNumberOfSetBits()),
              warn.removeFromTop (18), 13, white, juce::Justification::centredLeft, true);
        for (int i = 0; i < 6; ++i)
            if (s.p.active & (1 << i))
                text (g, warningName (s, i), warn.removeFromTop (13), 12, amber);
    }

    static juce::String warningName (const ViewState& v, int type)
    {
        switch (type)
        {
            case 0: return v.tr ("True Peak sobre el límite", "True Peak above limit");
            case 1: return v.tr ("Clipping detectado", "Clipping detected");
            case 2: return v.tr ("Sonoridad fuera de la meta", "Loudness off target");
            case 3: return v.tr ("Correlación negativa (fase)", "Negative correlation (phase)");
            case 4: return v.tr ("Desbalance L/R > 1.5 dB", "L/R imbalance > 1.5 dB");
            default: return v.tr ("Exceso de graves", "Excess low end");
        }
    }
};

struct SpectrumSection : Section
{
    using Section::Section;
    void paint (juce::Graphics& g) override
    {
        using namespace theme;
        auto r = box (g, area(), s.tr ("ESPECTRO", "SPECTRUM") + (s.midSide ? "  M / S" : "  L / R"));
        r.removeFromTop (18);
        auto scale = r.removeFromRight (30);
        auto freqs = r.removeFromBottom (18);
        const float fMin = 20, fMax = s.lowZoom ? 250.0f : 20000.0f;
        auto y = [&] (float db) { return juce::jmap (juce::jlimit (-90.0f, 0.0f, db), -90.0f, 0.0f, r.getBottom(), r.getY()); };
        auto x = [&] (float f) { return r.getX() + r.getWidth() * std::log (f / fMin) / std::log (fMax / fMin); };
        for (int db = 0; db >= -90; db -= 15)
        {
            g.setColour (line); g.drawHorizontalLine ((int) y ((float) db), r.getX(), r.getRight());
            text (g, juce::String (db), { scale.getX() + 4, y ((float) db) - 6, 28, 12 }, 10, grey);
        }
        for (float f : { 20.f, 40.f, 60.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
            if (f <= fMax)
                text (g, f >= 1000 ? juce::String ((int) f / 1000) + "k" : juce::String ((int) f),
                      { juce::jlimit (r.getX(), r.getRight() - 30, x (f) - 15), freqs.getY() + 2, 30, 14 }, 10, grey, juce::Justification::centred);

        const int bars = s.mode == 2 ? 48 : 31;
        const float w = r.getWidth() / bars;
        for (int i = 0; i < bars; ++i)
        {
            const float f = fMin * std::pow (fMax / fMin, (i + 0.5f) / bars);
            const auto col = (f < 120 || f >= 7500) ? red : teal;
            const float left = r.getX() + i * w + 1, half = (w - 3) / 2;
            g.setColour (col); g.fillRect (left, y (s.spectrum.barsA[(size_t) i]), half, r.getBottom() - y (s.spectrum.barsA[(size_t) i]));
            g.setColour (col.withAlpha (0.5f)); g.fillRect (left + half + 1, y (s.spectrum.barsB[(size_t) i]), half, r.getBottom() - y (s.spectrum.barsB[(size_t) i]));
        }
        // Referencia: energia por banda repartida entre las barras de esa banda (orientativa)
        const char* ids[] { "refLow", "refMid", "refHigh", "refAir" };
        const float edges[] { 20, 120, 2000, 7500, 20000 };
        for (int b = 0; b < 4; ++b)
        {
            const float lo = edges[b], hi = juce::jmin (edges[b + 1], fMax);
            if (lo >= fMax) break;
            const float count = juce::jmax (1.0f, bars * std::log (edges[b + 1] / lo) / std::log (fMax / fMin));
            const float peak = juce::jmax (s.spectrum.bandShare[(size_t) b], -100.0f);
            if (peak <= -90) continue;
            float total = -100;
            for (int i = 0; i < bars; ++i) total = juce::jmax (total, s.spectrum.barsA[(size_t) i]);
            const float level = total + s.p.presets.get (ids[b]) - 10 * std::log10 (count) + 6;
            g.setColour (white.withAlpha (0.8f)); g.drawLine (x (lo), y (level), x (hi), y (level), 1.5f);
        }
    }
};

struct StereoSection : Section
{
    using Section::Section;
    void paint (juce::Graphics& g) override
    {
        using namespace theme;
        const auto& m = s.p.analyzer.out;
        auto r = box (g, area(), s.tr ("CAMPO ESTÉREO", "STEREO FIELD"));
        auto scope = r.removeFromLeft (r.getHeight() * 0.8f);
        const auto c = scope.getCentre();
        const float rad = scope.getWidth() * 0.47f;
        g.setColour (line);
        g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1);
        g.drawLine (c.x - rad * 0.7f, c.y - rad * 0.7f, c.x + rad * 0.7f, c.y + rad * 0.7f);
        g.drawLine (c.x - rad * 0.7f, c.y + rad * 0.7f, c.x + rad * 0.7f, c.y - rad * 0.7f);
        g.setColour (teal.withAlpha (0.6f));
        for (auto p : s.scope)
        {
            auto v = juce::Point<float> ((p.y - p.x) * 0.707f, -(p.x + p.y) * 0.707f);
            const float len = v.getDistanceFromOrigin();
            if (len > 1) v /= len;
            if (len > 0.0001f) g.fillRect (c.x + v.x * rad, c.y + v.y * rad, 1.5f, 1.5f);
        }
        r.removeFromLeft (14);
        auto item = [&] (const juce::String& label, const juce::String& value, float pos, bool fromCentre, juce::Colour col)
        {
            auto head = r.removeFromTop (20);
            text (g, label, head, 11, grey);
            text (g, value, head, 16, white, juce::Justification::centredRight, true);
            auto bar = r.removeFromTop (8);
            g.setColour (line); g.fillRect (bar);
            const float px = bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, pos);
            const float from = fromCentre ? bar.getCentreX() : bar.getX();
            g.setColour (col); g.fillRect (juce::jmin (from, px), bar.getY(), std::abs (px - from) + 2, bar.getHeight());
            r.removeFromTop (22);
        };
        r.removeFromTop (12);
        item (s.tr ("ANCHURA", "WIDTH"), juce::String (juce::roundToInt (m.width.load())) + " %", m.width / 200.0f, false, teal);
        item ("BALANCE L/R", juce::String (m.balance.load(), 1) + " dB", 0.5f + m.balance / 24.0f, true, teal);
        item (s.tr ("CORRELACIÓN", "CORRELATION"), juce::String (m.correlation.load(), 2),
              0.5f + m.correlation / 2.0f, true, m.correlation < 0 ? red : teal);
    }
};

struct TonalSection : Section
{
    using Section::Section;
    void paint (juce::Graphics& g) override
    {
        using namespace theme;
        auto r = box (g, area(), s.tr ("BALANCE TONAL (vs referencia)", "TONAL BALANCE (vs reference)"));
        r.removeFromBottom (36); // boton
        const juce::String names[] { s.tr ("GRAVES", "LOW"), s.tr ("MEDIOS", "MID"), s.tr ("M. ALTOS", "HIGH MID"), s.tr ("BRILLO", "AIR") };
        const char* ranges[] { "20-120 Hz", "120-2k", "2k-7.5k", "7.5k-20k" };
        const char* ids[] { "refLow", "refMid", "refHigh", "refAir" };
        const float h = r.getHeight() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto row = r.removeFromTop (h);
            auto label = row.removeFromLeft (76);
            text (g, names[i], label.removeFromTop (h * 0.55f), 12, white, juce::Justification::bottomLeft, true);
            text (g, ranges[i], label, 10, grey, juce::Justification::topLeft);
            const float share = s.spectrum.bandShare[(size_t) i];
            const float diff = share > -90 ? share - s.p.presets.get (ids[i]) : 0.0f;
            text (g, share > -90 ? juce::String (diff, s.mode == 2 ? 2 : 1) + " dB" : juce::String ("--"),
                  row.removeFromRight (64), 13, white, juce::Justification::centredRight);
            auto bar = row.reduced (6, h * 0.34f);
            g.setColour (line); g.fillRect (bar);
            const float px = bar.getCentreX() + juce::jlimit (-1.0f, 1.0f, diff / 12.0f) * bar.getWidth() / 2;
            g.setColour (std::abs (diff) > 4 ? red : teal);
            g.fillRect (juce::jmin (px, bar.getCentreX()), bar.getY(), std::abs (px - bar.getCentreX()), bar.getHeight());
            g.setColour (white); g.fillRect (bar.getCentreX(), bar.getY() - 3, 1.0f, bar.getHeight() + 6);
        }
    }
};
