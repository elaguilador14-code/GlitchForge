#include "PluginEditor.h"

using namespace juce;

static const Colour accent (0xffff5a1f);
static const Colour panel  (0xff15151c);

// ======================= StepGrid =======================
static const char* modeShort[] = { "NORM", "SLOW", "FAST", "REV", "STUT", "STRCH", "STOP" };
static const Colour modeColour[] = {
    Colour (0xff3a3a48), Colour (0xff2e86de), Colour (0xff27ae60), Colour (0xff9b59b6),
    Colour (0xffe67e22), Colour (0xff16a0a0), Colour (0xffc0392b) };

StepGrid::StepGrid (GlitchForgeProcessor& p) : proc (p)
{
    for (int i = 0; i < GlitchForgeProcessor::numSteps; ++i)
    {
        vols[i]  = dynamic_cast<AudioParameterFloat*>  (proc.apvts.getParameter ("vol"  + String (i)));
        modes[i] = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("mode" + String (i)));
    }
    startTimerHz (30);
}

void StepGrid::setNorm (RangedAudioParameter* p, float norm)
{
    if (p == nullptr) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (jlimit (0.0f, 1.0f, norm));
    p->endChangeGesture();
}

void StepGrid::paint (Graphics& g)
{
    const int N = GlitchForgeProcessor::numSteps;
    auto b = getLocalBounds().toFloat();
    const float cw = b.getWidth() / (float) N;
    const float modeH = 32.f, numH = 16.f;
    const float barH = b.getHeight() - modeH - numH - 6.f;
    const int cur = proc.currentStep.load();

    for (int i = 0; i < N; ++i)
    {
        const float x = b.getX() + cw * (float) i;
        Rectangle<float> col (x + 3.f, b.getY(), cw - 6.f, barH);

        g.setColour (Colour (0xff0e0e14));
        g.fillRoundedRectangle (col, 4.f);

        const float v = vols[i] != nullptr ? vols[i]->get() : 1.0f;
        auto fill = col.withTop (col.getBottom() - v * col.getHeight());
        g.setColour (i == cur ? accent.brighter (0.4f) : accent.withAlpha (0.85f));
        g.fillRoundedRectangle (fill, 4.f);

        if (i == cur)
        {
            g.setColour (Colours::white.withAlpha (0.8f));
            g.drawRoundedRectangle (col, 4.f, 1.5f);
        }

        g.setColour ((i % 4 == 0) ? Colours::white : Colours::grey);
        g.setFont (Font (FontOptions (11.0f)));
        g.drawText (String (i + 1), Rectangle<float> (x, barH + 3.f, cw, numH).toNearestInt(),
                    Justification::centred);

        const int m = modes[i] != nullptr ? jlimit (0, 6, modes[i]->getIndex()) : 0;
        Rectangle<float> cell (x + 3.f, barH + numH + 6.f, cw - 6.f, modeH);
        g.setColour (modeColour[m]);
        g.fillRoundedRectangle (cell, 4.f);
        g.setColour (Colours::white);
        g.setFont (Font (FontOptions (10.0f, Font::bold)));
        g.drawText (modeShort[m], cell.toNearestInt(), Justification::centred);
    }
}

void StepGrid::setVolFromMouse (const MouseEvent& e)
{
    const int N = GlitchForgeProcessor::numSteps;
    const float cw = (float) getWidth() / (float) N;
    const int i = jlimit (0, N - 1, (int) ((float) e.x / cw));
    const float barH = (float) getHeight() - 32.f - 16.f - 6.f;
    float v = 1.0f - (float) e.y / barH;
    v = jlimit (0.0f, 1.0f, v);
    if (v < 0.05f) v = 0.0f;
    if (v > 0.95f) v = 1.0f;
    setNorm (vols[i], v);
}

void StepGrid::mouseDown (const MouseEvent& e)
{
    const int N = GlitchForgeProcessor::numSteps;
    const float barH = (float) getHeight() - 32.f - 16.f - 6.f;

    if ((float) e.y <= barH)
    {
        setVolFromMouse (e);
    }
    else if ((float) e.y >= barH + 16.f + 6.f)
    {
        const float cw = (float) getWidth() / (float) N;
        const int i = jlimit (0, N - 1, (int) ((float) e.x / cw));
        if (modes[i] != nullptr)
        {
            const int count = modes[i]->choices.size();
            int idx = modes[i]->getIndex();
            idx = e.mods.isRightButtonDown() ? (idx + count - 1) % count : (idx + 1) % count;
            setNorm (modes[i], modes[i]->convertTo0to1 ((float) idx));
        }
    }
    repaint();
}

void StepGrid::mouseDrag (const MouseEvent& e)
{
    const float barH = (float) getHeight() - 32.f - 16.f - 6.f;
    if ((float) e.y <= barH + 20.f && (float) e.getMouseDownY() <= barH)
        setVolFromMouse (e);
}

void StepGrid::randomize()
{
    static const float volChoices[] = { 1.f, 1.f, 1.f, 0.75f, 0.5f, 0.25f, 0.f };
    static const int modeChoices[] = { 0, 0, 0, 1, 2, 3, 4, 4, 5, 6 };
    for (int i = 0; i < GlitchForgeProcessor::numSteps; ++i)
    {
        setNorm (vols[i], volChoices[rng.nextInt (7)]);
        if (modes[i] != nullptr)
            setNorm (modes[i], modes[i]->convertTo0to1 ((float) modeChoices[rng.nextInt (10)]));
    }
}

