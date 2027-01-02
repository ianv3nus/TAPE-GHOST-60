#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr float tiny = 1.0e-20f;
    constexpr int estimatedReferenceHeads = 3;

    // Head 1 at 104.5 ms was measured from one recording of a valve unit; heads 2
    // and 3 are extrapolated from equal head spacing (estimates, see README).
    constexpr float maxHistoricalSeconds = 6.6f;    // one full loop at half speed, plus margin
    constexpr float loopSeconds = 3.2f;             // 24 inch loop at 7.5 ips
    constexpr float emphasisFreqHz = 3000.0f;
    constexpr float emphasisGainDb = 7.0f;
    constexpr float meterReleaseSeconds = 0.250f;
}

ProjectTapeGhost60AudioProcessor::ProjectTapeGhost60AudioProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::mono(), true)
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
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "INPUT 1", 1 }, "INPUT 1", false)); // on = high-gain jack
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "VALVE 6BR8", 1 }, "VALVE 6BR8", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 1 TIME", 1 }, "HEAD 1 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 110.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 2 TIME", 1 }, "HEAD 2 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 230.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "HEAD 3 TIME", 1 }, "HEAD 3 TIME", juce::NormalisableRange<float> (25.0f, 1200.0f, 0.1f), 350.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "TEMPO SYNC", 1 }, "TEMPO SYNC", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "TAPE SPEED", 1 }, "TAPE SPEED", juce::NormalisableRange<float> (0.5f, 2.0f, 0.001f), 1.0f));
    // Historic: fixed head positions and motor speed, no tempo sync.
    params.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "HISTORIC", 1 }, "HISTORIC", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "MIX", 1 }, "MIX", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    juce::StringArray figures;
    for (const char* f : { "1/1", "1/2", "1/4", "1/8", "1/16" })
        for (const char* kind : { "", " P", " T" }) // puntillo, tresillo
            figures.add (juce::String (f) + kind);
    for (int n = 1; n <= 3; ++n)
    {
        const auto head = "HEAD " + juce::String (n);
        params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { head + " LEVEL", 1 }, head + " LEVEL", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { head + " DIV", 1 }, head + " DIV", figures, n == 1 ? 12 : n == 2 ? 9 : 10));
    }
    for (const char* id : { "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN" })
        params.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, id, juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    return { params.begin(), params.end() };
}

const juce::String ProjectTapeGhost60AudioProcessor::getName() const { return JucePlugin_Name; }
bool ProjectTapeGhost60AudioProcessor::acceptsMidi() const { return false; }
bool ProjectTapeGhost60AudioProcessor::producesMidi() const { return false; }
bool ProjectTapeGhost60AudioProcessor::isMidiEffect() const { return false; }
double ProjectTapeGhost60AudioProcessor::getTailLengthSeconds() const { return 8.0; }
bool ProjectTapeGhost60AudioProcessor::hasEditor() const { return true; }
int ProjectTapeGhost60AudioProcessor::getNumPrograms() { return numPrograms; }
int ProjectTapeGhost60AudioProcessor::getCurrentProgram() { return currentProgram.load(); }
void ProjectTapeGhost60AudioProcessor::setCurrentProgram (int index) { loadProgramPreset (index); }
const juce::String ProjectTapeGhost60AudioProcessor::getProgramName (int index) { return juce::isPositiveAndBelow (index, numPrograms) ? programNames[(size_t) index] : juce::String(); }
void ProjectTapeGhost60AudioProcessor::changeProgramName (int, const juce::String&) {}

bool ProjectTapeGhost60AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo();
}

