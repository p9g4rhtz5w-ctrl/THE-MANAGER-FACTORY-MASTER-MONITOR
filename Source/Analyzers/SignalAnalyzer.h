#pragma once
#include <atomic>
#include "../DSP/LoudnessMeter.h"
#include "../DSP/TruePeak.h"
#include <juce_audio_basics/juce_audio_basics.h>

// Analisis en el hilo de audio. Solo lee el buffer; publica resultados con atomicos.
class SignalAnalyzer
{
public:
    struct Results
    {
        std::atomic<float> momentary { -100 }, shortTerm { -100 }, integrated { -100 }, psr { 0 },
                           peakMax { -100 }, truePeakMax { -100 }, levelL { -100 }, levelR { -100 },
                           correlation { 0 }, width { 0 }, balance { 0 };
        std::atomic<int> clips { 0 };
    } out;

    static constexpr int fifoSize = 1 << 15;
    juce::AbstractFifo fifo { fifoSize };
    std::array<float, fifoSize> fifoL {}, fifoR {};
    std::atomic<bool> resetRequested { false };

    void prepare (double sr) { rate = sr; loudness.prepare (sr); resetState(); }

    void process (const float* l, const float* r, int num)
    {
        if (resetRequested.exchange (false)) resetState();
        float blockL = 0, blockR = 0;
        const double k = std::exp (-1.0 / (0.3 * rate)); // integracion 300 ms

        for (int i = 0; i < num; ++i)
        {
            const float a = std::isfinite (l[i]) ? l[i] : 0.0f, b = std::isfinite (r[i]) ? r[i] : 0.0f;
            loudness.push (a, b);
            const float tp = juce::jmax (tpL.push (a), tpR.push (b));
            trueMax = juce::jmax (trueMax, tp);
            window = juce::jmax (window, tp);
            if (++windowCount >= (int) (rate * 0.1))
            {
                recent[(size_t) recentIndex] = window;
                recentIndex = (recentIndex + 1) % 30; window = 0; windowCount = 0;
            }
            blockL = juce::jmax (blockL, std::abs (a));
            blockR = juce::jmax (blockR, std::abs (b));
            if (std::abs (a) >= 1.0f || std::abs (b) >= 1.0f) ++clipCount;
            ll = k * ll + (1 - k) * (double) a * a;
            rr = k * rr + (1 - k) * (double) b * b;
            lr = k * lr + (1 - k) * (double) a * b;
        }
        sampleMax = juce::jmax (sampleMax, blockL, blockR);

        {
            const auto scope = fifo.write (juce::jmin (num, fifo.getFreeSpace()));
            for (int i = 0; i < scope.blockSize1; ++i) { fifoL[(size_t) (scope.startIndex1 + i)] = l[i]; fifoR[(size_t) (scope.startIndex1 + i)] = r[i]; }
            for (int i = 0; i < scope.blockSize2; ++i) { fifoL[(size_t) (scope.startIndex2 + i)] = l[scope.blockSize1 + i]; fifoR[(size_t) (scope.startIndex2 + i)] = r[scope.blockSize1 + i]; }
        }

        const bool live = ll + rr > 1.0e-9;
        const double mid = (ll + rr + 2 * lr) / 4, side = juce::jmax (0.0, (ll + rr - 2 * lr) / 4);
        out.correlation = live && ll * rr > 0 ? (float) juce::jlimit (-1.0, 1.0, lr / std::sqrt (ll * rr)) : 0.0f;
        out.width = live ? (float) (200.0 * std::sqrt (side) / (std::sqrt (juce::jmax (0.0, mid)) + std::sqrt (side) + 1.0e-12)) : 0.0f;
        out.balance = live ? (float) juce::jlimit (-60.0, 60.0, 10 * std::log10 ((rr + 1.0e-12) / (ll + 1.0e-12))) : 0.0f;
        out.levelL = db (blockL); out.levelR = db (blockR);
        out.peakMax = db (sampleMax); out.truePeakMax = db (trueMax);
        out.clips = clipCount;
        out.momentary = loudness.momentary; out.shortTerm = loudness.shortTerm; out.integrated = loudness.integrated;
        float shortPeak = window;
        for (auto v : recent) shortPeak = juce::jmax (shortPeak, v);
        out.psr = loudness.shortTerm > -70.0f ? db (shortPeak) - loudness.shortTerm : 0.0f;
    }

private:
    static float db (float g) { return juce::Decibels::gainToDecibels (g, -100.0f); }
    void resetState()
    {
        loudness.reset(); tpL.reset(); tpR.reset(); recent.fill (0);
        sampleMax = trueMax = window = 0; windowCount = recentIndex = clipCount = 0; ll = rr = lr = 0;
    }
    LoudnessMeter loudness;
    TruePeak tpL, tpR;
    std::array<float, 30> recent {};
    double rate = 48000, ll = 0, rr = 0, lr = 0;
    float sampleMax = 0, trueMax = 0, window = 0;
    int windowCount = 0, recentIndex = 0, clipCount = 0;
};
