#include "PluginEditor.h"

ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::VintageLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffb28a3d));
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff463522));
}

juce::Font ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions ((float) juce::jlimit (11, 16, buttonHeight - 3)));
}

void ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
                                                                                   float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    g.setColour (juce::Colour (0xffe6d6b5));
    g.fillEllipse (bounds);
    g.setColour (juce::Colour (0xff8d6428));
    g.drawEllipse (bounds, 2.0f);
    juce::Path p;
    p.addCentredArc (centre.x, centre.y, radius * 0.72f, radius * 0.72f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xffb58a3b));
    g.strokePath (p, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    auto pointer = juce::Path();
    pointer.addRoundedRectangle (-1.5f, -radius * 0.65f, 3.0f, radius * 0.38f, 1.0f);
    g.setColour (juce::Colour (0xfff5ead0));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool, bool)
{
    auto area = button.getLocalBounds().toFloat().reduced (3.0f);
    g.setColour (button.getToggleState() ? juce::Colour (0xffd9b66e) : juce::Colour (0xffe6d4a5));
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (juce::Colour (0xfff0e0b8));
    g.drawRoundedRectangle (area, 4.0f, 1.2f);
    g.setColour (juce::Colours::black);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void ProjectTapeGhost60AudioProcessorEditor::MeterComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff282018));
    auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    constexpr float gap = 6.0f;
    const float colWidth = (bounds.getWidth() - gap * 3.0f) * 0.25f;

    auto drawMeter = [&g] (juce::Rectangle<float> r, float value, const juce::String& name)
    {
        g.setColour (juce::Colour (0xff8d6428));
        g.drawRect (r.toNearestInt(), 1);

        auto inner = r.reduced (2.0f);
        auto labelArea = inner.removeFromTop (14.0f);
        auto barArea = inner.reduced (0.0f, 2.0f);
        const float level = juce::jlimit (0.0f, 1.0f, value);
        auto fill = barArea.removeFromBottom (barArea.getHeight() * level);

        g.setColour (juce::Colour (0xffe6c77d));
        g.fillRect (fill);

        g.setColour (juce::Colour (0xfff5ead0));
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (name, labelArea.toNearestInt(), juce::Justification::centred);
    };

    const auto inLRect  = bounds.removeFromLeft (colWidth); bounds.removeFromLeft (gap);
    const auto inRRect  = bounds.removeFromLeft (colWidth); bounds.removeFromLeft (gap);
    const auto outLRect = bounds.removeFromLeft (colWidth); bounds.removeFromLeft (gap);
    const auto outRRect = bounds;

    drawMeter (inLRect,  inputL,  "IN L");
    drawMeter (inRRect,  inputR,  "IN R");
    drawMeter (outLRect, outputL, "OUT L");
    drawMeter (outRRect, outputR, "OUT R");
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::setTransport (float p, std::array<float, 3> heads, std::array<bool, 3> enables) noexcept
{
    phase = p; headSeconds = heads; headEnabled = enables; repaint();
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff30251b));
    auto r = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (juce::Colour (0xff8d6428));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
    auto cx = r.getX() + 20.0f + phase * (r.getWidth() - 40.0f);
    g.setColour (juce::Colour (0xfff5ead0));
    g.fillEllipse (cx - 6.0f, r.getCentreY() - 6.0f, 12.0f, 12.0f);
    for (int i = 0; i < 3; ++i)
    {
        const float hx = r.getX() + 25.0f + headSeconds[(size_t) i] * 100.0f;
        g.setColour (headEnabled[(size_t) i] ? juce::Colour (0xffd9b66e) : juce::Colour (0xff68502c));
        g.fillRect (hx, r.getY() + 8.0f, 4.0f, r.getHeight() - 16.0f);
    }
}

