#include "../Source/PluginEditor.h"
#include <cstdio>
#include <cstring>

static int failures = 0;
static void check (const char* name, double value, double expected, double tol)
{
    const bool ok = std::abs (value - expected) <= tol;
    failures += ok ? 0 : 1;
    std::printf ("%-28s %8.3f (esperado %.3f) %s\n", name, value, expected, ok ? "OK" : "FALLO");
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        StudioMasterProcessor p;
        p.setRateAndBufferSizeDetails (sr, 512);
        p.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer midi;
        const float amp = juce::Decibels::decibelsToGain (-23.0f);
        long n = 0; bool transparent = true;
        for (int block = 0; block < (int) (sr * 5 / 512); ++block)
        {
            for (int i = 0; i < 512; ++i, ++n)
            {
                const float v = amp * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * n / sr);
                b.setSample (0, i, v); b.setSample (1, i, v);
            }
            juce::AudioBuffer<float> copy (b);
            p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c)
                transparent &= std::memcmp (copy.getReadPointer (c), b.getReadPointer (c), 512 * sizeof (float)) == 0;
        }
        std::printf ("-- %.0f Hz\n", sr);
        check ("LUFS integrado", p.analyzer.out.integrated, -23.0, 0.1);
        check ("LUFS short term", p.analyzer.out.shortTerm, -23.0, 0.1);
        check ("Correlacion", p.analyzer.out.correlation, 1.0, 0.001);
        check ("Audio sin cambios", transparent, 1, 0);
    }
    {
        TruePeak tp; float peak = 0;
        for (int i = 0; i < 4000; ++i)
        {
            const float v = tp.push (0.5f * (float) std::sin (juce::MathConstants<double>::halfPi * i + juce::MathConstants<double>::pi / 4));
            if (i > 100) peak = juce::jmax (peak, v);
        }
        check ("True peak fs/4", juce::Decibels::gainToDecibels (peak), -6.02, 0.1);
    }
    if (argc > 1) // captura de la interfaz con ruido de prueba
    {
        StudioMasterProcessor p;
        p.setRateAndBufferSizeDetails (48000, 512);
        p.prepareToPlay (48000, 512);
        StudioMasterEditor editor (p);
        juce::Random rnd (7);
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer midi;
        float low = 0;
        for (int k = 0; k < 600; ++k)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float w = rnd.nextFloat() - 0.5f;
                low = 0.98f * low + 0.02f * w;
                b.setSample (0, i, low * 2 + w * 0.08f);
                b.setSample (1, i, low * 2 + (rnd.nextFloat() - 0.5f) * 0.08f);
            }
            p.processBlock (b, midi);
            if (k % 3 == 0) editor.tick();
        }
        juce::PNGImageFormat png;
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        out.deleteFile();
        juce::FileOutputStream os (out);
        png.writeImageToStream (editor.createComponentSnapshot (editor.getLocalBounds()), os);
    }
    return failures;
}
