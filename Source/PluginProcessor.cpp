#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr float tiny = 1.0e-20f;
    constexpr int estimatedReferenceHeads = 3;

    // Source-informed first-generation Copicat geometry reconstruction.
    // Electronics & Music Maker (May 1983, p.33) describes the WEM Copicat as
    // using a 15-inch tape loop and three replay heads at approximately 1-inch
    // intervals. The surviving public sources do not state the original Mk I
    // transport speed or the exact record-to-first-playback-head offset.
    // For this fixed reconstruction, the first playback head is placed one
    // documented interval downstream and the nominal transport speed is set to
    // 15 ips (a period professional tape speed, but NOT verified as the Copicat
    // motor speed). Result: 66.67 / 133.33 / 200.00 ms. These are explicit
    // engineering reconstruction values, not factory-certified measurements.
    constexpr float reconstructionTapeSpeedIps = 15.0f;
    constexpr float inchesPerSecondToSeconds = 1.0f / reconstructionTapeSpeedIps;
    constexpr float headSpacingInches = 1.0f;
    constexpr float reconstructedHead1DistanceInches = headSpacingInches;
    constexpr float reconstructedHead2DistanceInches = headSpacingInches * 2.0f;
    constexpr float reconstructedHead3DistanceInches = headSpacingInches * 3.0f;
    constexpr float reconstructedHead1Seconds = reconstructedHead1DistanceInches * inchesPerSecondToSeconds;
    constexpr float reconstructedHead2Seconds = reconstructedHead2DistanceInches * inchesPerSecondToSeconds;
    constexpr float reconstructedHead3Seconds = reconstructedHead3DistanceInches * inchesPerSecondToSeconds;
    constexpr float maxHistoricalSeconds = 1.205f;
    constexpr float emphasisFreqHz = 3200.0f;
    constexpr float emphasisGainDb = 6.0f;
    constexpr float emphasisQ = 0.70710678f;
    constexpr float meterReleaseSeconds = 0.250f;
}

ProjectTapeGhost60AudioProcessor::ProjectTapeGhost60AudioProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    programNames = { "Dry Studio Echo", "Classic Two-Head Pattern", "Valve Warm Repeat", "Worn Machine", "Three-Head Texture" };
}

ProjectTapeGhost60AudioProcessor::~ProjectTapeGhost60AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout ProjectTapeGhost60AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "INPUT", 1 },    "INPUT",    juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "ECHO", 1 },     "ECHO",     juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 35.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "SUSTAIN", 1 },  "SUSTAIN",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 28.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "HEAD 1", 1 },    "HEAD 1",   true));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "HEAD 2", 1 },    "HEAD 2",   false));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "HEAD 3", 1 },    "HEAD 3",   false));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "TAPE AGE", 1 },  "TAPE AGE", juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 18.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "WOW", 1 },       "WOW",      juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 12.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "FLUTTER", 1 },   "FLUTTER",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 8.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "OUTPUT", 1 },    "OUTPUT",   juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "BYPASS", 1 },    "BYPASS",   false));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "VALVE 6BR8", 1 }, "VALVE 6BR8", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 1 TIME", 1 }, "HEAD 1 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 66.67f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 2 TIME", 1 }, "HEAD 2 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 133.33f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 3 TIME", 1 }, "HEAD 3 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 200.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "TEMPO SYNC", 1 }, "TEMPO SYNC", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "TAPE SPEED", 1 }, "TAPE SPEED", juce::NormalisableRange<float> (0.5f, 2.0f, 0.001f), 1.0f));
    return { params.begin(), params.end() };
}

const juce::String ProjectTapeGhost60AudioProcessor::getName() const { return JucePlugin_Name; }
bool ProjectTapeGhost60AudioProcessor::acceptsMidi() const { return false; }
bool ProjectTapeGhost60AudioProcessor::producesMidi() const { return false; }
bool ProjectTapeGhost60AudioProcessor::isMidiEffect() const { return false; }
double ProjectTapeGhost60AudioProcessor::getTailLengthSeconds() const { return 2.0; }
bool ProjectTapeGhost60AudioProcessor::hasEditor() const { return true; }
int ProjectTapeGhost60AudioProcessor::getNumPrograms() { return numPrograms; }
int ProjectTapeGhost60AudioProcessor::getCurrentProgram() { return currentProgram; }
void ProjectTapeGhost60AudioProcessor::setCurrentProgram (int index) { loadProgramPreset (index); }
const juce::String ProjectTapeGhost60AudioProcessor::getProgramName (int index) { return juce::isPositiveAndBelow (index, numPrograms) ? programNames[(size_t) index] : juce::String(); }
void ProjectTapeGhost60AudioProcessor::changeProgramName (int, const juce::String&) {}

