#pragma once
#include "PluginProcessor.h"

// Cuadricula del secuenciador: barras de volumen + fila de modos de tiempo
class StepGrid : public juce::Component, private juce::Timer
{
public:
    explicit StepGrid (GlitchForgeProcessor&);
    ~StepGrid() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    void randomize();
    void clearPattern();

private:
    void timerCallback() override { repaint(); }
    void setVolFromMouse (const juce::MouseEvent&);
    static void setNorm (juce::RangedAudioParameter*, float norm);

    GlitchForgeProcessor& proc;
    juce::AudioParameterFloat* vols[GlitchForgeProcessor::numSteps] {};
    juce::AudioParameterChoice* modes[GlitchForgeProcessor::numSteps] {};
    juce::Random rng;
};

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

    juce::ComboBox rateBox, repBox, stepBox;
    juce::Label rateLabel, repLabel, stepLabel;
    juce::TextButton seqButton { "SEQUENCER ON" };
    juce::TextButton randBtn { "RANDOMIZE" }, clrBtn { "CLEAR" };
    StepGrid grid;

    std::vector<std::unique_ptr<BA>> toggleAtts;
    std::unique_ptr<CA> rateAtt, repAtt, stepAtt;
    std::unique_ptr<BA> seqAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlitchForgeEditor)
};
