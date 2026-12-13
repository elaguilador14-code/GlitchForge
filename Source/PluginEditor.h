#pragma once
#include "PluginProcessor.h"

class GlitchForgeEditor : public juce::AudioProcessorEditor
{
public:
    explicit GlitchForgeEditor (GlitchForgeProcessor&);
    ~GlitchForgeEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SA> att;
    };

    void addKnob (const juce::String& id, const juce::String& name, const juce::String& suffix = {});
    void addToggle (const juce::String& id, const juce::String& name);
    void setupCombo (juce::ComboBox&, juce::Label&, const juce::String& text,
                     const juce::String& id, std::unique_ptr<CA>& att);

    GlitchForgeProcessor& proc;

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::TextButton> toggles;
    std::vector<std::unique_ptr<BA>> toggleAtts;

    juce::ComboBox rateBox, repBox;
    juce::Label rateLabel, repLabel;
    std::unique_ptr<CA> rateAtt, repAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlitchForgeEditor)
};