bool ProjectTapeGhost60AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::stereo();
}

void ProjectTapeGhost60AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlockExpected)
{
    currentSampleRate = juce::jmax (1.0, sampleRate);
    maxBlockSize = juce::jmax (1, samplesPerBlockExpected);
    bufferLength = (int) std::ceil (currentSampleRate * maxHistoricalSeconds) + maxBlockSize + 8;
    bufferLength = juce::jmax (bufferLength, 4096);

    for (size_t chIdx = 0; chIdx < channels.size(); ++chIdx)
    {
        auto& ch = channels[chIdx];
        ch.state.buffer.assign ((size_t) bufferLength, 0.0f);
        ch.state.writeIndex = 0;
        ch.state.dcBias = tiny;
        ch.state.noiseState = (chIdx == 0) ? 0x12345678u : 0x87654321u;
        ch.state.driftState = 0.0f;
        ch.state.flutterPhase = 0.0f;
        ch.state.wowPhase = 0.0f;
        ch.state.lpfState = 0.0f;
        ch.state.feedbackState = 0.0f;
        ch.state.envelopeState = 0.0f;
        ch.state.inputGain.reset (currentSampleRate, 0.02);
        ch.state.outputGain.reset (currentSampleRate, 0.02);
        ch.state.echoLevel.reset (currentSampleRate, 0.02);
        ch.state.sustain.reset (currentSampleRate, 0.02);
        for (auto& offset : ch.state.headDelayOffset) offset = 0.0f;
        for (auto& fade : ch.state.headWrapFade) fade = 0.0f;
        for (auto& sample : ch.state.headLastSample) sample = 0.0f;
        ch.state.tapeAge.reset (currentSampleRate, 0.02);
        ch.state.wow.reset (currentSampleRate, 0.02);
        ch.state.flutter.reset (currentSampleRate, 0.02);
        ch.state.bypass.reset (currentSampleRate, 0.02);
        ch.preEmphasis.reset();
        ch.postDeEmphasis.reset();
        ch.outputTone.reset();
        for (auto& f : ch.headEq)
            f.reset();
    }

    tempBuffer.setSize (2, juce::jmax (maxBlockSize, 1), false, false, true);
    tempWetBuffer.setSize (2, juce::jmax (maxBlockSize, 1), false, false, true);
    tempDryBuffer.setSize (2, juce::jmax (maxBlockSize, 1), false, false, true);

    fixedHeadSeconds[0] = apvts.getRawParameterValue ("HEAD 1 TIME")->load() * 0.001f;
    fixedHeadSeconds[1] = apvts.getRawParameterValue ("HEAD 2 TIME")->load() * 0.001f;
    fixedHeadSeconds[2] = apvts.getRawParameterValue ("HEAD 3 TIME")->load() * 0.001f;
    for (auto& ch : channels)
        for (int h = 0; h < numHeads; ++h)
        {
            auto& smoothedTime = ch.state.headTime[(size_t) h];
            smoothedTime.reset (currentSampleRate, 0.035);
            smoothedTime.setCurrentAndTargetValue (fixedHeadSeconds[h]);
        }

    tapeSpeed.reset (currentSampleRate, 0.12);
    tapeSpeed.setCurrentAndTargetValue (apvts.getRawParameterValue ("TAPE SPEED")->load());
    updateFilters (currentSampleRate);

    const auto* pInput   = apvts.getRawParameterValue ("INPUT");
    const auto* pEcho    = apvts.getRawParameterValue ("ECHO");
    const auto* pSustain = apvts.getRawParameterValue ("SUSTAIN");
    const auto* pAge     = apvts.getRawParameterValue ("TAPE AGE");
    const auto* pWow     = apvts.getRawParameterValue ("WOW");
    const auto* pFlutter = apvts.getRawParameterValue ("FLUTTER");
    const auto* pOutput  = apvts.getRawParameterValue ("OUTPUT");
    const auto* pBypass  = apvts.getRawParameterValue ("BYPASS");

    for (auto& ch : channels)
    {
        ch.state.inputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
        ch.state.echoLevel.setCurrentAndTargetValue (pEcho->load() * 0.01f);
        ch.state.sustain.setCurrentAndTargetValue (pSustain->load() * 0.01f);
        ch.state.tapeAge.setCurrentAndTargetValue (pAge->load() * 0.01f);
        ch.state.wow.setCurrentAndTargetValue (pWow->load() * 0.01f);
        ch.state.flutter.setCurrentAndTargetValue (pFlutter->load() * 0.01f);
        ch.state.outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
        ch.state.bypass.setCurrentAndTargetValue (pBypass->load());
    }
}

