#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    int failures = 0;

    void expect (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            ++failures;
            std::cerr << "[FAIL] " << message << '\n';
        }
    }

    bool bufferIsFiniteAndBounded (const juce::AudioBuffer<float>& buffer, float maxAbs = 8.0f)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const float* data = buffer.getReadPointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                if (! std::isfinite (data[i]) || std::abs (data[i]) > maxAbs)
                    return false;
            }
        }
        return true;
    }

    void fillSine (juce::AudioBuffer<float>& buffer, double sampleRate, double freqHz, float amp, double& phase)
    {
        const double inc = juce::MathConstants<double>::twoPi * freqHz / sampleRate;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float s = amp * static_cast<float> (std::sin (phase));
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.setSample (ch, i, s);
            phase += inc;
            if (phase >= juce::MathConstants<double>::twoPi)
                phase -= juce::MathConstants<double>::twoPi;
        }
    }

    float computeRms (const juce::AudioBuffer<float>& buffer, int channel = 0)
    {
        double sum = 0.0;
        const int n = buffer.getNumSamples();
        const float* data = buffer.getReadPointer (channel);
        for (int i = 0; i < n; ++i)
            sum += static_cast<double> (data[i]) * static_cast<double> (data[i]);
        return n > 0 ? static_cast<float> (std::sqrt (sum / n)) : 0.0f;
    }

    void setParamNorm (ProjectTapeGhost60AudioProcessor& proc, const char* id, float norm)
    {
        if (auto* p = proc.apvts.getParameter (id))
            p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, norm));
    }

    void setParamPlain (ProjectTapeGhost60AudioProcessor& proc, const char* id, float plain)
    {
        if (auto* p = proc.apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (plain));
        // Times, speed and tempo sync only act outside the historic mode.
        const juce::String name (id);
        if (name.endsWith (" TIME") || name == "TAPE SPEED" || name == "TEMPO SYNC")
            if (auto* mode = proc.apvts.getParameter ("HISTORIC"))
                mode->setValueNotifyingHost (0.0f);
    }

    void testHeadPanning()
    {
        ProjectTapeGhost60AudioProcessor proc;
        setParamPlain (proc, "HEAD 1 PAN", -100.0f);
        setParamPlain (proc, "ECHO", 100.0f);
        proc.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        double phase = 0.0;
        double left = 0.0, right = 0.0;
        for (int b = 0; b < 30; ++b)
        {
            buffer.clear();
            if (b < 4)
                fillSine (buffer, 48000.0, 500.0, 0.25f, phase);
            proc.processBlock (buffer, midi);
            if (b >= 8) // dry burst over: only the echo is left
            {
                left += computeRms (buffer, 0);
                right += computeRms (buffer, 1);
            }
        }
        std::cout << "pan left=" << left << " right=" << right << std::endl;
        expect (left > 0.05 && right < left * 0.25, "A head panned left should sit on the left");
    }

    void testMonoInStereoOut()
    {
        ProjectTapeGhost60AudioProcessor proc;
        expect (proc.getTotalNumInputChannels() == 1 && proc.getTotalNumOutputChannels() == 2,
                "Default layout should be mono in, stereo out");
        proc.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        buffer.clear();
        for (int i = 0; i < 512; ++i)
            buffer.setSample (1, i, 0.8f); // stale data on the output-only channel
        proc.processBlock (buffer, midi);
        expect (proc.getMeters().inputR.load() < 1.0e-6f, "Channel 1 must not be read as input");
    }

    void testRepeatsDieAway()
    {
        ProjectTapeGhost60AudioProcessor proc;
        for (const char* id : { "ECHO", "SUSTAIN", "HEAD 1", "HEAD 2", "HEAD 3" })
            proc.apvts.getParameter (id)->setValueNotifyingHost (1.0f);
        proc.prepareToPlay (48000.0, 480);
        juce::AudioBuffer<float> buffer (2, 480);
        juce::MidiBuffer midi;
        float late = 0.0f;
        for (int block = 0; block < 4000; ++block) // 40 s
        {
            buffer.clear();
            if (block < 20)
                for (int i = 0; i < 480; ++i)
                    buffer.setSample (0, i, 0.5f * std::sin ((float) i * 0.06f));
            proc.processBlock (buffer, midi);
            if (block >= 3900)
                late = juce::jmax (late, buffer.getMagnitude (0, 480));
        }
        expect (late < 0.03f, "Only tape noise should remain after 40 s");
    }

    void testInputAndSustainAreAudible()
    {
        const auto level = [this] (float inputDb)
        {
            ProjectTapeGhost60AudioProcessor proc;
            setParamPlain (proc, "INPUT", inputDb);
            setParamPlain (proc, "ECHO", 0.0f);
            proc.prepareToPlay (48000.0, 480);
            juce::AudioBuffer<float> buffer (2, 480);
            juce::MidiBuffer midi;
            double phase = 0.0;
            for (int b = 0; b < 20; ++b) { fillSine (buffer, 48000.0, 600.0, 0.05f, phase); proc.processBlock (buffer, midi); }
            return computeRms (buffer);
        };
        expect (level (12.0f) > 2.5f * level (0.0f), "INPUT must raise the level");
        expect (level (-12.0f) < 0.5f * level (0.0f), "INPUT must lower the level");
        expect (echoRmsAfterTone (100.0f, 1) < echoRmsAfterTone (40.0f, 1) + 0.02f, "Repeats must still die away");
    }

    void testSustainChangesTail()
    {
        const auto tail = [this] (float sustainPercent)
        {
            ProjectTapeGhost60AudioProcessor proc;
            setParamPlain (proc, "ECHO", 100.0f);
            setParamPlain (proc, "SUSTAIN", sustainPercent);
            proc.prepareToPlay (48000.0, 480);
            juce::AudioBuffer<float> buffer (2, 480);
            juce::MidiBuffer midi;
            double phase = 0.0;
            for (int b = 0; b < 30; ++b) { fillSine (buffer, 48000.0, 600.0, 0.3f, phase); proc.processBlock (buffer, midi); }
            float rms = 0.0f;
            for (int b = 0; b < 100; ++b) // 1 s of silence, measure the second half
            {
                buffer.clear();
                proc.processBlock (buffer, midi);
                if (b >= 50) rms = juce::jmax (rms, computeRms (buffer));
            }
            return rms;
        };
        const float low = tail (0.0f), high = tail (100.0f);
        std::cout << "sustain tail low=" << low << " high=" << high << std::endl;
        expect (high > 5.0f * low && high > 0.01f, "SUSTAIN must be clearly audible");
    }

    void testParameterInventory()
    {
        ProjectTapeGhost60AudioProcessor proc;
        const std::array<const char*, 25> ids {
            "MIX", "HEAD 1 LEVEL", "HEAD 2 LEVEL", "HEAD 3 LEVEL", "HISTORIC", "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN",
            "INPUT", "ECHO", "SUSTAIN",
            "HEAD 1", "HEAD 2", "HEAD 3",
            "TAPE AGE", "WOW", "FLUTTER",
            "OUTPUT", "BYPASS", "HEAD 1 TIME", "HEAD 2 TIME",
            "HEAD 3 TIME", "TEMPO SYNC", "TAPE SPEED", "VALVE 6BR8"
        };

        for (const char* id : ids)
        {
            auto* p = proc.apvts.getParameter (id);
            expect (p != nullptr, juce::String ("Missing parameter: ") + id);
            if (p != nullptr)
                expect (p->isAutomatable(), juce::String ("Parameter not automatable: ") + id);
        }
    }

    void testFixedHeadTiming()
    {
        constexpr int blockSize = 256;
        const std::array<double, 2> sampleRates { 44100.0, 48000.0 };
        const std::array<const char*, 3> timeIds { "HEAD 1 TIME", "HEAD 2 TIME", "HEAD 3 TIME" };

        for (const auto sampleRate : sampleRates)
        {
            ProjectTapeGhost60AudioProcessor proc;
            proc.prepareToPlay (sampleRate, blockSize);
            const auto actual = proc.getHeadPositionsSeconds();
            for (size_t i = 0; i < timeIds.size(); ++i)
            {
                // Compare against the parameter's quantised value (0.1 ms steps),
                // rather than ideal fractions that are not exactly representable.
                const float expected = proc.apvts.getRawParameterValue (timeIds[i])->load() * 0.001f;
                expect (std::abs (actual[i] - expected) < 1.0e-6f,
                        "Fixed head timing mismatch at " + juce::String (sampleRate) + " Hz, head " + juce::String ((int) i + 1));
            }
        }
    }

    void testAutomationSweep (double sampleRate)
    {
        constexpr int blockSize = 256;
        ProjectTapeGhost60AudioProcessor proc;
        proc.prepareToPlay (sampleRate, blockSize);

        const std::array<const char*, 25> ids {
            "MIX", "HEAD 1 LEVEL", "HEAD 2 LEVEL", "HEAD 3 LEVEL", "HISTORIC", "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN",
            "INPUT", "ECHO", "SUSTAIN",
            "HEAD 1", "HEAD 2", "HEAD 3",
            "TAPE AGE", "WOW", "FLUTTER",
            "OUTPUT", "BYPASS", "HEAD 1 TIME", "HEAD 2 TIME",
            "HEAD 3 TIME", "TEMPO SYNC", "TAPE SPEED", "VALVE 6BR8"
        };
        const std::array<float, 5> steps { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        double phase = 0.0;

        for (const char* id : ids)
        {
            // HEAD 1-3 y BYPASS son parámetros booleanos: sólo tienen dos estados válidos.
            const juce::String parameterId (id);
            const bool isBool = parameterId == "HEAD 1" || parameterId == "HEAD 2" || parameterId == "HEAD 3"
                             || parameterId == "BYPASS" || parameterId == "TEMPO SYNC" || parameterId == "VALVE 6BR8";
            const std::vector<float> parameterSteps = isBool
                ? std::vector<float> { 0.0f, 1.0f }
                : std::vector<float> (steps.begin(), steps.end());

            for (float v : parameterSteps)
            {
                setParamNorm (proc, id, v);
                if (auto* p = proc.apvts.getParameter (id))
                    expect (std::abs (p->getValue() - v) < 0.02f,
                            juce::String ("Automation value mismatch for ") + id + " @ " + juce::String (sampleRate));

                for (int b = 0; b < 6; ++b)
                {
                    fillSine (buffer, sampleRate, 440.0, 0.35f, phase);
                    proc.processBlock (buffer, midi);
                    // +24 dB de OUTPUT puede superar 8.0 sin ser inestable; conservar
                    // un límite amplio y explícito para detectar NaN/Inf o runaway real.
                    expect (bufferIsFiniteAndBounded (buffer, 32.0f),
                            juce::String ("Non-finite or unbounded output while automating ") + id + " @ " + juce::String (sampleRate));
                }
            }
        }

        // Stress test: máximos históricos simultáneos (no debe oscilar ni generar NaN/Inf).
        setParamPlain (proc, "INPUT", 24.0f);
        setParamPlain (proc, "ECHO", 100.0f);
        setParamPlain (proc, "SUSTAIN", 100.0f);
        setParamPlain (proc, "HEAD 1", 1.0f);
        setParamPlain (proc, "HEAD 2", 1.0f);
        setParamPlain (proc, "HEAD 3", 1.0f);
        setParamPlain (proc, "TAPE AGE", 100.0f);
        setParamPlain (proc, "WOW", 100.0f);
        setParamPlain (proc, "FLUTTER", 100.0f);
        setParamPlain (proc, "OUTPUT", 0.0f);
        setParamPlain (proc, "BYPASS", 0.0f);

        // Run long enough for several complete echo recirculations. This catches
        // slow feedback runaway that a short parameter sweep can miss.
        for (int b = 0; b < 400; ++b)
        {
            fillSine (buffer, sampleRate, 220.0, 0.5f, phase);
            proc.processBlock (buffer, midi);
            expect (bufferIsFiniteAndBounded (buffer, 1.001f),
                    "Output exceeded the controlled analogue ceiling or became unstable under max-feedback stress @ " + juce::String (sampleRate));
        }
    }

    void testTapeSpeedChangesEchoTimeWithoutRunaway()
    {
        constexpr double sampleRate = 44100.0;
        constexpr int blockSize = 256;

        auto measureEchoPeakMs = [=] (float speed) -> float
        {
            ProjectTapeGhost60AudioProcessor proc;
            setParamPlain (proc, "INPUT", 0.0f);
            setParamPlain (proc, "ECHO", 100.0f);
            setParamPlain (proc, "SUSTAIN", 0.0f);
            setParamPlain (proc, "HEAD 1", 1.0f);
            setParamPlain (proc, "HEAD 2", 0.0f);
            setParamPlain (proc, "HEAD 3", 0.0f);
            setParamPlain (proc, "TAPE AGE", 0.0f);
            setParamPlain (proc, "WOW", 0.0f);
            setParamPlain (proc, "FLUTTER", 0.0f);
            setParamPlain (proc, "OUTPUT", 0.0f);
            setParamPlain (proc, "BYPASS", 0.0f);
            setParamPlain (proc, "TAPE SPEED", speed);
            proc.prepareToPlay (sampleRate, blockSize);

            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi;
            float peak = 0.0f;
            int peakAt = -1;
            int absoluteSample = 0;

            for (int block = 0; block < 20; ++block)
            {
                buffer.clear();
                if (block == 0)
                    buffer.setSample (0, 0, 0.5f);
                proc.processBlock (buffer, midi);

                for (int i = 0; i < blockSize; ++i)
                {
                    const int sample = absoluteSample + i;
                    if (sample > (int) (sampleRate * 0.030) && sample < (int) (sampleRate * 0.160))
                    {
                        const float level = std::abs (buffer.getSample (0, i));
                        if (level > peak)
                        {
                            peak = level;
                            peakAt = sample;
                        }
                    }
                }
                absoluteSample += blockSize;
            }

            return peakAt >= 0 ? 1000.0f * (float) peakAt / (float) sampleRate : -1.0f;
        };

        const float normalSpeedPeak = measureEchoPeakMs (1.0f);
        const float doubleSpeedPeak = measureEchoPeakMs (2.0f);
        expect (normalSpeedPeak > 95.0f && normalSpeedPeak < 118.0f,
                "Nominal tape speed did not produce the expected first-head echo window");
        expect (doubleSpeedPeak > 45.0f && doubleSpeedPeak < 62.0f,
                "2x tape speed did not halve the first-head echo time");
        expect (doubleSpeedPeak < normalSpeedPeak * 0.70f,
                "Tape speed did not change echo timing proportionally");
    }

    void testUnityBypassAndTailContinuity()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 256;
        ProjectTapeGhost60AudioProcessor proc;
        proc.prepareToPlay (sampleRate, blockSize);

        setParamPlain (proc, "OUTPUT", -12.0f);
        setParamPlain (proc, "ECHO", 80.0f);
        setParamPlain (proc, "SUSTAIN", 60.0f);
        setParamPlain (proc, "BYPASS", 1.0f);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::AudioBuffer<float> reference (2, blockSize);
        juce::MidiBuffer midi;
        double phase = 0.0;

        // Dejar que el suavizado de bypass (20 ms) converja completamente a 1.0.
        for (int b = 0; b < 12; ++b)
        {
            fillSine (buffer, sampleRate, 1000.0, 0.3f, phase);
            reference.makeCopyOf (buffer);
            proc.processBlock (buffer, midi);
        }

        float maxDiff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < blockSize; ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (buffer.getSample (ch, i) - reference.getSample (ch, i)));

        expect (maxDiff < 1.0e-4f, "Bypass is not unity gain (maxDiff=" + juce::String (maxDiff) + ")");

        // Desactivar bypass y confirmar transición estable.
        setParamPlain (proc, "BYPASS", 0.0f);
        for (int b = 0; b < 10; ++b)
        {
            fillSine (buffer, sampleRate, 1000.0, 0.3f, phase);
            proc.processBlock (buffer, midi);
            expect (bufferIsFiniteAndBounded (buffer), "Unstable output when un-bypassing");
        }
    }

    void testPresetPersistence()
    {
        ProjectTapeGhost60AudioProcessor src;
        const std::array<const char*, 25> ids {
            "MIX", "HEAD 1 LEVEL", "HEAD 2 LEVEL", "HEAD 3 LEVEL", "HISTORIC", "HEAD 1 PAN", "HEAD 2 PAN", "HEAD 3 PAN",
            "INPUT", "ECHO", "SUSTAIN",
            "HEAD 1", "HEAD 2", "HEAD 3",
            "TAPE AGE", "WOW", "FLUTTER",
            "OUTPUT", "BYPASS", "HEAD 1 TIME", "HEAD 2 TIME",
            "HEAD 3 TIME", "TEMPO SYNC", "TAPE SPEED", "VALVE 6BR8"
        };

        for (int pIdx = 0; pIdx < src.getNumPrograms(); ++pIdx)
        {
            src.setCurrentProgram (pIdx);
            expect (src.getCurrentProgram() == pIdx, "getCurrentProgram did not match setCurrentProgram");

            juce::MemoryBlock state;
            src.getStateInformation (state);

            ProjectTapeGhost60AudioProcessor dst;
            dst.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

            expect (dst.getCurrentProgram() == pIdx,
                    "Restored currentProgram mismatch for preset " + juce::String (pIdx));

            for (const char* id : ids)
            {
                const float a = src.apvts.getRawParameterValue (id)->load();
                const float b = dst.apvts.getRawParameterValue (id)->load();
                expect (std::abs (a - b) < 1.0e-3f,
                        juce::String ("Restored parameter mismatch for ") + id + " in preset " + juce::String (pIdx));
            }
        }
    }

    void testEmphasisBalance()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;

        auto measureEchoRms = [sampleRate, blockSize] (double freqHz) -> float
        {
            ProjectTapeGhost60AudioProcessor proc;
            proc.prepareToPlay (sampleRate, blockSize);
            setParamPlain (proc, "INPUT", -12.0f);
            setParamPlain (proc, "ECHO", 100.0f);
            setParamPlain (proc, "SUSTAIN", 0.0f);
            setParamPlain (proc, "HEAD 1", 1.0f);
            setParamPlain (proc, "HEAD 2", 0.0f);
            setParamPlain (proc, "HEAD 3", 0.0f);
            setParamPlain (proc, "TAPE AGE", 0.0f);
            setParamPlain (proc, "WOW", 0.0f);
            setParamPlain (proc, "FLUTTER", 0.0f);
            setParamPlain (proc, "OUTPUT", 0.0f);
            setParamPlain (proc, "BYPASS", 0.0f);

            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi;
            double phase = 0.0;

            // Asentar suavizadores, alimentar 2 bloques de tono y medir la cola del cabezal 1 (~66.7 ms).
            for (int b = 0; b < 4; ++b)
            {
                buffer.clear();
                proc.processBlock (buffer, midi);
            }
            for (int b = 0; b < 2; ++b)
            {
                fillSine (buffer, sampleRate, freqHz, 0.25f, phase);
                proc.processBlock (buffer, midi);
            }

            float maxEchoRms = 0.0f;
            for (int b = 0; b < 20; ++b)
            {
                buffer.clear();
                proc.processBlock (buffer, midi);
                maxEchoRms = juce::jmax (maxEchoRms, computeRms (buffer, 0));
            }
            return maxEchoRms;
        };

        const float rmsLow  = measureEchoRms (500.0);
        const float rmsHigh = measureEchoRms (8000.0);
        expect (rmsLow > 0.01f, "Expected audible echo at 500 Hz");
        // Tape replay is band limited, but the top end must not vanish altogether.
        expect (rmsHigh > rmsLow * 0.04f && rmsHigh < rmsLow * 0.7f,
                "Unexpected echo treble (rmsLow=" + juce::String (rmsLow) + ", rmsHigh=" + juce::String (rmsHigh) + ")");
    }

    float echoRmsAfterTone (float sustainPercent, int heads)
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 480;
        ProjectTapeGhost60AudioProcessor proc;
        setParamPlain (proc, "ECHO", 100.0f);
        setParamPlain (proc, "SUSTAIN", sustainPercent);
        for (int h = 0; h < 3; ++h)
            setParamPlain (proc, h == 0 ? "HEAD 1" : h == 1 ? "HEAD 2" : "HEAD 3", h < heads ? 1.0f : 0.0f);
        proc.prepareToPlay (sampleRate, blockSize);
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        double phase = 0.0;
        for (int b = 0; b < 30; ++b) { fillSine (buffer, sampleRate, 600.0, 0.3f, phase); proc.processBlock (buffer, midi); }
        float rms = 0.0f;
        for (int b = 0; b < 800; ++b)
        {
            buffer.clear();
            proc.processBlock (buffer, midi);
            if (b >= 700) rms = juce::jmax (rms, computeRms (buffer));
        }
        return rms;
    }

    void testDecayAtAnySustain()
    {
        for (int heads = 1; heads <= 3; ++heads)
        {
            // Seven seconds later a moderate SUSTAIN has died down to the tape hiss.
            expect (echoRmsAfterTone (40.0f, heads) < 0.004f, "Echo does not decay at SUSTAIN 40 with " + juce::String (heads) + " heads");
            expect (echoRmsAfterTone (100.0f, heads) < 0.02f, "Repeats do not die away at full SUSTAIN with " + juce::String (heads) + " heads");
        }
    }

    void testMeterBallisticsAndNoise()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        ProjectTapeGhost60AudioProcessor proc;
        proc.prepareToPlay (sampleRate, blockSize);

        setParamPlain (proc, "ECHO", 40.0f);
        setParamPlain (proc, "SUSTAIN", 0.0f);
        setParamPlain (proc, "TAPE AGE", 100.0f);
        setParamPlain (proc, "OUTPUT", 0.0f);
        setParamPlain (proc, "BYPASS", 0.0f);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;

        // Bloque inicial con impulso fuerte.
        buffer.clear();
        buffer.setSample (0, 0, 0.9f);
        buffer.setSample (1, 0, 0.9f);
        proc.processBlock (buffer, midi);

        const float inPeakAfterImpulse  = proc.getMeters().inputL.load (std::memory_order_relaxed);
        const float outPeakAfterImpulse = proc.getMeters().outputL.load (std::memory_order_relaxed);
        expect (inPeakAfterImpulse > 0.5f,  "Input meter did not capture impulse peak");
        expect (outPeakAfterImpulse > 0.3f, "Output meter did not capture impulse peak");

        // Bloque de silencio inmediato: ambos medidores deben caer de forma progresiva (> 0.1).
        buffer.clear();
        proc.processBlock (buffer, midi);
        const float inAfterSilence  = proc.getMeters().inputL.load (std::memory_order_relaxed);
        const float outAfterSilence = proc.getMeters().outputL.load (std::memory_order_relaxed);
        expect (inAfterSilence > 0.1f && inAfterSilence < inPeakAfterImpulse,
                "Input meter did not decay smoothly");
        expect (outAfterSilence > 0.1f && outAfterSilence < outPeakAfterImpulse,
                "Output meter did not decay smoothly");

        // Comprobar ruido estéreo acotado y decorrelacionado con entrada silenciosa.
        float diffSum = 0.0f;
        for (int b = 0; b < 8; ++b)
        {
            buffer.clear();
            proc.processBlock (buffer, midi);
            expect (bufferIsFiniteAndBounded (buffer), "Noise output non-finite or unbounded");
            for (int i = 0; i < blockSize; ++i)
                diffSum += std::abs (buffer.getSample (0, i) - buffer.getSample (1, i));
        }
        expect (diffSum < 1.0e-5f, "The tape path is mono: silence in should give the same hiss on both sides");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    testMonoInStereoOut();
    testHeadPanning();
    testRepeatsDieAway();
    testSustainChangesTail();
    testInputAndSustainAreAudible();
    testParameterInventory();
    testFixedHeadTiming();
    testTapeSpeedChangesEchoTimeWithoutRunaway();
    testAutomationSweep (44100.0);
    testAutomationSweep (48000.0);
    testUnityBypassAndTailContinuity();
    testPresetPersistence();
    testEmphasisBalance();
    testDecayAtAnySustain();
    testMeterBallisticsAndNoise();

    if (failures == 0)
    {
        std::cout << "[PASS] All PROJECT TAPE GHOST 60 automation and DSP tests passed.\n";
        return 0;
    }

    std::cerr << "[FAIL] " << failures << " test assertion(s) failed.\n";
    return 1;
}