void ProjectTapeGhost60AudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = juce::jmax (1.0, sampleRate);
    // Power-of-two ring buffer allows index wrapping with a cheap bit mask.
    int ringSize = 4096;
    while (ringSize < (int) std::ceil (currentSampleRate * maxHistoricalSeconds) + 8) ringSize <<= 1;
    bufferLength = ringSize;
    loopLength = (int) (currentSampleRate * loopSeconds);
    for (auto& tape : tapes)
        tape.buffer.assign ((size_t) bufferLength, 0.0f);
    resetTape();
    updateFilters (currentSampleRate);

    for (auto* v : { &inputGain, &outputGain, &echoLevel, &sustain, &tapeAge, &wow, &flutter, &bypassAmount, &valveAmount, &monoAmount })
        v->reset (currentSampleRate, 0.03);
    updateSmoothedTargets();
    for (auto* v : { &inputGain, &outputGain, &echoLevel, &sustain, &tapeAge, &wow, &flutter, &bypassAmount, &valveAmount, &monoAmount })
        v->setCurrentAndTargetValue (v->getTargetValue()); // no fade on load
    const char* panIds[numHeads] = { "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN" };
    for (int h = 0; h < numHeads; ++h)
    {
        headPan[(size_t) h].reset (currentSampleRate, 0.03);
        headPan[(size_t) h].setCurrentAndTargetValue (apvts.getRawParameterValue (panIds[h])->load() * 0.01f);
    }
    for (int h = 0; h < numHeads; ++h)
    {
        headGain[(size_t) h].reset (currentSampleRate, 0.02);
        headGain[(size_t) h].setCurrentAndTargetValue (getHeadEnableStates()[(size_t) h] ? 1.0f : 0.0f);
    }
    for (auto* v : { &valveAmount })
        v->setCurrentAndTargetValue (v->getTargetValue());

    const char* timeIds[numHeads] = { "HEAD 1 TIME", "HEAD 2 TIME", "HEAD 3 TIME" };
    for (int h = 0; h < numHeads; ++h)
    {
        const float seconds = apvts.getRawParameterValue (timeIds[h])->load() * 0.001f;
        fixedHeadSeconds[(size_t) h].store (seconds);
        headTime[(size_t) h].reset (currentSampleRate, 0.25);
        headTime[(size_t) h].setCurrentAndTargetValue (seconds);
    }
    // A motor does not change speed instantly.
    tapeSpeed.reset (currentSampleRate, 0.35);
    tapeSpeed.setCurrentAndTargetValue (apvts.getRawParameterValue ("TAPE SPEED")->load());
}

void ProjectTapeGhost60AudioProcessor::resetTape()
{
    uint32_t seed = 0x12345678u;
    for (auto& tape : tapes)
    {
        std::fill (tape.buffer.begin(), tape.buffer.end(), 0.0f);
        tape.writeIndex = 0;
        tape.loopPosition = 0.0;
        tape.dropTarget = tape.dropDepth = tape.dropLow = tape.comboLow = 0.0f;
        tape.dropCountdown = 0;
        for (auto* st : { &tape.preamp, &tape.preamp2, &tape.magnetic, &tape.replayValve, &tape.dryValve, &tape.inputValve }) st->reset();
        for (auto* f : { &tape.dryLowCut, &tape.dryBody, &tape.dryTop, &tape.vocal }) f->reset();
        tape.sag = 0.0f;
        for (auto* f : { &tape.sideBump, &tape.sideCut, &tape.sideLoss, &tape.sideVocal }) f->reset();
        tape.sideDc.reset();
        tape.sidePrevious = 0.0f;
        tape.preampDc.reset(); tape.replayDc.reset();
        for (auto* f : { &tape.recordEmphasis, &tape.recordDeEmphasis, &tape.headBump, &tape.lowCut, &tape.headLoss }) f->reset();
        tape.headLowPass.fill (0.0f);
        tape.scrape = tape.scrapeSlow = tape.presLow = tape.presHigh = tape.fbLow = tape.fbHigh = tape.hissLow = tape.hissHigh = tape.drift = tape.driftSmooth = tape.feedback = 0.0f;
        tape.wowPhase = tape.wowPhase2 = tape.flutterPhase = tape.flutterPhase2 = 0.0;
        tape.noiseState = seed;
        seed = 0x9e3779b9u; // independent hiss on the second track
    }
}

void ProjectTapeGhost60AudioProcessor::releaseResources() {}

void ProjectTapeGhost60AudioProcessor::updateFilters (double sampleRate)
{
    for (auto& tape : tapes)
    {
        // Treble is boosted into the tape and cut by the exact inverse, so it saturates first.
        tape.recordEmphasis.prepareHighShelf (sampleRate, emphasisFreqHz, emphasisGainDb, 0.70710678f);
        tape.recordDeEmphasis.makeInverseOf (tape.recordEmphasis);
        // Replay side, inside the feedback loop: every repeat passes through it again.
        tape.headBump.preparePeak (sampleRate, 140.0f, 1.5f, 0.8f);
        tape.lowCut.prepareRC (sampleRate, 120.0f, true);
        tape.headLoss.prepareRC (sampleRate, 2500.0f, false);
        // Outside the loop, so that it does not build up with every repeat.
        tape.vocal.preparePeak (sampleRate, 900.0f, 2.5f, 1.2f);
        tape.sideBump.preparePeak (sampleRate, 140.0f, 1.5f, 0.8f);
        tape.sideCut.prepareRC (sampleRate, 120.0f, true);
        tape.sideLoss.prepareRC (sampleRate, 2500.0f, false);
        tape.sideVocal.preparePeak (sampleRate, 900.0f, 2.5f, 1.2f);
        // Direct signal through the input valve.
        tape.dryLowCut.prepareRC (sampleRate, 32.0f, true);
        tape.dryBody.preparePeak (sampleRate, 250.0f, 2.0f, 1.0f);
        tape.dryTop.prepareRC (sampleRate, 7000.0f, false);
    }
}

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

