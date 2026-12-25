#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Analyzers/SignalAnalyzer.h"
#include "Presets/PresetManager.h"

class StudioMasterProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    StudioMasterProcessor();
    ~StudioMasterProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int) override { analyzer.prepare (sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "THE MANAGER FACTORY STUDIO MASTER"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void resetMeters() { analyzer.resetRequested = true; history.clear(); active = 0; }

    struct Warning { juce::Time time; int type; };
    juce::Array<Warning> history;   // solo hilo de mensajes
    int active = 0;                 // mascara de avisos activos
    bool bassExcess = false;        // lo calcula el editor a partir de la FFT

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets { apvts };
    SignalAnalyzer analyzer;

private:
    void timerCallback() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StudioMasterProcessor)
};
