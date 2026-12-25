#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

// FFT de 8192 puntos (hilo de interfaz). Canal A/B = L/R o M/S. Tambien da energia por 4 bandas.
class SpectrumAnalyzer
{
public:
    static constexpr int order = 13, size = 1 << order, maxBars = 48;
    std::array<float, maxBars> barsA {}, barsB {};
    std::array<float, 4> bandShare { -100, -100, -100, -100 };

    SpectrumAnalyzer() { barsA.fill (-90); barsB.fill (-90); }
    void push (float l, float r) { ringL[(size_t) pos] = l; ringR[(size_t) pos] = r; pos = (pos + 1) % size; }
    void clear() { ringL.fill (0); ringR.fill (0); barsA.fill (-90); barsB.fill (-90); bandShare.fill (-100); }

    void update (double sampleRate, bool midSide, int bars, float fMin, float fMax)
    {
        std::array<double, 4> band {};
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < size; ++i)
            {
                const auto j = (size_t) ((pos + i) % size);
                const float l = ringL[j], r = ringR[j];
                data[(size_t) i] = midSide ? 0.5f * (ch == 0 ? l + r : l - r) : (ch == 0 ? l : r);
            }
            std::fill (data.begin() + size, data.end(), 0.0f);
            window.multiplyWithWindowingTable (data.data(), size);
            fft.performFrequencyOnlyForwardTransform (data.data(), true);

            const double hz = sampleRate / size;
            for (int k = 1; k < size / 2; ++k)
            {
                const double f = k * hz, p = (double) data[(size_t) k] * data[(size_t) k];
                if (f >= 20 && f < 20000) band[(size_t) (f < 120 ? 0 : f < 2000 ? 1 : f < 7500 ? 2 : 3)] += p;
            }
            auto& dest = ch == 0 ? barsA : barsB;
            for (int b = 0; b < bars; ++b)
            {
                const double lo = fMin * std::pow (fMax / fMin, b / (double) bars);
                const double hi = fMin * std::pow (fMax / fMin, (b + 1) / (double) bars);
                const int k0 = juce::jlimit (1, size / 2 - 1, (int) std::round (lo / hz));
                const int k1 = juce::jlimit (k0, size / 2 - 1, (int) std::round (hi / hz));
                float m = 0;
                for (int k = k0; k <= k1; ++k) m = juce::jmax (m, data[(size_t) k]);
                const float db = juce::Decibels::gainToDecibels (m * 4.0f / size, -90.0f);
                dest[(size_t) b] = db > dest[(size_t) b] ? db : juce::jmax (db, dest[(size_t) b] - 1.8f);
            }
        }
        const double total = band[0] + band[1] + band[2] + band[3];
        for (size_t i = 0; i < 4; ++i)
            bandShare[i] = total > 1.0e-6 ? (float) (10 * std::log10 (band[i] / total + 1.0e-10)) : -100.0f;
    }
private:
    juce::dsp::FFT fft { order };
    juce::dsp::WindowingFunction<float> window { size, juce::dsp::WindowingFunction<float>::hann, false };
    std::array<float, size> ringL {}, ringR {};
    std::array<float, size * 2> data {};
    int pos = 0;
};
