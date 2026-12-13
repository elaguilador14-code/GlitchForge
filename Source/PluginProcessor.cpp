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

    // --- secuenciador ---
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "seqon", 1 }, "Sequencer", true));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "stepdiv", 1 }, "Step Rate",
                 StringArray { "1/4", "1/8", "1/16", "1/32" }, 2));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "stretch", 1 }, "Stretch",
                 NormalisableRange<float> (0.25f, 2.0f, 0.01f), 0.5f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "gatelen", 1 }, "Gate Length",
                 NormalisableRange<float> (0.05f, 1.0f, 0.01f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "gatesmooth", 1 }, "Gate Smooth",
                 NormalisableRange<float> (0.5f, 50.f, 0.1f, 0.5f), 3.0f));

    static const int defaultModes[numSteps] = { 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 6, 5 };
    for (int i = 0; i < numSteps; ++i)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "vol" + String (i), 1 },
                     "Step " + String (i + 1) + " Volume",
                     NormalisableRange<float> (0.f, 1.f, 0.01f), 1.0f));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode" + String (i), 1 },
                     "Step " + String (i + 1) + " Mode",
                     StringArray { "Normal", "Slow", "Fast", "Reverse", "Stutter", "Stretch", "Tape Stop" },
                     defaultModes[i]));
    }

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

    pSeqOn      = apvts.getRawParameterValue ("seqon");
    pStepDiv    = apvts.getRawParameterValue ("stepdiv");
    pStretch    = apvts.getRawParameterValue ("stretch");
    pGateLen    = apvts.getRawParameterValue ("gatelen");
    pGateSmooth = apvts.getRawParameterValue ("gatesmooth");
    for (int i = 0; i < numSteps; ++i)
    {
        pStepVol[i]  = apvts.getRawParameterValue ("vol" + String (i));
        pStepMode[i] = apvts.getRawParameterValue ("mode" + String (i));
    }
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
    stepIndex = numSteps - 1;
    stepCounter = 1 << 30;
    seqMode = SNormal;
    gateGain = 1.0f;
    gAge[0] = gAge[1] = 1 << 30;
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