void ProjectTapeGhost60AudioProcessor::releaseResources() {}

void ProjectTapeGhost60AudioProcessor::updateFilters (double sampleRate)
{
    for (int i = 0; i < 2; ++i)
    {
        // Pareja complementaria exacta de preénfasis (+6 dB) y deénfasis (-6 dB) en high-shelf.
        channels[(size_t) i].preEmphasis.prepareHighShelf (sampleRate, emphasisFreqHz, emphasisGainDb, emphasisQ);
        channels[(size_t) i].postDeEmphasis.prepareHighShelf (sampleRate, emphasisFreqHz, -emphasisGainDb, emphasisQ);
        channels[(size_t) i].outputTone.prepareLowPass (sampleRate, 12000.0f, 0.70710678f);
        channels[(size_t) i].headEq[0].prepareLowShelf (sampleRate, 130.0f, 1.0f, 0.7f);
        channels[(size_t) i].headEq[1].prepareLowShelf (sampleRate, 180.0f, 0.8f, 0.7f);
        channels[(size_t) i].headEq[2].prepareLowShelf (sampleRate, 240.0f, 0.6f, 0.7f);
    }
}

void ProjectTapeGhost60AudioProcessor::ensureBufferSize() {}

void ProjectTapeGhost60AudioProcessor::Biquad::prepareLowShelf (double sampleRate, float freqHz, float gainDb, float q)
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * pi * freqHz / (float) sampleRate;
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float sqrtA = std::sqrt (A);
    const float b0n =    A * ((A + 1.0f) - (A - 1.0f) * cw + 2.0f * sqrtA * alpha);
    const float b1n =  2*A * ((A - 1.0f) - (A + 1.0f) * cw);
    const float b2n =    A * ((A + 1.0f) - (A - 1.0f) * cw - 2.0f * sqrtA * alpha);
    const float a0n =        (A + 1.0f) + (A - 1.0f) * cw + 2.0f * sqrtA * alpha;
    const float a1n =   -2.0f * ((A - 1.0f) + (A + 1.0f) * cw);
    const float a2n =        (A + 1.0f) + (A - 1.0f) * cw - 2.0f * sqrtA * alpha;
    b0 = b0n / a0n; b1 = b1n / a0n; b2 = b2n / a0n; a1 = a1n / a0n; a2 = a2n / a0n;
}

void ProjectTapeGhost60AudioProcessor::Biquad::prepareHighShelf (double sampleRate, float freqHz, float gainDb, float q)
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * pi * freqHz / (float) sampleRate;
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float sqrtA = std::sqrt (A);
    const float b0n =    A * ((A + 1.0f) + (A - 1.0f) * cw + 2.0f * sqrtA * alpha);
    const float b1n = -2*A * ((A - 1.0f) + (A + 1.0f) * cw);
    const float b2n =    A * ((A + 1.0f) + (A - 1.0f) * cw - 2.0f * sqrtA * alpha);
    const float a0n =        (A + 1.0f) - (A - 1.0f) * cw + 2.0f * sqrtA * alpha;
    const float a1n =    2.0f * ((A - 1.0f) - (A + 1.0f) * cw);
    const float a2n =        (A + 1.0f) - (A - 1.0f) * cw - 2.0f * sqrtA * alpha;
    b0 = b0n / a0n; b1 = b1n / a0n; b2 = b2n / a0n; a1 = a1n / a0n; a2 = a2n / a0n;
}