ProjectTapeGhost60AudioProcessorEditor::ProjectTapeGhost60AudioProcessorEditor (ProjectTapeGhost60AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (820, 560, 1400, 1000);
    setSize (1000, 680);

    title.setText ("TAPE GHOST 60", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, juce::Colour (0xfff5ead0));
    title.setFont (juce::Font (juce::FontOptions (24.0f)));
    addAndMakeVisible (title);

    subtitle.setText ("VALVE TAPE ECHO  •  THREE PLAYBACK HEADS", juce::dontSendNotification);
    subtitle.setJustificationType (juce::Justification::centred);
    subtitle.setColour (juce::Label::textColourId, juce::Colour (0xff8d6428));
    addAndMakeVisible (subtitle);

    auto setupGroup = [this] (juce::GroupComponent& group)
    {
        group.setColour (juce::GroupComponent::outlineColourId, juce::Colour (0xff8d6428));
        group.setColour (juce::GroupComponent::textColourId, juce::Colour (0xfff5ead0));
        addAndMakeVisible (group);
    };

    setupGroup (ioGroup);
    setupGroup (echoGroup);
    setupGroup (headsGroup);
    setupGroup (tapeGroup);

    auto setupSlider = [this] (juce::Slider& s, const juce::String& text)
    {
        addAndMakeVisible (s);
        s.setSliderStyle (knobStyle);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        s.setName (text);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::black);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xffb58a3b));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff463522));
    };

    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xfff5ead0));
        l.setFont (juce::Font (juce::FontOptions (11.5f)));
        addAndMakeVisible (l);
    };

    setupSlider (inputGain, "INPUT"); setupSlider (echoLevel, "ECHO"); setupSlider (sustain, "SUSTAIN"); setupSlider (tapeAge, "TAPE AGE"); setupSlider (wow, "WOW"); setupSlider (flutter, "FLUTTER"); setupSlider (outputGain, "OUTPUT"); setupSlider (head1Time, "HEAD 1 ms"); setupSlider (head2Time, "HEAD 2 ms"); setupSlider (head3Time, "HEAD 3 ms"); setupSlider (tapeSpeed, "TAPE SPEED");
    tapeSpeed.setRange (0.5, 2.0, 0.001); tapeSpeed.setNumDecimalPlacesToDisplay (2); tapeSpeed.setTextValueSuffix (" x");
    for (auto* s : { &head1Time, &head2Time, &head3Time }) { s->setRange (25.0, 1200.0, 0.1); s->setNumDecimalPlacesToDisplay (1); s->setTextValueSuffix (" ms"); }
    setupLabel (inputLabel, "INPUT"); setupLabel (outputLabel, "OUTPUT"); setupLabel (echoLabel, "ECHO"); setupLabel (sustainLabel, "SUSTAIN"); setupLabel (tapeAgeLabel, "TAPE AGE"); setupLabel (wowLabel, "WOW"); setupLabel (flutterLabel, "FLUTTER"); setupLabel (head1TimeLabel, "HEAD 1 TIME"); setupLabel (head2TimeLabel, "HEAD 2 TIME"); setupLabel (head3TimeLabel, "HEAD 3 TIME"); setupLabel (tapeSpeedLabel, "TAPE SPEED");
    addAndMakeVisible (head1); addAndMakeVisible (head2); addAndMakeVisible (head3); addAndMakeVisible (bypass);
    head1.setButtonText ("HEAD 1"); head2.setButtonText ("HEAD 2"); head3.setButtonText ("HEAD 3"); bypass.setButtonText ("BYPASS");
    valve6BR8.setButtonText ("VALVE: ECC83 / 12AX7");
    addAndMakeVisible (valve6BR8);
    tempoSync.setButtonText ("SYNC TO DAW TEMPO"); addAndMakeVisible (tempoSync);

    inputGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "INPUT", inputGain);
    echoLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ECHO", echoLevel);
    sustainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "SUSTAIN", sustain);
    tapeAgeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "TAPE AGE", tapeAge);
    wowAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "WOW", wow);
    flutterAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "FLUTTER", flutter);
    outputGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "OUTPUT", outputGain);
    head1Attachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "HEAD 1", head1);
    head2Attachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "HEAD 2", head2);
    head3Attachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "HEAD 3", head3);
    bypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "BYPASS", bypass);
    valve6BR8Attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "VALVE 6BR8", valve6BR8);
    head1TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 1 TIME", head1Time);
    head2TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 2 TIME", head2Time);
    head3TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 3 TIME", head3Time);
    tapeSpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "TAPE SPEED", tapeSpeed);
    tempoSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "TEMPO SYNC", tempoSync);

    addAndMakeVisible (meters);
    addAndMakeVisible (transport);
    startTimerHz (30);
}

ProjectTapeGhost60AudioProcessorEditor::~ProjectTapeGhost60AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ProjectTapeGhost60AudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    g.fillAll (juce::Colour (0xff40372d));
    g.setColour (juce::Colour (0xff8d6428));
    g.fillRoundedRectangle (bounds, 13.0f);
    g.setColour (juce::Colour (0xffe8d8b8));
    g.drawRoundedRectangle (bounds.reduced (3.0f), 11.0f, 3.0f);
    auto face = bounds.reduced (13.0f);
    g.setColour (juce::Colour (0xffb58a3b));
    g.fillRoundedRectangle (face, 8.0f);
    g.setColour (juce::Colour (0xfff5ead0));
    g.drawRoundedRectangle (face, 8.0f, 1.5f);
    // First-series reference: gold faceplate, white legends, dark cloth-covered case.
    for (auto point : { juce::Point<float> (face.getX() + 9.0f, face.getY() + 9.0f),
                        juce::Point<float> (face.getRight() - 9.0f, face.getY() + 9.0f),
                        juce::Point<float> (face.getX() + 9.0f, face.getBottom() - 9.0f),
                        juce::Point<float> (face.getRight() - 9.0f, face.getBottom() - 9.0f) })
    {
        g.setColour (juce::Colour (0xff8c7650));
        g.fillEllipse (point.x - 3.0f, point.y - 3.0f, 6.0f, 6.0f);
        g.setColour (juce::Colour (0xffeadbb5));
        g.drawLine (point.x - 1.8f, point.y, point.x + 1.8f, point.y, 1.0f);
    }
    auto logo = face.removeFromTop (5.0f);
    g.setColour (juce::Colour (0xfff5ead0));
    g.fillRect (logo);
}