void GlitchForgeProcessor::startStep (int stepLen)
{
    currentStep.store (stepIndex);
    stepStartAbs = writeAbs - stepCounter;
    seqMode = jlimit (0, 6, (int) pStepMode[stepIndex]->load());

    int reps = 1 << (int) pRepeats->load();
    seqStutterLen = jmax (64, stepLen / reps);

    if (seqMode == SStretch)
    {
        stretchRate = (double) pStretch->load();
        stretchBase = (double) stepStartAbs - (double) stepLen * jmax (1.0, stretchRate);
        grainSize = jmax (256, jmin ((int) (0.05 * sr), stepLen / 2));

        // dos granos solapados al 50% para que arranque sin hueco
        double p0 = stretchPos (stepCounter);
        gPos[0] = p0 - (double) (grainSize / 2);
        gAge[0] = grainSize / 2;
        gPos[1] = p0;
        gAge[1] = 0;
        hopCountdown = grainSize / 2;
        nextVoice = 0;
    }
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

    static const double beatsTable[] = { 1.0, 0.5, 0.25, 0.125 };
    const bool seqOn = pSeqOn->load() > 0.5f;

    // --- tiempos del modo aleatorio ---
    const double sliceBeats = beatsTable[jlimit (0, 3, (int) pDivision->load())];
    const int maxSlice = (int) (ringMask / 2) - 8;
    const int sliceLen = jlimit (256, maxSlice, (int) (60.0 / bpm * sr * sliceBeats));

    // --- tiempos del secuenciador ---
    const double stepBeats = beatsTable[jlimit (0, 3, (int) pStepDiv->load())];
    const int maxStep = (int) (ringMask / 4) - 8;
    const int stepLen = jlimit (256, maxStep, (int) (60.0 / bpm * sr * stepBeats));

    if (seqOn)
    {
        if (playing && havePpq)
        {
            double total = ppq / stepBeats;
            double fl = std::floor (total);
            double frac = total - fl;
            int idx = (int) std::fmod (fl, (double) numSteps);
            if (idx < 0) idx += numSteps;
            int expectedCounter = jlimit (0, stepLen - 1, (int) (frac * stepLen));

            const int64_t patLen = (int64_t) numSteps * stepLen;
            int64_t expected = (int64_t) idx * stepLen + expectedCounter;
            int64_t ours = (int64_t) stepIndex * stepLen + stepCounter;
            int64_t diff = ((expected - ours) % patLen + patLen) % patLen;
            if (diff > patLen / 2) diff -= patLen;

            if (stepCounter < stepLen && std::llabs (diff) > 64)
            {
                stepIndex = idx;
                stepCounter = expectedCounter;
                startStep (stepLen);
            }
        }
    }
    else
    {
        currentStep.store (-1);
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

    const float gateLenFrac = pGateLen->load();
    const float smoothMs = jmax (0.5f, pGateSmooth->load());
    const float gateCoef = 1.0f - std::exp (-1.0f / (smoothMs * 0.001f * (float) sr));

    const int fade = 128;

    auto applyFx = [&] (int ch, float w, bool tick, float rmv) -> float
    {
        if (dsFactor > 1)
        {
            if (tick) held[ch] = w;
            w = held[ch];
        }
        if (crush)
            w = std::round (w * levels) / levels;
        if (ringAmt > 0.0f)
            w = w * (1.0f - ringAmt) + w * rmv * ringAmt;
        if (drive > 0.0f)
            w = std::tanh (w * dGain) * dNorm;
        if (useLP)
        {
            lpZ[ch] += lpA * (w - lpZ[ch]);
            w = lpZ[ch];
        }
        return w;
    };

    for (int i = 0; i < numSamples; ++i)
    {
        if (seqOn)
        {
            if (stepCounter >= stepLen)
            {
                stepCounter = 0;
                stepIndex = (stepIndex + 1) % numSteps;
                startStep (stepLen);
            }
        }
        else if (sliceCounter >= sliceLen)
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

        float outS[2] = { dry[0], dry[1] };

        if (seqOn)
        {
            // ================= SECUENCIADOR =================
            const int n = stepCounter;
            float wet[2] = { dry[0], dry[1] };

            if (seqMode != SNormal)
            {
                float win[2] = { 0.f, 0.f };
                if (seqMode == SStretch)
                {
                    if (hopCountdown <= 0)
                    {
                        hopCountdown = grainSize / 2;
                        int v = nextVoice;
                        nextVoice ^= 1;
                        gPos[v] = stretchPos (n);
                        gAge[v] = 0;
                    }
                    --hopCountdown;
                    for (int v = 0; v < 2; ++v)
                        if (gAge[v] < grainSize)
                            win[v] = 0.5f * (1.0f - std::cos (MathConstants<float>::twoPi
                                                               * (float) gAge[v] / (float) grainSize));
                }

                for (int ch = 0; ch < numCh; ++ch)
                {
                    float w = 0.f;
                    switch (seqMode)
                    {
                        case SSlow:
                            w = readRing (ch, (double) (stepStartAbs - stepLen) + (double) n * 0.5);
                            break;
                        case SFast:
                            w = readRing (ch, (double) (stepStartAbs - 2 * stepLen) + (double) n * 2.0);
                            break;
                        case SReverse:
                            w = readRing (ch, (double) (stepStartAbs - stepLen + (stepLen - 1 - n)));
                            break;
                        case SStutter:
                        {
                            int pos = n % seqStutterLen;
                            float e = jmin (1.0f, (float) pos / 32.0f,
                                                  (float) (seqStutterLen - pos) / 32.0f);
                            w = readRing (ch, (double) (stepStartAbs - seqStutterLen + pos)) * e;
                            break;
                        }
                        case SStretch:
                        {
                            for (int v = 0; v < 2; ++v)
                                if (gAge[v] < grainSize)
                                {
                                    double idx = jmin (gPos[v] + (double) gAge[v], (double) writeAbs);
                                    w += readRing (ch, idx) * win[v];
                                }
                            break;
                        }
                        case SStop:
                        {
                            double dn = (double) n;
                            double p = dn - (dn * dn) / (2.0 * (double) stepLen);
                            float env = 1.0f - (float) n / (float) stepLen * 0.3f;
                            w = readRing (ch, (double) (stepStartAbs - stepLen) + p) * env;
                            break;
                        }
                        default:
                            w = dry[ch];
                            break;
                    }
                    wet[ch] = applyFx (ch, w, dsTick, rm);
                }

                if (seqMode == SStretch)
                    for (int v = 0; v < 2; ++v)
                        if (gAge[v] < grainSize) ++gAge[v];
            }

            // gating ritmico + volumen del paso
            const float open = ((float) n < gateLenFrac * (float) stepLen) ? 1.0f : 0.0f;
            const float target = pStepVol[stepIndex]->load() * open;
            gateGain += (target - gateGain) * gateCoef;

            for (int ch = 0; ch < numCh; ++ch)
            {
                float mixed = dry[ch] + (wet[ch] - dry[ch]) * mix;
                outS[ch] = mixed * gateGain;
            }

            ++stepCounter;
        }
        else
        {
            // ================= MODO ALEATORIO =================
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
                        case None:
                        default:
                            w = 0.f;
                            break;
                    }
                    wet[ch] = applyFx (ch, w, dsTick, rm);
                }
            }

            for (int ch = 0; ch < numCh; ++ch)
                outS[ch] = dry[ch] + (wet[ch] - dry[ch]) * amount;

            ++sliceCounter;
        }

        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[i] = outS[ch] * outGain;

        ++writeAbs;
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
