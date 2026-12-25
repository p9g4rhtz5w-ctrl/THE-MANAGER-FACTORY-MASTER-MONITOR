#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <cmath>

// Pico real por interpolacion 4x (FIR sinc con ventana Kaiser, 24 coeficientes por fase).
class TruePeak
{
public:
    TruePeak()
    {
        for (int p = 0; p < phases; ++p)
        {
            double sum = 0;
            for (int i = 0; i < taps; ++i)
            {
                const double t = i - (taps / 2 - 1) - p / (double) phases;
                const double x = juce::MathConstants<double>::pi * t;
                const double w = bessel (8.0 * std::sqrt (juce::jmax (0.0, 1.0 - std::pow (t / (taps / 2), 2.0)))) / bessel (8.0);
                const double v = (std::abs (t) < 1.0e-9 ? 1.0 : std::sin (x) / x) * w;
                fir[(size_t) p][(size_t) i] = (float) v; sum += v;
            }
            for (auto& v : fir[(size_t) p]) v = (float) (v / sum);
        }
    }
    void reset() { hist.fill (0.0f); pos = 0; }

    float push (float x)
    {
        hist[(size_t) pos] = hist[(size_t) (pos + taps)] = x;
        pos = (pos + 1) % taps;
        float peak = std::abs (x);
        for (auto& phase : fir)
        {
            float y = 0;
            for (int i = 0; i < taps; ++i) y += phase[(size_t) i] * hist[(size_t) (pos + i)];
            peak = juce::jmax (peak, std::abs (y));
        }
        return peak;
    }
private:
    static double bessel (double x)
    {
        double s = 1, t = 1;
        for (int k = 1; k < 32; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; }
        return s;
    }
    static constexpr int phases = 4, taps = 24;
    std::array<std::array<float, taps>, phases> fir {};
    std::array<float, taps * 2> hist {};
    int pos = 0;
};
