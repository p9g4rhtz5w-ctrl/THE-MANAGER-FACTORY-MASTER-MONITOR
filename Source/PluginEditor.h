#pragma once
#include "PluginProcessor.h"
#include "UI/Sections.h"

class StudioMasterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit StudioMasterEditor (StudioMasterProcessor&);
    ~StudioMasterEditor() override { proc.bassExcess = false; setLookAndFeel (nullptr); }
    void paint (juce::Graphics& g) override { g.fillAll (theme::bg); }
    void resized() override;
    void tick();

private:
    void timerCallback() override { tick(); }
    void setMode (int);
    void layout();
    void refreshPresets();
    void refreshTexts();
    void step (int);
    void showHistory();
    void showSettings();
    int designWidth() const { return view.mode == 0 ? 600 : 1280; }
    static constexpr int designHeight = 820;

    struct Canvas : juce::Component
    {
        ViewState& v;
        explicit Canvas (ViewState& s) : v (s) {}
        void paint (juce::Graphics& g) override;
    };

    StudioMasterProcessor& proc;
    theme::Look look;
    ViewState view;
    Canvas canvas { view };
    LevelSection levels { view };
    LoudnessSection loudness { view };
    SpectrumSection spectrum { view };
    StereoSection stereo { view };
    TonalSection tonal { view };

    juce::TextButton es { "ES" }, en { "EN" }, config, reset, lr { "L/R" }, ms { "M/S" }, lows, historyButton,
                     prev { "<" }, next { ">" }, save, remove, minimal { "MINIMAL" }, standard, precision;
    juce::ComboBox presetBox;
    juce::TextEditor presetName;
    juce::Slider target, tolerance, limit;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> targetA, toleranceA, limitA;
    juce::String shownPreset;
    bool confirmDelete = false;
    int ticks = 0;
    float scale = 1.0f;
};
