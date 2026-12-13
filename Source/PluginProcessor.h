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

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    enum Mode { None = 0, Stutter, Reverse, HalfSpeed, PitchUp, TapeStop, Scatter, Gate };

    void startSlice (int sliceLen);
    float readRing (int ch, double pos) const;

    std::vector<float> ring[2];
    int64_t ringMask = 0;
    int64_t writeAbs = 0;

    double sr = 44100.0;
    int sliceCounter = 0;
    juce::Random rng;

    Mode curMode = None;
    int64_t sliceStartAbs = 0;
    int stutterLen = 64;
    int scatterOffset = 0;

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

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlitchForgeProcessor)
};