void ProjectTapeGhost60AudioProcessor::Biquad::prepareHighPass (double sampleRate, float freqHz, float q)
{
    const float w0 = 2.0f * pi * freqHz / (float) sampleRate;
    const float cw = std::cos (w0), alpha = std::sin (w0) / (2.0f * q), a0 = 1.0f + alpha;
    b0 = (1.0f + cw) * 0.5f / a0; b1 = -(1.0f + cw) / a0; b2 = b0;
    a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
}

void ProjectTapeGhost60AudioProcessor::Biquad::prepareRC (double sampleRate, float freqHz, bool highPass)
{
    const float k = std::tan (pi * juce::jmin (freqHz, 0.45f * (float) sampleRate) / (float) sampleRate);
    b0 = (highPass ? 1.0f : k) / (1.0f + k);
    b1 = highPass ? -b0 : b0;
    a1 = (k - 1.0f) / (k + 1.0f);
    b2 = a2 = 0.0f;
}

void ProjectTapeGhost60AudioProcessor::Biquad::preparePeak (double sampleRate, float freqHz, float gainDb, float q)
{
    const float A = std::pow (10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * pi * freqHz / (float) sampleRate;
    const float cw = std::cos (w0), alpha = std::sin (w0) / (2.0f * q), a0 = 1.0f + alpha / A;
    b0 = (1.0f + alpha * A) / a0; b1 = -2.0f * cw / a0; b2 = (1.0f - alpha * A) / a0;
    a1 = b1; a2 = (1.0f - alpha / A) / a0;
}

void ProjectTapeGhost60AudioProcessor::Biquad::makeInverseOf (const Biquad& o) noexcept
{
    b0 = 1.0f / o.b0; b1 = o.a1 / o.b0; b2 = o.a2 / o.b0;
    a1 = o.b1 / o.b0; a2 = o.b2 / o.b0;
}

float ProjectTapeGhost60AudioProcessor::Biquad::process (float x) noexcept
{
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

float ProjectTapeGhost60AudioProcessor::Saturator::process (float x, float drive, float bias) noexcept
{
    // f(x) = (tanh (k (x + b)) - tanh (k b)) / (k (1 - tanh^2 (k b))), so f'(0) = 1.
    // The bias gives the even harmonics of a single-ended valve stage.
    const float u = drive * (x + bias), v = drive * (previous + bias);
    const float offset = std::tanh (drive * bias);
    previous = x;
    // ln cosh(u), written so that it does not overflow.
    const auto lnCosh = [] (float z) { const float m = std::abs (z); return m + std::log1p (std::exp (-2.0f * m)) - 0.69314718f; };
    const float shaped = std::abs (u - v) > 1.0e-2f ? (lnCosh (u) - lnCosh (v)) / (u - v)
                                                    : std::tanh (0.5f * (u + v));
    return (shaped - offset) / (drive * (1.0f - offset * offset));
}

float ProjectTapeGhost60AudioProcessor::hermite4 (float ym1, float y0, float y1, float y2, float frac) noexcept
{
    const float c0 = y0;
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

float ProjectTapeGhost60AudioProcessor::readDelay (const Tape& tape, double delaySamples) const noexcept
{
    const int mask = bufferLength - 1;
    const double readPos = (double) tape.writeIndex - delaySamples;
    const double whole = std::floor (readPos);
    const int base = (int) whole;
    const float frac = (float) (readPos - whole);
    return hermite4 (tape.buffer[(size_t) ((base - 1) & mask)], tape.buffer[(size_t) (base & mask)],
                     tape.buffer[(size_t) ((base + 1) & mask)], tape.buffer[(size_t) ((base + 2) & mask)], frac);
}

float ProjectTapeGhost60AudioProcessor::whiteNoise (Tape& tape) noexcept
{
    uint32_t state = tape.noiseState;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    tape.noiseState = state;
    return static_cast<float> (state >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

void ProjectTapeGhost60AudioProcessor::updateSmoothedTargets()
{
    const auto value = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    inputGain.setTargetValue (juce::Decibels::decibelsToGain (value ("INPUT")));
    echoLevel.setTargetValue (value ("ECHO") * 0.01f);
    sustain.setTargetValue (value ("SUSTAIN") * 0.01f);
    tapeAge.setTargetValue (value ("TAPE AGE") * 0.01f);
    wow.setTargetValue (value ("WOW") * 0.01f);
    flutter.setTargetValue (value ("FLUTTER") * 0.01f);
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (value ("OUTPUT")));
    bypassAmount.setTargetValue (value ("BYPASS"));
    // The machine is mono in every mode: stereo comes only from panning the heads.
    monoAmount.setTargetValue (1.0f);
    valveAmount.setTargetValue (value ("VALVE 6BR8") > 0.5f ? 1.0f : 0.0f);
}

std::array<float, ProjectTapeGhost60AudioProcessor::numHeads> ProjectTapeGhost60AudioProcessor::getHeadPositionsSeconds() const noexcept
{
    return { fixedHeadSeconds[0].load(), fixedHeadSeconds[1].load(), fixedHeadSeconds[2].load() };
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
    const bool historic = apvts.getRawParameterValue ("HISTORIC")->load (std::memory_order_relaxed) > 0.5f;
    const bool tempoSync = apvts.getRawParameterValue ("TEMPO SYNC")->load (std::memory_order_relaxed) > 0.5f;
    constexpr double historicSeconds[numHeads] = { 0.110, 0.230, 0.350 };
    double hostBpm = 120.0;
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto bpm = position->getBpm())
                hostBpm = juce::jlimit (20.0, 400.0, *bpm);
    const char* divIds[numHeads] = { "HEAD 1 DIV", "HEAD 2 DIV", "HEAD 3 DIV" };
    const char* levelIds[numHeads] = { "HEAD 1 LEVEL", "HEAD 2 LEVEL", "HEAD 3 LEVEL" };
    const char* timeIds[numHeads] = { "HEAD 1 TIME", "HEAD 2 TIME", "HEAD 3 TIME" };
    for (int h = 0; h < numHeads; ++h)
    {
        const double freeSeconds = historic ? historicSeconds[h]
                                                 : apvts.getRawParameterValue (timeIds[h])->load (std::memory_order_relaxed) * 0.001;
        const int figure = juce::roundToInt (apvts.getRawParameterValue (divIds[h])->load());
        const double beats = (4.0 / (double) (1 << (figure / 3))) * (figure % 3 == 1 ? 1.5 : figure % 3 == 2 ? 2.0 / 3.0 : 1.0);
        const float seconds = (float) (tempoSync ? juce::jmin (4.0, beats * 60.0 / hostBpm) : freeSeconds);
        fixedHeadSeconds[(size_t) h].store (seconds, std::memory_order_relaxed);
        headTime[(size_t) h].setTargetValue (seconds);
    }
    if (numSamples <= 0 || bufferLength <= 4 || buffer.getNumChannels() < 1)
        return;

    updateSmoothedTargets();
    tapeSpeed.setTargetValue (historic || tempoSync ? 1.0f : apvts.getRawParameterValue ("TAPE SPEED")->load (std::memory_order_relaxed));

    const auto headEnable = getHeadEnableStates();
    for (int h = 0; h < numHeads; ++h)
        headGain[(size_t) h].setTargetValue (headEnable[(size_t) h]
            ? 0.01f * apvts.getRawParameterValue (levelIds[h])->load() : 0.0f);
    const float mix = 0.01f * apvts.getRawParameterValue ("MIX")->load();
    const char* panIds[numHeads] = { "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN" };
    for (int h = 0; h < numHeads; ++h)
        headPan[(size_t) h].setTargetValue (apvts.getRawParameterValue (panIds[h])->load (std::memory_order_relaxed) * 0.01f);
    const float sr = (float) currentSampleRate;
    const float dcCoeff = 1.0f - 2.0f * pi * 15.0f / sr;
    const float hissLowCoeff = 1.0f - std::exp (-2.0f * pi * 5500.0f / sr);
    const float hissHighCoeff = 1.0f - std::exp (-2.0f * pi * 300.0f / sr);
    const float driftCoeff = 1.0f - std::exp (-2.0f * pi * 0.6f / sr);
    const float scrapeCoeff = 1.0f - std::exp (-2.0f * pi * 7.0f / sr);
    const float scrapeSlowCoeff = 1.0f - std::exp (-2.0f * pi * 2.0f / sr);
    const float meterRelease = std::exp (-1.0f / (meterReleaseSeconds * sr));
    const float jointLength = 0.014f * sr;
    const float recordCoeff = 1.0f - 2.0f * pi * 33.0f / sr;
    const float sagAttack = 1.0f - std::exp (-1.0f / (0.005f * sr));
    const float sagRelease = 1.0f - std::exp (-1.0f / (0.120f * sr));
    const float jerkLength = 0.040f * sr;
    const float dropSmooth = 1.0f - std::exp (-1.0f / (0.020f * sr));
    const float dropLowCoeff = 1.0f - std::exp (-2.0f * pi * 1200.0f / sr);
    const float comboLowCoeff = 1.0f - std::exp (-2.0f * pi * 1800.0f / sr);

    // Replay treble depends on tape wear; each head sits a little differently.
    const float age0 = tapeAge.getCurrentValue();
    std::array<float, numHeads> headCoeff {};
    const float headCutoff[numHeads] = { 6800.0f, 6100.0f, 5500.0f };
    for (int h = 0; h < numHeads; ++h)
        headCoeff[(size_t) h] = 1.0f - std::exp (-2.0f * pi * headCutoff[h] * (1.0f - 0.55f * age0) / sr);

    const auto advance = [sr] (double& phase, double hz)
    {
        phase += juce::MathConstants<double>::twoPi * hz / sr;
        if (phase >= juce::MathConstants<double>::twoPi) phase -= juce::MathConstants<double>::twoPi;
        return (float) std::sin (phase);
    };

    // Every pass round the loop loses treble and bass, more so on worn tape.
    const float fbLowCoeff = 1.0f - std::exp (-2.0f * pi * (5500.0f - 2400.0f * age0) / sr);
    const float fbHighCoeff = 1.0f - std::exp (-2.0f * pi * 140.0f / sr);

    float phase = transportPhase.load (std::memory_order_relaxed);
    float peakInL  = meters.inputL.load  (std::memory_order_relaxed);
    float peakInR  = meters.inputR.load  (std::memory_order_relaxed);
    float peakOutL = meters.outputL.load (std::memory_order_relaxed);
    float peakOutR = meters.outputR.load (std::memory_order_relaxed);

    // Mono in, stereo out: channel 1 of the buffer is output only.
    const bool stereo = buffer.getNumChannels() > 1;
    float* left = buffer.getWritePointer (0);
    float* right = stereo ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float speed = juce::jlimit (0.5f, 2.0f, tapeSpeed.getNextValue());
        phase += speed / sr / loopSeconds;
        if (phase >= 1.0f) phase -= 1.0f;

        const float dryL = left[i];
        const float dryR = dryL;
        const float inGain = inputGain.getNextValue();
        peakInL = juce::jmax (std::abs (dryL * inGain), peakInL * meterRelease);
        peakInR = juce::jmax (std::abs (dryR * inGain), peakInR * meterRelease);

        const float outGain = outputGain.getNextValue();
        const float echo = echoLevel.getNextValue();
        const float regen = sustain.getNextValue();
        const float age = tapeAge.getNextValue();
        const float wowAmount = wow.getNextValue();
        const float flutterAmount = flutter.getNextValue();
        const float bypass = bypassAmount.getNextValue();

        const float valve = valveAmount.getNextValue();

        // ---- Transport, shared by both tracks: wow, flutter and slow drift.
        auto& transport = tapes[0];
        transport.drift += driftCoeff * (whiteNoise (transport) - transport.drift);
        transport.driftSmooth += driftCoeff * (transport.drift - transport.driftSmooth);
        const float wowMs = (0.05f + 1.5f * wowAmount * wowAmount + 0.5f * wowAmount)
                          * (0.75f * advance (transport.wowPhase, 0.73 * speed) + 0.25f * advance (transport.wowPhase2, 1.31 * speed)
                             + 18.0f * transport.driftSmooth);
        const float flutterMs = (0.006f + 0.11f * flutterAmount)
                              * (0.7f * advance (transport.flutterPhase, 9.3 * speed) + 0.3f * advance (transport.flutterPhase2, 13.7 * speed));
        transport.scrape += scrapeCoeff * (whiteNoise (transport) - transport.scrape);
        transport.scrapeSlow += scrapeSlowCoeff * (transport.scrape - transport.scrapeSlow);
        const float scrapeMs = (1.5f + 4.0f * flutterAmount + 2.0f * age0) * (transport.scrape - transport.scrapeSlow);

        // The splice tugs the transport for a moment: a small, brief pitch bend.
        float jerkMs = 0.0f;
        if ((float) transport.loopPosition < jerkLength)
        {
            const float bump = std::sin (pi * (float) transport.loopPosition / jerkLength);
            jerkMs = 0.12f * (0.5f + age) * bump * bump;
        }

        std::array<double, numHeads> delays {};
        std::array<float, numHeads> gains {};
        float headSum = 0.0f;
        for (int h = 0; h < numHeads; ++h)
        {
            const float seconds = headTime[(size_t) h].getNextValue();
            // Speed errors add up over the distance the tape travels to the head.
            const float reach = seconds / 0.105f;
            delays[(size_t) h] = juce::jlimit (2.0, (double) bufferLength - 4.0,
                                               (double) (sr * (seconds + 0.001f * reach * (wowMs + flutterMs + scrapeMs + jerkMs)) / speed));
            // Faded, so that switching a head does not click.
            gains[(size_t) h] = headGain[(size_t) h].getNextValue();
            headSum += gains[(size_t) h];
        }

        const float dry[2] = { dryL, dryR };
        // Faded, so that changing mode does not click.
        const float mono = monoAmount.getNextValue();
        const float sum = 0.5f * (dryL + dryR);
        const float in[2] = { dryL + (sum - dryL) * mono, dryR + (sum - dryR) * mono };
        float driven[2] = {};
        float replayed[2] = {};
        float side[2] = {};
        std::array<float, numHeads> pans {};
        for (int h = 0; h < numHeads; ++h)
            pans[(size_t) h] = headPan[(size_t) h].getNextValue();
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& tape = tapes[(size_t) ch];

            // ---- Record side.
            // The input valve: jack 1 is hotter and dirties sooner, jack 2 still crunches.
            const bool hot = apvts.getRawParameterValue ("INPUT 1")->load() > 0.5f;
            const float source = tape.inputValve.process (in[ch] * inGain, hot ? 6.0f : 2.2f, 0.18f) * (hot ? 2.0f : 1.0f);
            driven[ch] = source;
            float x = source;
            // Two triode stages. Hard playing shifts the bias and squeezes the
            // gain, and the valve takes a moment to recover.
            const float level = juce::jmin (1.5f, std::abs (x));
            tape.sag += (level > tape.sag ? sagAttack : sagRelease) * (level - tape.sag);
            x /= 1.0f + 0.25f * tape.sag;
            x = tape.preamp.process (x, 0.75f - 0.15f * valve, 0.14f + 0.10f * tape.sag);
            x = tape.preamp2.process (x, 0.65f - 0.25f * valve, -0.08f);
            x = tape.preampDc.process (x, recordCoeff);
            x += tape.feedback;

            x = tape.recordEmphasis.process (x);
            // The ECC83 drives the record head less cleanly than the 6BR8 pentode.
            x = tape.magnetic.process (x, 1.30f - 0.40f * valve + 0.9f * age, 0.04f);
            x = tape.recordDeEmphasis.process (x);

            // Hiss left by the magnet erase, recorded on the tape.
            const float white = whiteNoise (tape);
            tape.hissLow += hissLowCoeff * (white - tape.hissLow);
            tape.hissHigh += hissHighCoeff * (tape.hissLow - tape.hissHigh);
            x += (tape.hissLow - tape.hissHigh) * (0.0017f + 0.0055f * age * age) * (1.0f - 0.35f * valve);

            // The splice in the loop: a short dip each time it passes the record head.
            if ((float) tape.loopPosition < jointLength)
                x *= 1.0f - (0.06f + 0.34f * age) * std::sin (pi * (float) tape.loopPosition / jointLength);
            tape.loopPosition += speed;
            if (tape.loopPosition >= loopLength) tape.loopPosition -= loopLength;

            // The magnet does not erase completely: a faint trace of the last pass stays.
            x += 0.015f * readDelay (tape, juce::jmin ((double) bufferLength - 4.0, (double) loopLength / speed));

            tape.buffer[(size_t) tape.writeIndex] = x;

            // ---- Replay heads and electronics.
            float heads = 0.0f;
            float panned = 0.0f;
            for (int h = 0; h < numHeads; ++h)
            {
                auto& lp = tape.headLowPass[(size_t) h];
                lp += headCoeff[(size_t) h] * (readDelay (tape, delays[(size_t) h]) - lp);
                heads += gains[(size_t) h] * lp;
                panned += pans[(size_t) h] * gains[(size_t) h] * lp;
            }
            // Heads in parallel load each other and lose a little treble.
            tape.comboLow += comboLowCoeff * (heads - tape.comboLow);
            heads += 0.12f * juce::jmax (0.0f, headSum - 1.0f) * (tape.comboLow - heads);

            // Dropouts, more frequent and deeper as the tape wears.
            if (--tape.dropCountdown <= 0)
            {
                const float chance = 0.5f * (whiteNoise (tape) + 1.0f);
                const bool lifted = chance < 0.08f + 0.35f * age;
                tape.dropTarget = lifted ? (0.08f + 0.42f * age) * 0.5f * (whiteNoise (tape) + 1.0f) : 0.0f;
                tape.dropCountdown = (int) (sr * (0.04f + 0.06f * (whiteNoise (tape) + 1.0f)) / speed);
            }
            tape.dropDepth += dropSmooth * (tape.dropTarget - tape.dropDepth);
            tape.dropLow += dropLowCoeff * (heads - tape.dropLow);
            heads += tape.dropDepth * (tape.dropLow - heads);
            heads *= 1.0f - 0.5f * tape.dropDepth;

            // Panning only moves the echo at the output: the tape loop stays as it was.
            float s = tape.sideBump.process (panned * (1.0f - 0.5f * tape.dropDepth));
            s = tape.sideDc.process (tape.sideLoss.process (tape.sideCut.process (s)), dcCoeff);
            s = tape.sideVocal.process (s);
            // Half a sample late, to line up with the replay valve.
            side[ch] = 0.5f * (s + tape.sidePrevious);
            tape.sidePrevious = s;

            float replay = tape.headBump.process (heads);
            replay = tape.lowCut.process (replay);
            replay = tape.headLoss.process (replay);
            replay = tape.replayValve.process (replay, 0.65f - 0.15f * valve, 0.1f);
            replayed[ch] = tape.replayDc.process (replay, dcCoeff);
            tape.writeIndex = (tape.writeIndex + 1) & (bufferLength - 1);
        }

        // The loop always loses level, so repeats die away even at full SUSTAIN.
        // Progressive: repeats build up past half of SUSTAIN and self-oscillate nearer the top.
        const float loopGain = 1.4f * regen * (0.85f + 0.15f * juce::jmin (1.0f, echo)) / juce::jmax (1.0f, headSum);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& tape = tapes[(size_t) ch];
            const float back = (0.94f * replayed[ch] + 0.06f * replayed[1 - ch]) * loopGain;
            // Loud passages lose more treble, so tone follows the dynamics of each repeat.
            tape.fbLow += fbLowCoeff * (1.0f - 0.2f * juce::jmin (1.0f, std::abs (tape.fbLow) * 2.0f)) * (back - tape.fbLow);
            tape.fbHigh += fbHighCoeff * (tape.fbLow - tape.fbHigh);
            // Soft limiter on the regeneration: untouched when quiet, then it gives way
            // gradually, so a runaway swells and breathes and does not pin to a rail.
            // Each pass is also a little dirtier: a lopsided soft clip that leaves
            // quiet signals alone and roughens them as the repeats build up.
            const float clean = tape.fbLow - tape.fbHigh;
            const float grit = 2.5f + 2.0f * age0, bias = std::tanh (0.2f);
            const float band = (std::tanh (grit * clean + 0.2f) - bias) / (grit * (1.0f - bias * bias));
            constexpr float knee = 0.12f, span = 0.38f;
            const float level = std::abs (band);
            tape.feedback = level <= knee ? band
                          : std::copysign (knee + span * std::tanh ((level - knee) / span), band);
        }

        // ---- Output.
        // The direct signal picks up the input valve too; INPUT pushes it harder.
        float direct[2] = {}, wet[2] = {};
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& tape = tapes[(size_t) ch];
            const float dryDrive = juce::jlimit (0.2f, 1.5f, 0.35f) * (1.0f - 0.15f * valve);
            float d = tape.dryValve.process (driven[ch], dryDrive, 0.12f);
            d = tape.dryBody.process (tape.dryLowCut.process (d));
            direct[ch] = tape.dryTop.process (d);
            wet[ch] = tape.vocal.process (replayed[ch]) * (echo * 1.5f);
        }

        direct[1] += (direct[0] - direct[1]) * mono;
        wet[1] += (wet[0] - wet[1]) * mono;
        side[1] += (side[0] - side[1]) * mono;
        for (int ch = 0; ch < 2; ++ch)
            side[ch] *= echo * 1.5f;
        wet[0] -= side[0];
        wet[1] += side[1];

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& tape = tapes[(size_t) ch];
            tape.presLow += 0.14f * (wet[ch] - tape.presLow);
            tape.presHigh += 0.42f * (wet[ch] - tape.presHigh);
            wet[ch] += 0.7f * (tape.presHigh - tape.presLow);
        }

        const auto finish = [outGain, bypass, mix] (float dry, float coloured, float echoed)
        {
            const float mixed = (coloured * juce::jmin (1.0f, 2.0f - 2.0f * mix) + echoed * juce::jmin (1.0f, 2.0f * mix)) * outGain;
            const float magnitude = std::abs (mixed);
            const float limited = magnitude > 0.90f
                ? std::copysign (0.90f + 0.10f * std::tanh ((magnitude - 0.90f) * 10.0f), mixed)
                : mixed;
            // BYPASS returns the original signal intact (unity gain, click-free).
            return dry + (limited - dry) * (1.0f - bypass);
        };
        const float outL = finish (dryL, direct[0], wet[0]);
        left[i] = outL;
        peakOutL = juce::jmax (std::abs (outL), peakOutL * meterRelease);
        float outR = outL;
        if (stereo) { outR = finish (dryR, direct[1], wet[1]); right[i] = outR; }
        peakOutR = juce::jmax (std::abs (outR), peakOutR * meterRelease);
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
        case 0: set ("INPUT", 0.0f); set ("ECHO", 22.0f); set ("SUSTAIN", 16.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 0.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 8.0f); set ("WOW", 4.0f); set ("FLUTTER", 2.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); set ("HEAD 1 TIME", 110.0f); set ("HEAD 2 TIME", 230.0f); set ("HEAD 3 TIME", 350.0f); set ("TAPE SPEED", 1.0f); set ("TEMPO SYNC", 0.0f); set ("VALVE 6BR8", 0.0f); set ("HISTORIC", 1.0f); set ("HEAD 1 PAN", 0.0f); set ("HEAD 2 PAN", 0.0f); set ("HEAD 3 PAN", 0.0f); break;
        case 1: set ("INPUT", 1.5f); set ("ECHO", 38.0f); set ("SUSTAIN", 26.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 16.0f); set ("WOW", 10.0f); set ("FLUTTER", 8.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); set ("HEAD 1 TIME", 110.0f); set ("HEAD 2 TIME", 230.0f); set ("HEAD 3 TIME", 350.0f); set ("TAPE SPEED", 1.0f); set ("TEMPO SYNC", 0.0f); set ("VALVE 6BR8", 0.0f); set ("HISTORIC", 1.0f); set ("HEAD 1 PAN", 0.0f); set ("HEAD 2 PAN", 0.0f); set ("HEAD 3 PAN", 0.0f); break;
        case 2: set ("INPUT", 4.0f); set ("ECHO", 44.0f); set ("SUSTAIN", 40.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 0.0f); set ("TAPE AGE", 12.0f); set ("WOW", 10.0f); set ("FLUTTER", 6.0f); set ("OUTPUT", 1.0f); set ("BYPASS", 0.0f); set ("HEAD 1 TIME", 110.0f); set ("HEAD 2 TIME", 230.0f); set ("HEAD 3 TIME", 350.0f); set ("TAPE SPEED", 1.0f); set ("TEMPO SYNC", 0.0f); set ("VALVE 6BR8", 0.0f); set ("HISTORIC", 1.0f); set ("HEAD 1 PAN", 0.0f); set ("HEAD 2 PAN", 0.0f); set ("HEAD 3 PAN", 0.0f); break;
        case 3: set ("INPUT", 2.0f); set ("ECHO", 30.0f); set ("SUSTAIN", 34.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 1.0f); set ("TAPE AGE", 65.0f); set ("WOW", 16.0f); set ("FLUTTER", 12.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); set ("HEAD 1 TIME", 110.0f); set ("HEAD 2 TIME", 230.0f); set ("HEAD 3 TIME", 350.0f); set ("TAPE SPEED", 1.0f); set ("TEMPO SYNC", 0.0f); set ("VALVE 6BR8", 0.0f); set ("HISTORIC", 1.0f); set ("HEAD 1 PAN", 0.0f); set ("HEAD 2 PAN", 0.0f); set ("HEAD 3 PAN", 0.0f); break;
        case 4: set ("INPUT", 1.0f); set ("ECHO", 42.0f); set ("SUSTAIN", 35.0f); set ("HEAD 1", 1.0f); set ("HEAD 2", 1.0f); set ("HEAD 3", 1.0f); set ("TAPE AGE", 18.0f); set ("WOW", 8.0f); set ("FLUTTER", 10.0f); set ("OUTPUT", 0.0f); set ("BYPASS", 0.0f); set ("HEAD 1 TIME", 110.0f); set ("HEAD 2 TIME", 230.0f); set ("HEAD 3 TIME", 350.0f); set ("TAPE SPEED", 1.0f); set ("TEMPO SYNC", 0.0f); set ("VALVE 6BR8", 0.0f); set ("HISTORIC", 1.0f); set ("HEAD 1 PAN", 0.0f); set ("HEAD 2 PAN", 0.0f); set ("HEAD 3 PAN", 0.0f); break;
        default: break;
    }
}

void ProjectTapeGhost60AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram.load(), nullptr);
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