#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

// Sonoridad ITU-R BS.1770-4 (mono/estereo): ponderacion K, bloques de 400 ms
// solapados al 75 %, puerta absoluta -70 LUFS y relativa -10 LU. Sin memoria dinamica en tiempo real.
class LoudnessMeter
{
public:
    static constexpr float silence = -100.0f;

    void prepare (double sampleRate)
    {
        // Coeficientes recalculados para cualquier frecuencia de muestreo
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / sampleRate);
            const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf = { (Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
                      2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (juce::MathConstants<double>::pi * f0 / sampleRate);
            const double a0 = 1.0 + K / Q + K * K;
            highpass = { 1.0, -2.0, 1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        stepLength = juce::roundToInt (sampleRate * 0.1);
        reset();
    }

    void reset()
    {
        state = {}; steps.fill (0.0); histCount.fill (0); histEnergy.fill (0.0);
        acc = 0.0; n = 0; index = 0; filled = 0;
        momentary = shortTerm = integrated = silence;
    }

    void push (float left, float right)
    {
        const double l = filter (highpass, state[1], filter (shelf, state[0], left));
        const double r = filter (highpass, state[3], filter (shelf, state[2], right));
        acc += l * l + r * r;
        if (++n >= stepLength) finishStep();
    }

    float momentary = silence, shortTerm = silence, integrated = silence;

private:
    struct Coef { double b0, b1, b2, a1, a2; };
    struct State { double z1 = 0, z2 = 0; };

    static double filter (const Coef& c, State& s, double x)
    {
        const double y = c.b0 * x + s.z1;
        s.z1 = c.b1 * x - c.a1 * y + s.z2;
        s.z2 = c.b2 * x - c.a2 * y;
        return y;
    }
    static float toLufs (double e) { return e > 1.0e-10 ? (float) (-0.691 + 10.0 * std::log10 (e)) : silence; }

    double mean (int count) const
    {
        double s = 0;
        for (int i = 0; i < count; ++i) s += steps[(size_t) ((index - 1 - i + 30) % 30)];
        return s / count;
    }

    void finishStep()
    {
        steps[(size_t) index] = acc / n;
        index = (index + 1) % 30;
        filled = juce::jmin (filled + 1, 30);
        acc = 0; n = 0;

        if (filled >= 4)
        {
            const double e = mean (4);
            momentary = toLufs (e);
            if (momentary > -70.0f) // puerta absoluta
            {
                const auto bin = (size_t) juce::jlimit (0, bins - 1, (int) ((momentary + 70.0f) * 10.0f));
                ++histCount[bin]; histEnergy[bin] += e;
            }
            updateIntegrated();
        }
        if (filled >= 30) shortTerm = toLufs (mean (30));
    }

    void updateIntegrated()
    {
        double sum = 0; long long count = 0;
        for (int i = 0; i < bins; ++i) { sum += histEnergy[(size_t) i]; count += histCount[(size_t) i]; }
        if (count == 0) return;
        const float gate = toLufs (sum / (double) count) - 10.0f;
        const int first = juce::jlimit (0, bins - 1, (int) std::ceil ((gate + 70.0f) * 10.0f));
        sum = 0; count = 0;
        for (int i = first; i < bins; ++i) { sum += histEnergy[(size_t) i]; count += histCount[(size_t) i]; }
        if (count > 0) integrated = toLufs (sum / (double) count);
    }

    static constexpr int bins = 800;
    Coef shelf {}, highpass {};
    std::array<State, 4> state {};
    std::array<double, 30> steps {};
    std::array<long long, bins> histCount {};
    std::array<double, bins> histEnergy {};
    double acc = 0;
    int n = 0, index = 0, filled = 0, stepLength = 4800;
};
