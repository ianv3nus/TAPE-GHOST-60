#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdint>


#include <vector>
class ProjectTapeGhost60AudioProcessor final : public juce::AudioProcessor
{
public:
    ProjectTapeGhost60AudioProcessor();
    ~ProjectTapeGhost60AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlockExpected) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int numHeads = 3;
    static constexpr int numPrograms = 5;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    struct MeterValues
    {
        std::atomic<float> inputL { 0.0f };
        std::atomic<float> inputR { 0.0f };
        std::atomic<float> outputL { 0.0f };
        std::atomic<float> outputR { 0.0f };
    };

    const MeterValues& getMeters() const noexcept;
    std::array<float, numHeads> getHeadPositionsSeconds() const noexcept;
    std::array<bool, numHeads> getHeadEnableStates() const noexcept;
    float getTransportPhase() const noexcept;
    float getWowModDepth() const noexcept;
    float getFlutterModDepth() const noexcept;

private:
    struct Biquad
    {
        void prepareLowShelf (double sampleRate, float freqHz, float gainDb, float q);
        void prepareHighShelf (double sampleRate, float freqHz, float gainDb, float q);
        void prepareLowPass (double sampleRate, float freqHz, float q);
        void prepareHighPass (double sampleRate, float freqHz, float q);
        // First order (6 dB/oct), like the valve unit's passive RC networks.
        void prepareRC (double sampleRate, float freqHz, bool highPass);
        void preparePeak (double sampleRate, float freqHz, float gainDb, float q);
        void makeInverseOf (const Biquad& other) noexcept;
        float process (float x) noexcept;
        void reset() noexcept { z1 = z2 = 0.0f; }
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
    };

    // tanh stage with unity small-signal gain, anti-aliased (first-order antiderivative).
    struct Saturator
    {
        float process (float x, float drive, float bias) noexcept;
        void reset() noexcept { previous = 0.0f; }
        float previous = 0.0f;
    };

    struct DcBlocker
    {
        float process (float x, float coeff) noexcept { const float y = x - x1 + coeff * y1; x1 = x; y1 = y; return y; }
        void reset() noexcept { x1 = y1 = 0.0f; }
        float x1 = 0.0f, y1 = 0.0f;
    };

    using Smoothed = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    // One tape track. The transport modulation is taken from the first track only.
    struct Tape
    {
        std::vector<float> buffer;
        int writeIndex = 0;
        double loopPosition = 0.0;
        // Poor contact with the heads: random, short losses of level and treble.
        float dropTarget = 0.0f, dropDepth = 0.0f, dropLow = 0.0f, comboLow = 0.0f;
        int dropCountdown = 0;
        Saturator preamp, preamp2, magnetic, replayValve, dryValve, inputValve;
        Biquad dryLowCut, dryBody, dryTop, vocal;
        float sag = 0.0f;
        // Linear copy of the replay filters for the panned (side) part of the echo.
        Biquad sideBump, sideCut, sideLoss, sideVocal;
        DcBlocker sideDc;
        float sidePrevious = 0.0f;
        DcBlocker preampDc, replayDc;
        Biquad recordEmphasis, recordDeEmphasis, headBump, lowCut, headLoss;
        std::array<float, numHeads> headLowPass {};
        float fbLow = 0.0f, fbHigh = 0.0f;
        float ap1 = 0.0f, ap2 = 0.0f, lfo = 0.0f, presLow = 0.0f, presHigh = 0.0f;
        float hissLow = 0.0f, hissHigh = 0.0f, drift = 0.0f, driftSmooth = 0.0f;
        double wowPhase = 0.0, wowPhase2 = 0.0, flutterPhase = 0.0, flutterPhase2 = 0.0;
        float feedback = 0.0f;
        uint32_t noiseState = 0x12345678u;
    };

    void updateSmoothedTargets();
    static float hermite4 (float ym1, float y0, float y1, float y2, float frac) noexcept;
    float readDelay (const Tape& tape, double delaySamples) const noexcept;
    static float whiteNoise (Tape& tape) noexcept;
    void updateFilters (double sampleRate);
    void resetTape();
    void loadProgramPreset (int programIndex);

    double currentSampleRate = 44100.0;
    int bufferLength = 0;
    int loopLength = 0;
    std::array<Tape, 2> tapes;
    std::array<Smoothed, numHeads> headTime, headGain, headPan;
    Smoothed valveAmount, monoAmount;
    Smoothed inputGain, outputGain, echoLevel, sustain, tapeAge, wow, flutter, bypassAmount;
    MeterValues meters;
    Smoothed tapeSpeed;
    std::atomic<float> transportPhase { 0.0f };
    std::array<std::atomic<float>, numHeads> fixedHeadSeconds {};
    std::atomic<int> currentProgram { 0 };
    std::array<juce::String, numPrograms> programNames;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProjectTapeGhost60AudioProcessor)
};