void ProjectTapeGhost60AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto top = area.removeFromTop (64);
    title.setBounds (top.removeFromTop (34));
    subtitle.setBounds (top.removeFromTop (22));

    meters.setBounds (area.removeFromTop (68));
    area.removeFromTop (6);
    transport.setBounds (area.removeFromTop (56));
    area.removeFromTop (8);

    constexpr int rowGap = 10;
    const int row1Height = juce::jmax (120, ((area.getHeight() - rowGap) * 55) / 100);
    auto row1 = area.removeFromTop (row1Height);
    area.removeFromTop (rowGap);
    auto row2 = area;

    const int thirdWidth = row1.getWidth() / 3;
    ioGroup.setBounds (row1.removeFromLeft (thirdWidth).reduced (4, 0));
    echoGroup.setBounds (row1.removeFromLeft (thirdWidth).reduced (4, 0));
    headsGroup.setBounds (row1.reduced (4, 0));

    tapeGroup.setBounds (row2.reduced (4, 0));

    auto placeKnobWithLabel = [] (juce::Rectangle<int> cell, juce::Label& label, juce::Slider& slider)
    {
        auto c = cell.reduced (4, 0);
        label.setBounds (c.removeFromTop (16));
        slider.setBounds (c);
    };

    auto ioContent = ioGroup.getBounds().reduced (14, 22);
    auto bypassArea = ioContent.removeFromBottom (juce::jmin (34, ioContent.getHeight() / 4));
    ioContent.removeFromBottom (4);
    placeKnobWithLabel (ioContent.removeFromLeft (ioContent.getWidth() / 2), inputLabel, inputGain);
    placeKnobWithLabel (ioContent, outputLabel, outputGain);
    auto valveSwitchArea = bypassArea.removeFromRight (juce::jmin (190, bypassArea.getWidth() * 2 / 3));
    bypass.setBounds (bypassArea.withSizeKeepingCentre (juce::jmin (82, bypassArea.getWidth()), juce::jmin (28, bypassArea.getHeight())));
    valve6BR8.setBounds (valveSwitchArea.withSizeKeepingCentre (valveSwitchArea.getWidth(), juce::jmin (28, valveSwitchArea.getHeight())));

    auto echoContent = echoGroup.getBounds().reduced (14, 22);
    placeKnobWithLabel (echoContent.removeFromLeft (echoContent.getWidth() / 2), echoLabel, echoLevel);
    placeKnobWithLabel (echoContent, sustainLabel, sustain);

    auto headsContent = headsGroup.getBounds().reduced (20, 26);
    auto syncArea = headsContent.removeFromBottom (28);
    tempoSync.setBounds (syncArea.withSizeKeepingCentre (180, 26));
    headsContent.removeFromBottom (5);
    const int headCol = headsContent.getWidth() / 3;
    auto headCell1 = headsContent.removeFromLeft (headCol).reduced (3, 0);
    auto headCell2 = headsContent.removeFromLeft (headCol).reduced (3, 0);
    auto headCell3 = headsContent.reduced (3, 0);
    auto placeHead = [&] (juce::Rectangle<int> cell, juce::ToggleButton& button, juce::Label& label, juce::Slider& slider)
    {
        button.setBounds (cell.removeFromTop (28));
        cell.removeFromTop (4);
        placeKnobWithLabel (cell, label, slider);
    };
    placeHead (headCell1, head1, head1TimeLabel, head1Time);
    placeHead (headCell2, head2, head2TimeLabel, head2Time);
    placeHead (headCell3, head3, head3TimeLabel, head3Time);

    auto tapeContent = tapeGroup.getBounds().reduced (18, 22);
    const int tapeColWidth = tapeContent.getWidth() / 3;
    const int tapeColWidth = tapeContent.getWidth() / 4;
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), tapeAgeLabel, tapeAge);
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), wowLabel, wow);
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), flutterLabel, flutter);
    placeKnobWithLabel (tapeContent.reduced (4, 0), tapeSpeedLabel, tapeSpeed);
}

void ProjectTapeGhost60AudioProcessorEditor::timerCallback()
{
    meters.setMeters (processor.getMeters());
    transport.setTransport (processor.getTransportPhase(), processor.getHeadPositionsSeconds(), processor.getHeadEnableStates());
    valve6BR8.setButtonText (valve6BR8.getToggleState() ? "VALVE: 6BR8" : "VALVE: ECC83 / 12AX7");
}