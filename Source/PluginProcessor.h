#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>
#include <atomic>

class GlitchForgeProcessor : public juce::AudioProcessor
{
public:
    GlitchForgeProcessor();
    ~GlitchForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GlitchForge"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // paso actual del secuenciador (para la interfaz); -1 si esta apagado
    std::atomic<int> currentStep { -1 };

    static constexpr int numSteps = 16;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    enum Mode { None = 0, Stutter, Reverse, HalfSpeed, PitchUp, TapeStop, Scatter, Gate };
    enum SeqMode { SNormal = 0, SSlow, SFast, SReverse, SStutter, SStretch, SStop };

    void startSlice (int sliceLen);
    void startStep (int stepLen);
    float readRing (int ch, double pos) const;
    double stretchPos (int n) const { return stretchBase + (double) n * stretchRate; }

    std::vector<float> ring[2];
    int64_t ringMask = 0;
    int64_t writeAbs = 0;

    double sr = 44100.0;
    int sliceCounter = 0;
    juce::Random rng;

    // --- modo aleatorio ---
    Mode curMode = None;
    int64_t sliceStartAbs = 0;
    int stutterLen = 64;
    int scatterOffset = 0;

    // --- secuenciador ---
    int stepIndex = numSteps - 1;
    int stepCounter = 1 << 30;
    int seqMode = SNormal;
    int64_t stepStartAbs = 0;
    int seqStutterLen = 64;
    float gateGain = 1.0f;

    // granos del time-stretch
    double stretchBase = 0.0, stretchRate = 1.0;
    double gPos[2] { 0.0, 0.0 };
    int gAge[2] { 0, 0 };
    int grainSize = 2048;
    int hopCountdown = 0;
    int nextVoice = 0;

    // estado de los efectos de sonido
    float held[2] { 0.f, 0.f };
    float lpZ[2]  { 0.f, 0.f };
    int dsCount = 0;
    double ringPhase = 0.0;

    std::atomic<float>* pDivision = nullptr;
    std::atomic<float>* pChance   = nullptr;
    std::atomic<float>* pRepeats  = nullptr;
    std::atomic<float>* pStutter  = nullptr;
    std::atomic<float>* pReverse  = nullptr;
    std::atomic<float>* pHalf     = nullptr;
    std::atomic<float>* pPitchUp  = nullptr;
    std::atomic<float>* pTapeStop = nullptr;
    std::atomic<float>* pScatter  = nullptr;
    std::atomic<float>* pGate     = nullptr;
    std::atomic<float>* pBits     = nullptr;
    std::atomic<float>* pCrushRate = nullptr;
    std::atomic<float>* pDrive    = nullptr;
    std::atomic<float>* pRingFreq = nullptr;
    std::atomic<float>* pRingAmt  = nullptr;
    std::atomic<float>* pFilter   = nullptr;
    std::atomic<float>* pMix      = nullptr;
    std::atomic<float>* pOut      = nullptr;

    std::atomic<float>* pSeqOn      = nullptr;
    std::atomic<float>* pStepDiv    = nullptr;
    std::atomic<float>* pStretch    = nullptr;
    std::atomic<float>* pGateLen    = nullptr;
    std::atomic<float>* pGateSmooth = nullptr;
    std::atomic<float>* pStepVol[numSteps] {};
    std::atomic<float>* pStepMode[numSteps] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlitchForgeProcessor)
};
