#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ProjectTapeGhost60AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ProjectTapeGhost60AudioProcessorEditor (ProjectTapeGhost60AudioProcessor&);
    ~ProjectTapeGhost60AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class VintageLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        VintageLookAndFeel();
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPosProportional,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    };

    class MeterComponent final : public juce::Component
    {
    public:
        void setMeters (const ProjectTapeGhost60AudioProcessor::MeterValues& m) noexcept
        {
            inputL  = m.inputL.load  (std::memory_order_relaxed);
            inputR  = m.inputR.load  (std::memory_order_relaxed);
            outputL = m.outputL.load (std::memory_order_relaxed);
            outputR = m.outputR.load (std::memory_order_relaxed);
            repaint();
        }
        void paint (juce::Graphics&) override;
    private:
        float inputL  = 0.0f;
        float inputR  = 0.0f;
        float outputL = 0.0f;
        float outputR = 0.0f;
    };

    class TransportComponent final : public juce::Component
    {
    public:
        void setTransport (float phase, std::array<float, 3> heads, std::array<bool, 3> enables) noexcept;
        void paint (juce::Graphics&) override;
    private:
        float phase = 0.0f;
        std::array<float, 3> headSeconds {};
        std::array<bool, 3> headEnabled {};
    };

    void timerCallback() override;

    ProjectTapeGhost60AudioProcessor& processor;
    VintageLookAndFeel lookAndFeel;

    juce::Label title;
    juce::Label subtitle;
    juce::GroupComponent ioGroup { "IO", "Input / Output" };
    juce::GroupComponent echoGroup { "Echo", "Echo / Feedback" };
    juce::GroupComponent headsGroup { "Heads", "Playback Heads" };
    juce::GroupComponent tapeGroup { "Tape", "Tape Character" };

    juce::Slider inputGain, echoLevel, sustain, tapeAge, wow, flutter, outputGain, head1Time, head2Time, head3Time, tapeSpeed;
    juce::Label inputLabel, echoLabel, sustainLabel, tapeAgeLabel, wowLabel, flutterLabel, outputLabel, head1TimeLabel, head2TimeLabel, head3TimeLabel, tapeSpeedLabel;
    juce::ToggleButton bypass, valve6BR8, tempoSync, historic;
    // One stepped knob, as on the rotary-switch units. It drives HEAD 1, 2 and 3.
    juce::Slider headSelector;
    std::array<juce::Slider, 3> headPans;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 3> headPanAttachments;
    void applyHeadSelection();
    void showHeadSelection();
    juce::Slider::SliderStyle knobStyle = juce::Slider::RotaryVerticalDrag;

    MeterComponent meters;
    TransportComponent transport;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainAttachment, echoLevelAttachment, sustainAttachment, tapeAgeAttachment, wowAttachment, flutterAttachment, outputGainAttachment, head1TimeAttachment, head2TimeAttachment, head3TimeAttachment, tapeSpeedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment, valve6BR8Attachment, tempoSyncAttachment, historicAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProjectTapeGhost60AudioProcessorEditor)
};