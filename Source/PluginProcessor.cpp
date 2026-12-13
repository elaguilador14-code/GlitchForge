#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout GlitchForgeProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "division", 1 }, "Rate",
                 StringArray { "1/4", "1/8", "1/16", "1/32" }, 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "chance", 1 }, "Glitch Chance",
                 NormalisableRange<float> (0.f, 100.f, 1.f), 60.f));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "repeats", 1 }, "Stutter Repeats",
                 StringArray { "1", "2", "4", "8", "16" }, 2));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "stutter", 1 },  "Stutter",   true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "reverse", 1 },  "Reverse",   true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "half", 1 },     "Half Speed", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "pitchup", 1 },  "Pitch Up",  false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "tapestop", 1 }, "Tape Stop", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "scatter", 1 },  "Scatter",   false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "gate", 1 },     "Gate",      false));

    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "bits", 1 }, "Bitcrush Bits", 4, 16, 16));
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { "crushrate", 1 }, "Rate Reduce", 1, 32, 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
                 NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ringfreq", 1 }, "Ring Freq",
                 NormalisableRange<float> (20.f, 2000.f, 1.f, 0.4f), 400.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ringamt", 1 }, "Ring Mod",
                 NormalisableRange<float> (0.f, 1.f, 0.01f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "filter", 1 }, "Lowpass",
                 NormalisableRange<float> (200.f, 20000.f, 1.f, 0.3f), 20000.f));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                 NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output dB",
                 NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));

    return { p.begin(), p.end() };
}

GlitchForgeProcessor::GlitchForgeProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pDivision  = apvts.getRawParameterValue ("division");
    pChance    = apvts.getRawParameterValue ("chance");
    pRepeats   = apvts.getRawParameterValue ("repeats");
    pStutter   = apvts.getRawParameterValue ("stutter");
    pReverse   = apvts.getRawParameterValue ("reverse");
    pHalf      = apvts.getRawParameterValue ("half");
    pPitchUp   = apvts.getRawParameterValue ("pitchup");
    pTapeStop  = apvts.getRawParameterValue ("tapestop");
    pScatter   = apvts.getRawParameterValue ("scatter");
    pGate      = apvts.getRawParameterValue ("gate");
    pBits      = apvts.getRawParameterValue ("bits");
    pCrushRate = apvts.getRawParameterValue ("crushrate");
    pDrive     = apvts.getRawParameterValue ("drive");
    pRingFreq  = apvts.getRawParameterValue ("ringfreq");
    pRingAmt   = apvts.getRawParameterValue ("ringamt");
    pFilter    = apvts.getRawParameterValue ("filter");
    pMix       = apvts.getRawParameterValue ("mix");
    pOut       = apvts.getRawParameterValue ("out");
}

bool GlitchForgeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo())
        return false;
    return out == l.getMainInputChannelSet();
}

void GlitchForgeProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    int64_t size = (int64_t) nextPowerOfTwo ((int) (sampleRate * 4.0));
    ringMask = size - 1;
    for (auto& r : ring)
        r.assign ((size_t) size, 0.0f);
    writeAbs = 0;
    sliceCounter = 1 << 30;
    curMode = None;
    held[0] = held[1] = 0.f;
    lpZ[0] = lpZ[1] = 0.f;
    dsCount = 0;
    ringPhase = 0.0;
}

float GlitchForgeProcessor::readRing (int ch, double pos) const
{
    auto i0 = (int64_t) std::floor (pos);
    float frac = (float) (pos - (double) i0);
    float a = ring[ch][(size_t) (i0 & ringMask)];
    float b = ring[ch][(size_t) ((i0 + 1) & ringMask)];
    return a + (b - a) * frac;
}

void GlitchForgeProcessor::startSlice (int sliceLen)
{
    sliceStartAbs = writeAbs;
    curMode = None;
    scatterOffset = 0;

    if (rng.nextFloat() * 100.0f >= pChance->load())
        return;

    Mode options[7];
    int n = 0;
    if (pStutter->load()  > 0.5f) options[n++] = Stutter;
    if (pReverse->load()  > 0.5f) options[n++] = Reverse;
    if (pHalf->load()     > 0.5f) options[n++] = HalfSpeed;
    if (pPitchUp->load()  > 0.5f) options[n++] = PitchUp;
    if (pTapeStop->load() > 0.5f) options[n++] = TapeStop;
    if (pScatter->load()  > 0.5f) options[n++] = Scatter;
    if (pGate->load()     > 0.5f) options[n++] = Gate;
    if (n == 0)
        return;

    curMode = options[rng.nextInt (n)];

    int reps = 1 << (int) pRepeats->load();
    stutterLen = jmax (64, sliceLen / reps);
}

void GlitchForgeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const int numCh = jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    double bpm = 120.0, ppq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
        }
    if (bpm < 20.0) bpm = 120.0;

    static const double beatsPerSlice[] = { 1.0, 0.5, 0.25, 0.125 };
    const double sliceBeats = beatsPerSlice[jlimit (0, 3, (int) pDivision->load())];
    const int maxSlice = (int) (ringMask / 2) - 8;
    const int sliceLen = jlimit (256, maxSlice, (int) (60.0 / bpm * sr * sliceBeats));

    if (playing && havePpq)
    {
        double frac = std::fmod (ppq / sliceBeats, 1.0);
        if (frac < 0.0) frac += 1.0;
        int expected = (int) (frac * sliceLen);
        int diff = expected - sliceCounter;
        if (diff >  sliceLen / 2) diff -= sliceLen;
        if (diff < -sliceLen / 2) diff += sliceLen;
        if (sliceCounter < sliceLen && std::abs (diff) > 64)
            sliceCounter = expected;
    }

    const float mix = pMix->load();
    const float outGain = Decibels::decibelsToGain (pOut->load());

    const int bits = (int) pBits->load();
    const float levels = (float) (1 << (bits - 1));
    const bool crush = bits < 16;

    const int dsFactor = jmax (1, (int) pCrushRate->load());

    const float drive = pDrive->load();
    const float dGain = 1.0f + drive * 11.0f;
    const float dNorm = 1.0f / std::tanh (dGain);

    const float ringAmt = pRingAmt->load();
    const double ringInc = MathConstants<double>::twoPi * (double) pRingFreq->load() / sr;

    const float cutoff = pFilter->load();
    const bool useLP = cutoff < 19500.0f;
    const float lpA = 1.0f - std::exp (-MathConstants<float>::twoPi * cutoff / (float) sr);

    const int fade = 128;

    for (int i = 0; i < numSamples; ++i)
    {
        if (sliceCounter >= sliceLen)
        {
            sliceCounter = 0;
            startSlice (sliceLen);
        }

        float dry[2] = { 0.f, 0.f };
        for (int ch = 0; ch < numCh; ++ch)
        {
            dry[ch] = buffer.getReadPointer (ch)[i];
            ring[ch][(size_t) (writeAbs & ringMask)] = dry[ch];
        }
        if (numCh == 1) ring[1][(size_t) (writeAbs & ringMask)] = dry[0];

        const bool dsTick = (dsCount == 0);
        dsCount = (dsCount + 1) % dsFactor;

        const float rm = (float) std::sin (ringPhase);
        ringPhase += ringInc;
        if (ringPhase > MathConstants<double>::twoPi)
            ringPhase -= MathConstants<double>::twoPi;

        float amount = 0.f;
        float wet[2] = { dry[0], dry[1] };

        if (curMode != None)
        {
            const int n = sliceCounter;
            amount = jmin (1.0f, (float) n / (float) fade,
                                  (float) (sliceLen - n) / (float) fade) * mix;

            const int chunk = jmax (256, sliceLen / 4);
            if (curMode == Scatter && (n % chunk) == 0)
                scatterOffset = rng.nextInt (sliceLen);

            for (int ch = 0; ch < numCh; ++ch)
            {
                float w = 0.f;
                switch (curMode)
                {
                    case Stutter:
                    {
                        int pos = n % stutterLen;
                        float loopEnv = jmin (1.0f, (float) pos / 32.0f,
                                                    (float) (stutterLen - pos) / 32.0f);
                        w = readRing (ch, (double) (sliceStartAbs - stutterLen + pos)) * loopEnv;
                        break;
                    }
                    case Reverse:
                        w = readRing (ch, (double) (sliceStartAbs - sliceLen + (sliceLen - 1 - n)));
                        break;
                    case HalfSpeed:
                        w = readRing (ch, (double) (sliceStartAbs - sliceLen) + (double) n * 0.5);
                        break;
                    case PitchUp:
                        w = readRing (ch, (double) (sliceStartAbs - 2 * sliceLen) + (double) n * 2.0);
                        break;
                    case TapeStop:
                    {
                        double dn = (double) n;
                        double p = dn - (dn * dn) / (2.0 * (double) sliceLen);
                        float env = 1.0f - (float) n / (float) sliceLen * 0.3f;
                        w = readRing (ch, (double) (sliceStartAbs - sliceLen) + p) * env;
                        break;
                    }
                    case Scatter:
                    {
                        int pos = n % chunk;
                        float e = jmin (1.0f, (float) pos / 32.0f, (float) (chunk - pos) / 32.0f);
                        int off = (scatterOffset + pos) % sliceLen;
                        w = readRing (ch, (double) (sliceStartAbs - sliceLen + off)) * e;
                        break;
                    }
                    case Gate:
                    default:
                        w = 0.f;
                        break;
                }

                // --- efectos de sonido sobre la parte glitcheada ---
                if (dsFactor > 1)
                {
                    if (dsTick) held[ch] = w;
                    w = held[ch];
                }
                if (crush)
                    w = std::round (w * levels) / levels;
                if (ringAmt > 0.0f)
                    w = w * (1.0f - ringAmt) + w * rm * ringAmt;
                if (drive > 0.0f)
                    w = std::tanh (w * dGain) * dNorm;
                if (useLP)
                {
                    lpZ[ch] += lpA * (w - lpZ[ch]);
                    w = lpZ[ch];
                }
                wet[ch] = w;
            }
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            float out = dry[ch] + (wet[ch] - dry[ch]) * amount;
            buffer.getWritePointer (ch)[i] = out * outGain;
        }

        ++writeAbs;
        ++sliceCounter;
    }
}

AudioProcessorEditor* GlitchForgeProcessor::createEditor()
{
    return new GlitchForgeEditor (*this);
}

void GlitchForgeProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void GlitchForgeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GlitchForgeProcessor();
}