void ProjectTapeGhost60AudioProcessor::Biquad::prepareLowPass (double sampleRate, float freqHz, float q)
{
    const float w0 = 2.0f * pi * freqHz / (float) sampleRate;
    const float cw = std::cos (w0);
    const float sw = std::sin (w0);
    const float alpha = sw / (2.0f * q);
    const float b0n = (1.0f - cw) * 0.5f;
    const float b1n = 1.0f - cw;
    const float b2n = (1.0f - cw) * 0.5f;
    const float a0n = 1.0f + alpha;
    const float a1n = -2.0f * cw;
    const float a2n = 1.0f - alpha;
    b0 = b0n / a0n; b1 = b1n / a0n; b2 = b2n / a0n; a1 = a1n / a0n; a2 = a2n / a0n;
}

float ProjectTapeGhost60AudioProcessor::Biquad::process (float x) noexcept
{
    const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return y;
}

float ProjectTapeGhost60AudioProcessor::softClipValve (float x, float drive) noexcept
{
    const float d = juce::jlimit (0.0f, 3.0f, drive);
    // Level-normalised, restrained asymmetric valve curve. The previous cubic
    // curve applied heavy compression even at nominal input level and could
    // make parameter sweeps collapse into an unexpectedly hard, digital sound.
    const float amount = 1.0f + 0.10f * d;
    const float asymmetry = 0.012f * d;
    const float reference = juce::jmax (0.001f, std::tanh (amount + asymmetry));
    return std::tanh (amount * x + asymmetry * x * x) / reference;
}

float ProjectTapeGhost60AudioProcessor::saturateTape (float x, float drive, float compression) noexcept
{
    // Smooth, level-normalised magnetic-style saturation. The small even-order
    // term introduces a restrained asymmetry instead of the hard rational knee
    // that made transients sound clipped and overly digital.
    const float amount = 1.0f + 0.35f * juce::jmax (0.0f, drive)
                               + 0.25f * juce::jmax (0.0f, compression);
    const float asymmetry = 0.018f * juce::jlimit (0.0f, 2.0f, compression);
    const float reference = juce::jmax (0.001f, std::tanh (amount + asymmetry));
    return std::tanh (amount * x + asymmetry * x * x) / reference;
}

