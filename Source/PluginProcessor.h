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
    struct TapeChannelState
    {
        std::vector<float> buffer;
        int writeIndex = 0;
        float dcBias = 0.0f;
        uint32_t noiseState = 0x12345678u;
        float driftState = 0.0f;
        float flutterPhase = 0.0f;
        float wowPhase = 0.0f;
        float lpfState = 0.0f;
        float feedbackState = 0.0f;
        std::array<float, numHeads> headDelayOffset { 0.0f, 0.0f, 0.0f };
        std::array<float, numHeads> headWrapFade { 0.0f, 0.0f, 0.0f };
        std::array<float, numHeads> headLastSample { 0.0f, 0.0f, 0.0f };
        std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, numHeads> headTime;
        float envelopeState = 0.0f;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inputGainDb;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGainDb;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> echoLevel;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> sustain;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> tapeAge;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wow;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> flutter;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypass;
    };

    struct Biquad
    {
        void prepareLowShelf (double sampleRate, float freqHz, float gainDb, float q);
        void prepareHighShelf (double sampleRate, float freqHz, float gainDb, float q);
        void prepareLowPass (double sampleRate, float freqHz, float q);
        float process (float x) noexcept;
        void reset() noexcept { x1 = x2 = y1 = y2 = 0.0f; }
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
    };

    struct ChannelDSP
    {
        TapeChannelState state;
        Biquad preEmphasis;
        Biquad postDeEmphasis;
        Biquad headEq[numHeads];
        Biquad outputTone;
    };

    void updateSmoothedTargets();
    void ensureBufferSize();
    static float softClipValve (float x, float drive) noexcept;
    static float saturateTape (float x, float drive, float compression) noexcept;
    static float hermite4 (float ym1, float y0, float y1, float y2, float frac) noexcept;
    float readDelay (const TapeChannelState& s, int channel, double delaySamples) const noexcept;
    float generateNoise (TapeChannelState& s) noexcept;
    float processHead (int headIndex, float input, float feedbackSample, int channelIndex, float age, float speedMod) noexcept;
    void updateFilters (double sampleRate);
    void loadProgramPreset (int programIndex);

    double currentSampleRate = 44100.0;
    int maxBlockSize = 512;
    int bufferLength = 0;
    std::array<ChannelDSP, 2> channels;
    juce::AudioBuffer<float> tempBuffer;
    juce::AudioBuffer<float> tempWetBuffer;
    juce::AudioBuffer<float> tempDryBuffer;
    MeterValues meters;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> tapeSpeed;
    std::atomic<float> transportPhase { 0.0f };
    float fixedHeadSeconds[numHeads] = { 0.0f, 0.0f, 0.0f };
    int currentProgram = 0;
    std::array<juce::String, numPrograms> programNames;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProjectTapeGhost60AudioProcessor)
};