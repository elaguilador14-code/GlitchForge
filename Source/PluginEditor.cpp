#include "PluginEditor.h"

using namespace juce;

static const Colour accent (0xffff5a1f);
static const Colour panel  (0xff15151c);

GlitchForgeEditor::GlitchForgeEditor (GlitchForgeProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setupCombo (rateBox, rateLabel, "RATE", "division", rateAtt);
    setupCombo (repBox,  repLabel,  "STUTTER REPEATS", "repeats", repAtt);

    addToggle ("stutter",  "Stutter");
    addToggle ("reverse",  "Reverse");
    addToggle ("half",     "Half Speed");
    addToggle ("pitchup",  "Pitch Up");
    addToggle ("tapestop", "Tape Stop");
    addToggle ("scatter",  "Scatter");
    addToggle ("gate",     "Gate");

    addKnob ("chance",    "CHANCE", " %");
    addKnob ("mix",       "MIX");
    addKnob ("out",       "OUTPUT", " dB");
    addKnob ("bits",      "BITCRUSH", " bit");
    addKnob ("crushrate", "RATE REDUCE", "x");
    addKnob ("drive",     "DRIVE");
    addKnob ("ringfreq",  "RING FREQ", " Hz");
    addKnob ("ringamt",   "RING MOD");
    addKnob ("filter",    "LOWPASS", " Hz");

    setSize (860, 470);
}

void GlitchForgeEditor::setupCombo (ComboBox& box, Label& label, const String& text,
                                    const String& id, std::unique_ptr<CA>& att)
{
    if (auto* cp = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id)))
        box.addItemList (cp->choices, 1);

    att = std::make_unique<CA> (proc.apvts, id, box);

    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centredLeft);
    label.setColour (Label::textColourId, Colours::lightgrey);

    addAndMakeVisible (box);
    addAndMakeVisible (label);
}

void GlitchForgeEditor::addToggle (const String& id, const String& name)
{
    auto* b = toggles.add (new TextButton (name));
    b->setClickingTogglesState (true);
    b->setColour (TextButton::buttonColourId, Colour (0xff2a2a35));
    b->setColour (TextButton::buttonOnColourId, accent);
    b->setColour (TextButton::textColourOffId, Colours::lightgrey);
    b->setColour (TextButton::textColourOnId, Colours::black);
    toggleAtts.push_back (std::make_unique<BA> (proc.apvts, id, *b));
    addAndMakeVisible (b);
}

void GlitchForgeEditor::addKnob (const String& id, const String& name, const String& suffix)
{
    auto* k = knobs.add (new Knob());
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 20);
    k->slider.setTextValueSuffix (suffix);
    k->slider.setColour (Slider::rotarySliderFillColourId, accent);
    k->slider.setColour (Slider::rotarySliderOutlineColourId, Colour (0xff2a2a35));
    k->slider.setColour (Slider::thumbColourId, Colours::white);
    k->slider.setColour (Slider::textBoxTextColourId, Colours::white);
    k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);

    k->label.setText (name, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setColour (Label::textColourId, Colours::lightgrey);

    k->att = std::make_unique<SA> (proc.apvts, id, k->slider);

    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
}

void GlitchForgeEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff0d0d12), 0.f, 0.f,
                                       Colour (0xff1c1c26), 0.f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (accent);
    g.setFont (Font (FontOptions (34.0f, Font::bold)));
    g.drawText ("GLITCHFORGE", 24, 10, 400, 44, Justification::centredLeft);

    g.setColour (Colours::grey);
    g.setFont (Font (FontOptions (13.0f)));
    g.drawText ("glitch / stutter / destroy", 26, 46, 300, 18, Justification::centredLeft);

    g.setColour (panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (14.f).withTrimmedTop (140.f), 10.f);
}

void GlitchForgeEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (60);

    auto strip = area.removeFromTop (54);

    auto c1 = strip.removeFromLeft (100);
    rateLabel.setBounds (c1.removeFromTop (18));
    rateBox.setBounds (c1.reduced (0, 2));
    strip.removeFromLeft (10);

    auto c2 = strip.removeFromLeft (130);
    repLabel.setBounds (c2.removeFromTop (18));
    repBox.setBounds (c2.reduced (0, 2));
    strip.removeFromLeft (20);

    if (toggles.size() > 0)
    {
        int tw = strip.getWidth() / toggles.size();
        for (auto* b : toggles)
            b->setBounds (strip.removeFromLeft (tw).reduced (4, 10));
    }

    area.removeFromTop (30);

    const int cols = 5, rows = 2;
    const int cw = area.getWidth() / cols;
    const int ch = area.getHeight() / rows;

    for (int i = 0; i < knobs.size(); ++i)
    {
        auto cell = Rectangle<int> (area.getX() + (i % cols) * cw,
                                    area.getY() + (i / cols) * ch, cw, ch).reduced (6);
        knobs[i]->label.setBounds (cell.removeFromTop (20));
        knobs[i]->slider.setBounds (cell);
    }
}