float ProjectTapeGhost60AudioProcessor::hermite4 (float ym1, float y0, float y1, float y2, float frac) noexcept
{
    const float c0 = y0;
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

float ProjectTapeGhost60AudioProcessor::readDelay (const TapeChannelState& s, int, double delaySamples) const noexcept
{
    const int len = bufferLength;
    const double readPos = (double) s.writeIndex - delaySamples;
    const int base = (int) std::floor (readPos);
    const float frac = (float) (readPos - std::floor (readPos));
    auto wrap = [len] (int idx) { idx %= len; return idx < 0 ? idx + len : idx; };
    const float ym1 = s.buffer[(size_t) wrap (base - 1)];
    const float y0  = s.buffer[(size_t) wrap (base + 0)];
    const float y1  = s.buffer[(size_t) wrap (base + 1)];
    const float y2  = s.buffer[(size_t) wrap (base + 2)];
    return hermite4 (ym1, y0, y1, y2, frac);
}

float ProjectTapeGhost60AudioProcessor::generateNoise (TapeChannelState& s) noexcept
{
    // Xorshift32 entero determinista (evita overflow float, std::fmod y std::abs).
    uint32_t state = s.noiseState;
    if (state == 0u)
        state = 0x6D2B79F5u;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    s.noiseState = state;

    const float u = static_cast<float> (state >> 8) * (1.0f / 8388608.0f) - 1.0f;
    // Tape hiss is broadband/high-frequency noise, not low-frequency rumble.
    // A one-pole high-pass removes DC/slow drift while retaining a soft noise bed.
    s.lpfState = 0.995f * s.lpfState + 0.005f * u;
    return (u - s.lpfState) * 2.5f;
}

float ProjectTapeGhost60AudioProcessor::processHead (int headIndex, float /*input*/, float feedbackSample, int channelIndex, float age, float speedRatio) noexcept
{
    auto& ch = channels[(size_t) channelIndex];
    auto& s = ch.state;

    const float headSeconds = s.headTime[(size_t) headIndex].getNextValue();
    const float wowDepth = 0.0008f + 0.0050f * ch.state.wow.getCurrentValue();
    const float flutterDepth = 0.0002f + 0.0022f * ch.state.flutter.getCurrentValue();
    const float wowSamples = wowDepth * std::sin (s.wowPhase + 0.17f * headIndex) * (float) currentSampleRate;
    const float flutterSamples = (0.1f * flutterDepth) * std::sin (s.flutterPhase + 0.37f * headIndex) * (float) currentSampleRate;
    const float baseDelay = (float) (currentSampleRate * headSeconds);
    float delaySamples = baseDelay + s.headDelayOffset[(size_t) headIndex] + wowSamples + flutterSamples;
    const float maxDelay = (float) (bufferLength - 4);
    bool crossedBufferSeam = false;
    if (delaySamples < 1.0f)
    {
        delaySamples += maxDelay;
        s.headDelayOffset[(size_t) headIndex] += maxDelay;
        crossedBufferSeam = true;
    }
    else if (delaySamples > maxDelay)
    {
        delaySamples -= maxDelay;
        s.headDelayOffset[(size_t) headIndex] -= maxDelay;
        crossedBufferSeam = true;
    }
    float delayed = readDelay (s, channelIndex, (double) delaySamples);
    auto& seamFade = s.headWrapFade[(size_t) headIndex];
    if (crossedBufferSeam)
        seamFade = 1.0f;
    if (seamFade > 0.0f)
    {
        // 5 ms seam crossfade prevents a discontinuity when the virtual tape
        // loop wraps during a large varispeed change.
        delayed = s.headLastSample[(size_t) headIndex] * seamFade + delayed * (1.0f - seamFade);
        seamFade = juce::jmax (0.0f, seamFade - 1.0f / (0.005f * (float) currentSampleRate));
    }
    s.headLastSample[(size_t) headIndex] = delayed;
    // A moving playback head reads the recorded loop at the tape transport rate.
    // The accumulated fractional offset creates the continuous Doppler/pitch glide
    // heard when the user changes tape speed, rather than merely changing echo time.
    const float readRate = juce::jlimit (0.5f, 2.0f, speedRatio * (1.0f + s.driftState));
    s.headDelayOffset[(size_t) headIndex] += 1.0f - readRate;
    if (s.headDelayOffset[(size_t) headIndex] > maxDelay) s.headDelayOffset[(size_t) headIndex] -= maxDelay;
    else if (s.headDelayOffset[(size_t) headIndex] < -maxDelay) s.headDelayOffset[(size_t) headIndex] += maxDelay;
    // Feedback is injected once at the record head. Adding another 25% here
    // created a second hidden feedback path and made high SUSTAIN unpredictable.
    float head = delayed;
    head = ch.headEq[(size_t) headIndex].process (head);
    const float ageLoss = 1.0f / (1.0f + 0.020f * (1.0f + age));
    return head * ageLoss;
}

void ProjectTapeGhost60AudioProcessor::updateSmoothedTargets()
{
    const auto* pInput = apvts.getRawParameterValue ("INPUT");
    const auto* pEcho = apvts.getRawParameterValue ("ECHO");
    const auto* pSustain = apvts.getRawParameterValue ("SUSTAIN");
    const auto* pAge = apvts.getRawParameterValue ("TAPE AGE");
    const auto* pWow = apvts.getRawParameterValue ("WOW");
    const auto* pFlutter = apvts.getRawParameterValue ("FLUTTER");
    const auto* pOutput = apvts.getRawParameterValue ("OUTPUT");
    const auto* pBypass = apvts.getRawParameterValue ("BYPASS");

    for (auto& ch : channels)
    {
        ch.state.inputGain.setTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
        ch.state.echoLevel.setTargetValue (pEcho->load() * 0.01f);
        ch.state.sustain.setTargetValue (pSustain->load() * 0.01f);
        ch.state.tapeAge.setTargetValue (pAge->load() * 0.01f);
        ch.state.wow.setTargetValue (pWow->load() * 0.01f);
        ch.state.flutter.setTargetValue (pFlutter->load() * 0.01f);
        ch.state.outputGain.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
        ch.state.bypass.setTargetValue (pBypass->load());
    }
}

std::array<float, ProjectTapeGhost60AudioProcessor::numHeads> ProjectTapeGhost60AudioProcessor::getHeadPositionsSeconds() const noexcept
{
    return { fixedHeadSeconds[0], fixedHeadSeconds[1], fixedHeadSeconds[2] };
}

std::array<bool, ProjectTapeGhost60AudioProcessor::numHeads> ProjectTapeGhost60AudioProcessor::getHeadEnableStates() const noexcept
{
    return {
        apvts.getRawParameterValue ("HEAD 1")->load() > 0.5f,
        apvts.getRawParameterValue ("HEAD 2")->load() > 0.5f,
        apvts.getRawParameterValue ("HEAD 3")->load() > 0.5f
    };
}

float ProjectTapeGhost60AudioProcessor::getTransportPhase() const noexcept { return transportPhase.load (std::memory_order_relaxed); }
float ProjectTapeGhost60AudioProcessor::getWowModDepth() const noexcept { return apvts.getRawParameterValue ("WOW")->load() * 0.01f; }
float ProjectTapeGhost60AudioProcessor::getFlutterModDepth() const noexcept { return apvts.getRawParameterValue ("FLUTTER")->load() * 0.01f; }
const ProjectTapeGhost60AudioProcessor::MeterValues& ProjectTapeGhost60AudioProcessor::getMeters() const noexcept { return meters; }

void ProjectTapeGhost60AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const bool tempoSync = apvts.getRawParameterValue ("TEMPO SYNC")->load (std::memory_order_relaxed) > 0.5f;
    const bool use6BR8 = apvts.getRawParameterValue ("VALVE 6BR8")->load (std::memory_order_relaxed) > 0.5f;
    const float valveDrive = use6BR8 ? 0.72f : 0.88f;
    const float valveBias = use6BR8 ? 0.018f : 0.035f;
    double hostBpm = 120.0;
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto bpm = position->getBpm())
                hostBpm = juce::jlimit (20.0, 400.0, *bpm);
    const char* timeIds[3] = { "HEAD 1 TIME", "HEAD 2 TIME", "HEAD 3 TIME" };
    for (int h = 0; h < numHeads; ++h)
    {
        const double freeSeconds = apvts.getRawParameterValue (timeIds[h])->load (std::memory_order_relaxed) * 0.001;
        fixedHeadSeconds[h] = (float) (tempoSync ? freeSeconds * 120.0 / hostBpm : freeSeconds);
        for (auto& ch : channels)
            ch.state.headTime[(size_t) h].setTargetValue (fixedHeadSeconds[h]);
    }
    if (numSamples <= 0 || bufferLength <= 4)
        return;

    updateSmoothedTargets();
    tapeSpeed.setTargetValue (apvts.getRawParameterValue ("TAPE SPEED")->load (std::memory_order_relaxed));

    const auto headEnable = getHeadEnableStates();
    const float headMask = (headEnable[0] ? 1.0f : 0.0f) + (headEnable[1] ? 1.0f : 0.0f) + (headEnable[2] ? 1.0f : 0.0f);
    const float headScale = headMask > 0.0f ? 1.0f / headMask : 0.0f;
    const float sr = (float) juce::jmax (1.0, currentSampleRate);
    const float fbAlpha = 1.0f - std::exp (-2.0f * pi * 3500.0f / sr);
    const float envAttack  = 1.0f - std::exp (-1.0f / (0.008f * sr));
    const float envRelease = 1.0f - std::exp (-1.0f / (0.120f * sr));
    const float meterRelease = std::exp (-1.0f / (meterReleaseSeconds * sr));

    const bool canUseTempDry = tempDryBuffer.getNumSamples() >= numSamples;
    const bool canUseTempWet = tempWetBuffer.getNumSamples() >= numSamples;
    for (int ch = 0; ch < 2; ++ch)
    {
        if (canUseTempDry)
        {
            if (buffer.getNumChannels() > ch)
                tempDryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
            else
                tempDryBuffer.clear (ch, 0, numSamples);
        }

        if (canUseTempWet)
            tempWetBuffer.clear (ch, 0, numSamples);
    }

    float phase = transportPhase.load (std::memory_order_relaxed);
    float peakInL  = meters.inputL.load  (std::memory_order_relaxed);
    float peakInR  = meters.inputR.load  (std::memory_order_relaxed);
    float peakOutL = meters.outputL.load (std::memory_order_relaxed);
    float peakOutR = meters.outputR.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        phase += 1.0f / sr;
        const float currentTapeSpeed = tapeSpeed.getNextValue();
        if (phase > 1.0f)
            phase -= 1.0f;

        const float fbPrevL = channels[0].state.feedbackState;
        const float fbPrevR = channels[1].state.feedbackState;

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& dsp = channels[(size_t) ch];
            auto& s = dsp.state;

            const float in = buffer.getNumChannels() > ch ? buffer.getSample (ch, i) : 0.0f;
            const float dry = in;
            const float inAbs = std::abs (in);
            if (ch == 0)
                peakInL = juce::jmax (inAbs, peakInL * meterRelease);
            else
                peakInR = juce::jmax (inAbs, peakInR * meterRelease);

            // Gains are converted from dB once per block in updateSmoothedTargets;
            // the audio loop only advances linear smoothers (no per-sample pow()).
            const float inGain = s.inputGain.getNextValue();
            const float outGain = s.outputGain.getNextValue();
            const float echo = s.echoLevel.getNextValue();
            const float sustain = s.sustain.getNextValue();
            const float age = s.tapeAge.getNextValue();
            const float wow = s.wow.getNextValue();
            const float flutter = s.flutter.getNextValue();
            const float bypass = s.bypass.getNextValue();

            s.wowPhase += 2.0f * pi * (0.25f + 0.55f * wow) / sr;
            s.flutterPhase += 2.0f * pi * (4.0f + 8.0f * flutter) / sr;
            s.driftState = 0.9999f * s.driftState + 0.0001f * ((generateNoise (s) * 0.0002f) + (wow * 0.0004f));

            float x = dry * inGain;
            x = softClipValve (x + valveBias, (0.8f + 1.8f * inGain) * valveDrive) - valveBias;
            x = dsp.preEmphasis.process (x);

            const float absX = std::abs (x);
            const float envCoeff = absX > s.envelopeState ? envAttack : envRelease;
            s.envelopeState += envCoeff * (absX - s.envelopeState);
            const float dynComp = juce::jlimit (0.0f, 1.0f, s.envelopeState * (0.35f + 0.65f * sustain));

            x = saturateTape (x, 0.25f + 1.3f * sustain, 0.1f + 1.2f * age + 0.5f * dynComp) / (1.0f + 0.25f * dynComp);
            x = softClipValve (x + valveBias, (0.4f + 1.0f * sustain) * valveDrive) - valveBias;

            // Zero SUSTAIN now means zero regeneration; maximum approaches the
            // controlled self-oscillation region of a tape echo.
            const float fb = 0.985f * sustain * sustain * (3.0f - 2.0f * sustain);
            const float ownFb   = (ch == 0) ? fbPrevL : fbPrevR;
            const float crossFb = (ch == 0) ? fbPrevR : fbPrevL;
            const float regeneration = (0.94f * ownFb + 0.06f * crossFb) * fb;
            float record = x + regeneration;
            record = saturateTape (record, 0.45f + 1.4f * sustain, 0.15f + 1.4f * age + 0.4f * dynComp);
            record = softClipValve (record + valveBias, (0.7f + 1.5f * age) * valveDrive) - valveBias;

            const int writeIndex = s.writeIndex;
            s.buffer[(size_t) writeIndex] = record + tiny;

            float heads = 0.0f;
            if (headEnable[0]) heads += processHead (0, record, regeneration, ch, age, currentTapeSpeed);
            if (headEnable[1]) heads += processHead (1, record, regeneration, ch, age, currentTapeSpeed);
            if (headEnable[2]) heads += processHead (2, record, regeneration, ch, age, currentTapeSpeed);
            heads *= headScale;

            // Deénfasis aplicado una única vez sobre la suma de cabezales para evitar corrupción
            // de estado en combinaciones multi-cabezal y compensar exactamente el preénfasis.
            const float headsDeEmph = dsp.postDeEmphasis.process (heads);

            float noise = generateNoise (s) * (0.0015f + 0.010f * age);
            noise += generateNoise (s) * (0.0008f + 0.004f * age);

            float wet = headsDeEmph + noise;
            wet = dsp.outputTone.process (wet);
            wet = softClipValve (wet, 0.15f + 0.8f * age);

            // ECHO controla exclusivamente el retorno procesado; OUTPUT actúa en la ruta procesada.
            const float processed = (dry + wet * echo) * outGain;

            // BYPASS devuelve la señal original intacta (unity gain, sin clicks).
            const float out = dry + (processed - dry) * (1.0f - bypass);

            if (buffer.getNumChannels() > ch)
                buffer.setSample (ch, i, out);
            if (canUseTempWet)
                tempWetBuffer.setSample (ch, i, wet);

            const float outAbs = std::abs (out);
            if (ch == 0)
                peakOutL = juce::jmax (outAbs, peakOutL * meterRelease);
            else
                peakOutR = juce::jmax (outAbs, peakOutR * meterRelease);

            // Mantener la cola de realimentación viva durante bypass para continuidad al reactivar.
            const float fbTarget = juce::jlimit (-1.0f, 1.0f, headsDeEmph);
            s.feedbackState += fbAlpha * (fbTarget - s.feedbackState);
            s.writeIndex = (s.writeIndex + 1) % bufferLength;
        }
    }

    meters.inputL.store  (peakInL,  std::memory_order_relaxed);
    meters.inputR.store  (peakInR,  std::memory_order_relaxed);
    meters.outputL.store (peakOutL, std::memory_order_relaxed);
    meters.outputR.store (peakOutR, std::memory_order_relaxed);
    transportPhase.store (phase,    std::memory_order_relaxed);
}

