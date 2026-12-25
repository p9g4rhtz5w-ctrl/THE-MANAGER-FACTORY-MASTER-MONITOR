#include "PluginProcessor.h"
#include "PluginEditor.h"

StudioMasterProcessor::StudioMasterProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    startTimerHz (5);
}

juce::AudioProcessorValueTreeState::ParameterLayout StudioMasterProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto add = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                    juce::NormalisableRange<float> (lo, hi, 0.1f), def));
    };
    add ("target", "Meta LUFS", -30, -4, -14);
    add ("tolerance", "Tolerancia", 0.5f, 4, 1);
    add ("tplimit", "Limite TP", -6, 0, -1);
    add ("refLow", "Ref graves", -30, 0, -5);
    add ("refMid", "Ref medios", -30, 0, -3);
    add ("refHigh", "Ref medios altos", -30, 0, -9);
    add ("refAir", "Ref brillo", -30, 0, -15);
    return layout;
}

bool StudioMasterProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return in == juce::AudioChannelSet::stereo() && l.getMainOutputChannelSet() == in;
}

// Transparente: el buffer no se escribe nunca.
void StudioMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (buffer.getNumChannels() < 1) return;
    analyzer.process (buffer.getReadPointer (0),
                      buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0),
                      buffer.getNumSamples());
}

void StudioMasterProcessor::timerCallback()
{
    const auto& m = analyzer.out;
    const float s = m.shortTerm;
    int now = 0;
    if (m.truePeakMax > presets.get ("tplimit")) now |= 1;
    if (m.clips > 0) now |= 2;
    if (s > -60 && std::abs (s - presets.get ("target")) > presets.get ("tolerance")) now |= 4;
    if (s > -60 && m.correlation < 0) now |= 8;
    if (s > -60 && std::abs (m.balance.load()) > 1.5f) now |= 16;
    if (s > -60 && bassExcess) now |= 32;

    for (int i = 0; i < 6; ++i)
        if ((now & ~active) & (1 << i))
            history.insert (0, { juce::Time::getCurrentTime(), i });
    history.removeRange (200, history.size());
    active = now;
}

void StudioMasterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void StudioMasterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* StudioMasterProcessor::createEditor() { return new StudioMasterEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StudioMasterProcessor(); }