void StepGrid::clearPattern()
{
    for (int i = 0; i < GlitchForgeProcessor::numSteps; ++i)
    {
        setNorm (vols[i], 1.0f);
        if (modes[i] != nullptr)
            setNorm (modes[i], modes[i]->convertTo0to1 (0.0f));
    }
}

// ======================= Editor =======================
GlitchForgeEditor::GlitchForgeEditor (GlitchForgeProcessor& p)
    : AudioProcessorEditor (&p), proc (p), grid (p)
{
    setupCombo (rateBox, rateLabel, "RANDOM RATE", "division", rateAtt);
    setupCombo (repBox,  repLabel,  "STUTTER REPEATS", "repeats", repAtt);
    setupCombo (stepBox, stepLabel, "STEP RATE", "stepdiv", stepAtt);

    addToggle ("stutter",  "Stutter");
    addToggle ("reverse",  "Reverse");
    addToggle ("half",     "Half Speed");
    addToggle ("pitchup",  "Pitch Up");
    addToggle ("tapestop", "Tape Stop");
    addToggle ("scatter",  "Scatter");
    addToggle ("gate",     "Gate");

    addKnob ("chance",     "CHANCE", " %");
    addKnob ("mix",        "MIX");
    addKnob ("out",        "OUTPUT", " dB");
    addKnob ("bits",       "BITCRUSH", " bit");
    addKnob ("crushrate",  "RATE REDUCE", "x");
    addKnob ("drive",      "DRIVE");
    addKnob ("ringfreq",   "RING FREQ", " Hz");
    addKnob ("ringamt",    "RING MOD");
    addKnob ("filter",     "LOWPASS", " Hz");
    addKnob ("stretch",    "STRETCH", "x");
    addKnob ("gatelen",    "GATE LENGTH");
    addKnob ("gatesmooth", "GATE SMOOTH", " ms");

    seqButton.setClickingTogglesState (true);
    seqButton.setColour (TextButton::buttonColourId, Colour (0xff2a2a35));
    seqButton.setColour (TextButton::buttonOnColourId, accent);
    seqButton.setColour (TextButton::textColourOffId, Colours::lightgrey);
    seqButton.setColour (TextButton::textColourOnId, Colours::black);
    seqAtt = std::make_unique<BA> (proc.apvts, "seqon", seqButton);
    addAndMakeVisible (seqButton);

    randBtn.onClick = [this] { grid.randomize(); };
    clrBtn.onClick  = [this] { grid.clearPattern(); };
    addAndMakeVisible (randBtn);
    addAndMakeVisible (clrBtn);
    addAndMakeVisible (grid);

    setSize (860, 700);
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
    g.drawText ("glitch / stutter / sequencer", 26, 46, 300, 18, Justification::centredLeft);

    g.setColour (panel);
    g.fillRoundedRectangle (Rectangle<float> (14.f, 134.f, (float) getWidth() - 28.f, 250.f), 10.f);
    g.fillRoundedRectangle (Rectangle<float> (14.f, 394.f, (float) getWidth() - 28.f, (float) getHeight() - 408.f), 10.f);

    g.setColour (Colours::grey);
    g.setFont (Font (FontOptions (11.0f, Font::bold)));
    g.drawText ("STEP SEQUENCER  -  barras: volumen / gate   |   fila de abajo: modo de tiempo (clic = siguiente, clic derecho = anterior)",
                24, 398, getWidth() - 48, 16, Justification::centredLeft);
}

void GlitchForgeEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (60);

    // fila de glitch aleatorio
    auto strip = area.removeFromTop (54);
    auto c1 = strip.removeFromLeft (110);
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

    area.removeFromTop (16);

    // perillas: 12 en 2 filas de 6
    auto knobArea = area.removeFromTop (240);
    const int cols = 6, rows = 2;
    const int cw = knobArea.getWidth() / cols;
    const int ch = knobArea.getHeight() / rows;
    for (int i = 0; i < knobs.size(); ++i)
    {
        auto cell = Rectangle<int> (knobArea.getX() + (i % cols) * cw,
                                    knobArea.getY() + (i / cols) * ch, cw, ch).reduced (6);
        knobs[i]->label.setBounds (cell.removeFromTop (20));
        knobs[i]->slider.setBounds (cell);
    }

    // secuenciador
    area.removeFromTop (30);
    auto seqRow = area.removeFromTop (44);
    seqButton.setBounds (seqRow.removeFromLeft (150).reduced (0, 8));
    seqRow.removeFromLeft (16);
    auto sc = seqRow.removeFromLeft (110);
    stepLabel.setBounds (sc.removeFromTop (18));
    stepBox.setBounds (sc.reduced (0, 2));
    seqRow.removeFromLeft (20);
    clrBtn.setBounds (seqRow.removeFromRight (100).reduced (0, 8));
    seqRow.removeFromRight (8);
    randBtn.setBounds (seqRow.removeFromRight (120).reduced (0, 8));

    area.removeFromTop (4);
    grid.setBounds (area);
}