void ProjectTapeGhost60AudioProcessor::loadProgramPreset (int programIndex)
{
    if (! juce::isPositiveAndBelow (programIndex, numPrograms))
        return;

    currentProgram = programIndex;

    auto set = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };

    switch (programIndex)
    {
        case 0: set ("INPUT", 0.0f); set ("ECHO", 22.0f); set ("SUSTAIN", 16.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 0.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 8.0f); set ("WOW", 4.0f); set ("FLUTTER", 2.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); break;
        case 1: set ("INPUT", 1.5f); set ("ECHO", 38.0f); set ("SUSTAIN", 26.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 16.0f); set ("WOW", 10.0f); set ("FLUTTER", 8.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); break;
        case 2: set ("INPUT", 4.0f); set ("ECHO", 44.0f); set ("SUSTAIN", 40.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 12.0f); set ("WOW", 10.0f); set ("FLUTTER", 6.0f); set ("OUTPUT", 1.0f); set ("BYPASS", 0.0f); break;
        case 3: set ("INPUT", 2.0f); set ("ECHO", 30.0f); set ("SUSTAIN", 34.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 1.0f); set ("TAPE AGE", 65.0f); set ("WOW", 16.0f); set ("FLUTTER", 12.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); break;
        case 4: set ("INPUT", 1.0f); set ("ECHO", 42.0f); set ("SUSTAIN", 35.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 1.0f); set ("TAPE AGE", 18.0f); set ("WOW", 8.0f); set ("FLUTTER", 10.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); break;
        default: break;
    }
}

void ProjectTapeGhost60AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ProjectTapeGhost60AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        if (tree.isValid())
        {
            if (tree.hasProperty ("currentProgram"))
            {
                const int savedProgram = static_cast<int> (tree.getProperty ("currentProgram"));
                if (juce::isPositiveAndBelow (savedProgram, numPrograms))
                    currentProgram = savedProgram;
            }
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* ProjectTapeGhost60AudioProcessor::createEditor() { return new ProjectTapeGhost60AudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ProjectTapeGhost60AudioProcessor();
}