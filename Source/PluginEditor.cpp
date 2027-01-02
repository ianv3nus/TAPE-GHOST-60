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
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (5.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Heavy, dark bakelite skirt with a machined brass retaining ring.
    g.setColour (juce::Colour (0x66000000));
    g.fillEllipse (bounds.translated (0.0f, 3.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8c49a), centre.x, bounds.getY(),
                                             juce::Colour (0xff57452e), centre.x, bounds.getBottom(), false));
    g.fillEllipse (bounds);
    g.setColour (juce::Colour (0xff3b2c1d));
    g.drawEllipse (bounds, 2.2f);

    auto face = bounds.reduced (radius * 0.16f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5145), face.getX(), face.getY(),
                                             juce::Colour (0xff11100e), face.getRight(), face.getBottom(), true));
    g.fillEllipse (face);
    g.setColour (juce::Colour (0xff8e7955));
    g.drawEllipse (face, 1.0f);

    // Fine calibration marks engraved into the faceplate.
    for (int i = 0; i <= 10; ++i)
    {
        const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
        const float inner = radius * 0.91f;
        const float outer = radius * ((i % 5 == 0) ? 1.08f : 1.02f);
        g.setColour (i % 5 == 0 ? juce::Colour (0xfff0dfb5) : juce::Colour (0xff806b49));
        g.drawLine (centre.x + std::sin (a) * inner, centre.y - std::cos (a) * inner,
                    centre.x + std::sin (a) * outer, centre.y - std::cos (a) * outer,
                    i % 5 == 0 ? 1.5f : 0.8f);
    }

    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -radius * 0.70f, 4.0f, radius * 0.43f, 1.5f);
    g.setColour (juce::Colour (0xfff4e6c7));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colour (0xffc6a66a));
    g.fillEllipse (centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f);
}

void ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool pressed)
{
    auto area = button.getLocalBounds().toFloat().reduced (3.0f);
    const bool active = button.getToggleState();
    const auto face = active ? juce::Colour (0xff8e2d20) : juce::Colour (0xff28231c);
    g.setColour (juce::Colour (0x77000000));
    g.fillRoundedRectangle (area.translated (0.0f, 2.0f), 4.0f);
    g.setGradientFill (juce::ColourGradient (face.brighter (highlighted ? 0.22f : 0.08f), area.getX(), area.getY(),
                                             face.darker (pressed ? 0.35f : 0.12f), area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (juce::Colour (0xffb99a60));
    g.drawRoundedRectangle (area, 4.0f, 1.2f);
    g.setColour (active ? juce::Colour (0xffffe7c0) : juce::Colour (0xffc9b994));
    g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1);
}

void ProjectTapeGhost60AudioProcessorEditor::MeterComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff241d16));
    auto bounds = getLocalBounds().toFloat().reduced (3.0f);
    const float gap = 5.0f;
    const float cellWidth = (bounds.getWidth() - gap * 3.0f) * 0.25f;

    auto drawVu = [&g] (juce::Rectangle<float> cell, float value, const juce::String& label)
    {
        g.setColour (juce::Colour (0xffa88952));
        g.drawRoundedRectangle (cell, 3.0f, 1.0f);
        auto dial = cell.reduced (4.0f);
        g.setColour (juce::Colour (0xffd7c39b));
        g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
        g.drawText (label, dial.removeFromTop (11.0f).toNearestInt(), juce::Justification::centred);
        const auto centre = juce::Point<float> (dial.getCentreX(), dial.getBottom() - 2.0f);
        const float radius = juce::jmax (8.0f, juce::jmin (dial.getWidth() * 0.46f, dial.getHeight() * 0.86f));
        const float start = -2.42f, end = -0.72f;
        juce::Path scale;
        scale.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, start, end, true);
        g.setColour (juce::Colour (0xffe3d3b2));
        g.strokePath (scale, juce::PathStrokeType (1.2f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = start + (end - start) * (float) i / 10.0f;
            const float r1 = radius * 0.84f, r2 = radius * ((i % 5 == 0) ? 1.0f : 0.93f);
            g.drawLine (centre.x + std::cos (a) * r1, centre.y + std::sin (a) * r1,
                        centre.x + std::cos (a) * r2, centre.y + std::sin (a) * r2, 0.8f);
        }
        const float needleAngle = start + (end - start) * juce::jlimit (0.0f, 1.0f, value);
        g.setColour (juce::Colour (0xffa52d20));
        g.drawLine (centre.x, centre.y, centre.x + std::cos (needleAngle) * radius * 0.78f,
                    centre.y + std::sin (needleAngle) * radius * 0.78f, 1.5f);
        g.setColour (juce::Colour (0xffd7c39b));
        g.fillEllipse (centre.x - 2.2f, centre.y - 2.2f, 4.4f, 4.4f);
    };

    auto cell = [&] (int index)
    {
        return juce::Rectangle<float> (bounds.getX() + (cellWidth + gap) * (float) index,
                                       bounds.getY(), cellWidth, bounds.getHeight());
    };
    drawVu (cell (0), inputL, "INPUT L");
    drawVu (cell (1), inputR, "INPUT R");
    drawVu (cell (2), outputL, "OUTPUT L");
    drawVu (cell (3), outputR, "OUTPUT R");
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::setTransport (float p, std::array<float, 3> heads, std::array<bool, 3> enables) noexcept
{
    phase = p; headSeconds = heads; headEnabled = enables; repaint();
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff17130f));
    auto r = getLocalBounds().toFloat().reduced (5.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff393027), r.getX(), r.getY(),
                                             juce::Colour (0xff15120e), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (juce::Colour (0xffa88952));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);

    const float cy = r.getCentreY();
    const float leftReelX = r.getX() + r.getWidth() * 0.13f;
    const float rightReelX = r.getRight() - r.getWidth() * 0.13f;
    const float reelRadius = juce::jmin (r.getHeight() * 0.34f, 18.0f);
    for (float rx : { leftReelX, rightReelX })
    {
        g.setColour (juce::Colour (0xff9a835d));
        g.drawEllipse (rx - reelRadius, cy - reelRadius, reelRadius * 2.0f, reelRadius * 2.0f, 1.3f);
        g.setColour (juce::Colour (0xffc9b994));
        g.drawEllipse (rx - 3.0f, cy - 3.0f, 6.0f, 6.0f, 1.0f);
    }

    const float tapeLeft = leftReelX + reelRadius;
    const float tapeRight = rightReelX - reelRadius;
    g.setColour (juce::Colour (0xffc7a96d));
    g.drawLine (tapeLeft, cy - 4.0f, tapeRight, cy - 4.0f, 2.0f);
    g.drawLine (tapeLeft, cy + 4.0f, tapeRight, cy + 4.0f, 2.0f);

    for (int i = 0; i < 3; ++i)
    {
        const float hx = tapeLeft + 12.0f + (tapeRight - tapeLeft - 24.0f) * (float) i / 2.0f;
        g.setColour (headEnabled[(size_t) i] ? juce::Colour (0xffb43a27) : juce::Colour (0xff6a5940));
        g.fillRoundedRectangle (hx - 4.0f, cy - 16.0f, 8.0f, 32.0f, 2.0f);
        g.setColour (juce::Colour (0xffe7d7b5));
        g.setFont (juce::Font (juce::FontOptions (9.0f).withStyle ("Bold")));
        g.drawText (juce::String (i + 1), hx - 6.0f, cy + 17.0f, 12.0f, 10.0f, juce::Justification::centred);
    }

    const float playX = tapeLeft + phase * (tapeRight - tapeLeft);
    g.setColour (juce::Colour (0xffffd58a));
    g.fillEllipse (playX - 3.0f, cy - 3.0f, 6.0f, 6.0f);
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
        group.setColour (juce::GroupComponent::outlineColourId, juce::Colour (0xff947444));
        group.setColour (juce::GroupComponent::textColourId, juce::Colour (0xff3a2918));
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
        l.setColour (juce::Label::textColourId, juce::Colour (0xff382718));
        l.setFont (juce::Font (juce::FontOptions (11.5f)));
        addAndMakeVisible (l);
    };

    setupSlider (inputGain, "INPUT"); setupSlider (echoLevel, "ECHO"); setupSlider (sustain, "SUSTAIN"); setupSlider (tapeAge, "TAPE AGE"); setupSlider (wow, "WOW"); setupSlider (flutter, "FLUTTER"); setupSlider (outputGain, "OUTPUT"); setupSlider (head1Time, "HEAD 1 ms"); setupSlider (head2Time, "HEAD 2 ms"); setupSlider (head3Time, "HEAD 3 ms"); setupSlider (tapeSpeed, "TAPE SPEED");
    tapeSpeed.setRange (0.5, 2.0, 0.001); tapeSpeed.setNumDecimalPlacesToDisplay (2); tapeSpeed.setTextValueSuffix (" x");
    for (auto* s : { &head1Time, &head2Time, &head3Time }) { s->setRange (25.0, 1200.0, 0.1); s->setNumDecimalPlacesToDisplay (1); s->setTextValueSuffix (" ms"); }
    setupLabel (inputLabel, "INPUT"); setupLabel (outputLabel, "OUTPUT"); setupLabel (echoLabel, "ECHO"); setupLabel (sustainLabel, "SUSTAIN"); setupLabel (tapeAgeLabel, "TAPE AGE"); setupLabel (wowLabel, "WOW"); setupLabel (flutterLabel, "FLUTTER"); setupLabel (head1TimeLabel, "HEAD 1 TIME"); setupLabel (head2TimeLabel, "HEAD 2 TIME"); setupLabel (head3TimeLabel, "HEAD 3 TIME"); setupLabel (tapeSpeedLabel, "TAPE SPEED");
    addAndMakeVisible (bypass);
    setupSlider (headSelector, "HEADS");
    headSelector.textFromValueFunction = [] (double v)
    {
        static const char* names[] = { "1", "2", "3", "1+2", "1+3", "2+3", "1+2+3" };
        return juce::String (names[juce::jlimit (0, 6, juce::roundToInt (v))]);
    };
    headSelector.setRange (0.0, 6.0, 1.0);
    headSelector.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    showHeadSelection();
    headSelector.updateText();
    headSelector.onValueChange = [this] { applyHeadSelection(); };
    bypass.setButtonText ("BYPASS");
    valve6BR8.setButtonText ("VALVE: ECC83 / 12AX7");
    addAndMakeVisible (valve6BR8);
    historic.setButtonText ("HISTORIC"); addAndMakeVisible (historic);
    historicAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "HISTORIC", historic);
    tempoSync.setButtonText ("SYNC TO DAW TEMPO"); addAndMakeVisible (tempoSync);

    inputGainAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "INPUT", inputGain);
    echoLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ECHO", echoLevel);
    sustainAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "SUSTAIN", sustain);
    tapeAgeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "TAPE AGE", tapeAge);
    wowAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "WOW", wow);
    flutterAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "FLUTTER", flutter);
    outputGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "OUTPUT", outputGain);
    bypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "BYPASS", bypass);
    valve6BR8Attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "VALVE 6BR8", valve6BR8);
    head1TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 1 TIME", head1Time);
    head2TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 2 TIME", head2Time);
    head3TimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "HEAD 3 TIME", head3Time);
    tapeSpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "TAPE SPEED", tapeSpeed);
    tempoSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "TEMPO SYNC", tempoSync);

    for (int h = 0; h < 3; ++h)
    {
        auto& pan = headPans[(size_t) h];
        pan.setSliderStyle (juce::Slider::LinearHorizontal);
        pan.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        pan.setPopupDisplayEnabled (true, true, this);
        pan.setDoubleClickReturnValue (true, 0.0);
        pan.setTooltip ("Pan head " + juce::String (h + 1));
        addAndMakeVisible (pan);
        headPanAttachments[(size_t) h] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, "HEAD " + juce::String (h + 1) + " PAN", pan);
    }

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
    auto bounds = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff17120e));

    // Dark, worn cabinet with subtle horizontal wood-grain lines.
    auto cabinet = bounds.reduced (3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff51402d), cabinet.getX(), cabinet.getY(),
                                             juce::Colour (0xff211912), cabinet.getRight(), cabinet.getBottom(), false));
    g.fillRoundedRectangle (cabinet, 12.0f);
    g.setColour (juce::Colour (0xff100c08));
    for (int i = 0; i < 22; ++i)
    {
        const float yy = cabinet.getY() + 8.0f + (float) i * (cabinet.getHeight() - 16.0f) / 22.0f;
        g.drawLine (cabinet.getX() + 5.0f, yy, cabinet.getRight() - 5.0f, yy + std::sin ((float) i * 0.7f) * 1.5f, 0.45f);
    }
    g.setColour (juce::Colour (0xff9b7844));
    g.drawRoundedRectangle (cabinet, 12.0f, 2.0f);

    auto face = cabinet.reduced (11.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0b77f), face.getX(), face.getY(),
                                             juce::Colour (0xff8f6e3d), face.getRight(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 7.0f);
    g.setColour (juce::Colour (0xffead9ad));
    g.drawRoundedRectangle (face.reduced (2.0f), 6.0f, 1.3f);

    // Four aged brass fasteners.
    for (auto point : { juce::Point<float> (face.getX() + 9.0f, face.getY() + 9.0f),
                        juce::Point<float> (face.getRight() - 9.0f, face.getY() + 9.0f),
                        juce::Point<float> (face.getX() + 9.0f, face.getBottom() - 9.0f),
                        juce::Point<float> (face.getRight() - 9.0f, face.getBottom() - 9.0f) })
    {
        g.setColour (juce::Colour (0xff59452b));
        g.fillEllipse (point.x - 3.5f, point.y - 3.5f, 7.0f, 7.0f);
        g.setColour (juce::Colour (0xffe4cf9e));
        g.drawLine (point.x - 2.0f, point.y + 1.0f, point.x + 2.0f, point.y - 1.0f, 1.0f);
    }

    auto badge = juce::Rectangle<float> (face.getCentreX() - 116.0f, face.getY() + 5.0f, 232.0f, 24.0f);
    g.setColour (juce::Colour (0xff241b13));
    g.fillRoundedRectangle (badge, 3.0f);
    g.setColour (juce::Colour (0xffe4cf9e));
    g.drawRoundedRectangle (badge, 3.0f, 1.0f);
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
    historic.setBounds (syncArea.removeFromLeft (syncArea.getWidth() * 2 / 5).reduced (2, 1));
    tempoSync.setBounds (syncArea.reduced (2, 1));
    headsContent.removeFromBottom (5);
    headSelector.setBounds (headsContent.removeFromTop (headsContent.getHeight() * 45 / 100));
    headsContent.removeFromTop (4);
    const int headCol = headsContent.getWidth() / 3;
    auto headCell1 = headsContent.removeFromLeft (headCol).reduced (3, 0);
    auto headCell2 = headsContent.removeFromLeft (headCol).reduced (3, 0);
    auto headCell3 = headsContent.reduced (3, 0);
    auto placeHead = [&] (juce::Rectangle<int> cell, juce::Label& label, juce::Slider& slider)
    {
        placeKnobWithLabel (cell, label, slider);
    };
    headPans[0].setBounds (headCell1.removeFromBottom (18));
    headPans[1].setBounds (headCell2.removeFromBottom (18));
    headPans[2].setBounds (headCell3.removeFromBottom (18));
    placeHead (headCell1, head1TimeLabel, head1Time);
    placeHead (headCell2, head2TimeLabel, head2Time);
    placeHead (headCell3, head3TimeLabel, head3Time);

    auto tapeContent = tapeGroup.getBounds().reduced (18, 22);
    const int tapeColWidth = tapeContent.getWidth() / 4;
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), tapeAgeLabel, tapeAge);
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), wowLabel, wow);
    placeKnobWithLabel (tapeContent.removeFromLeft (tapeColWidth).reduced (4, 0), flutterLabel, flutter);
    placeKnobWithLabel (tapeContent.reduced (4, 0), tapeSpeedLabel, tapeSpeed);
}

namespace
{
    // Bit 0 = head 1, bit 1 = head 2, bit 2 = head 3, in knob order.
    constexpr int headMasks[] = { 1, 2, 4, 3, 5, 6, 7 };
    const char* const headIds[] = { "HEAD 1", "HEAD 2", "HEAD 3" };
}

void ProjectTapeGhost60AudioProcessorEditor::applyHeadSelection()
{
    const int mask = headMasks[juce::jlimit (0, 6, juce::roundToInt (headSelector.getValue()))];
    for (int h = 0; h < 3; ++h)
        if (auto* p = processor.apvts.getParameter (headIds[h]))
        {
            const float v = (mask & (1 << h)) != 0 ? 1.0f : 0.0f;
            if ((p->getValue() > 0.5f) != (v > 0.5f))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (v);
                p->endChangeGesture();
            }
        }
}

// Keeps the knob in step with presets, automation and saved sessions.
void ProjectTapeGhost60AudioProcessorEditor::showHeadSelection()
{
    if (headSelector.isMouseButtonDown())
        return;
    const auto on = processor.getHeadEnableStates();
    const int mask = (on[0] ? 1 : 0) | (on[1] ? 2 : 0) | (on[2] ? 4 : 0);
    for (int i = 0; i < 7; ++i)
        if (headMasks[i] == mask)
            headSelector.setValue (i, juce::dontSendNotification);
}

void ProjectTapeGhost60AudioProcessorEditor::timerCallback()
{
    showHeadSelection();
    const bool free = ! historic.getToggleState();
    for (auto* control : std::initializer_list<juce::Component*> { &head1Time, &head2Time, &head3Time, &tapeSpeed, &tempoSync })
        control->setEnabled (free);
    meters.setMeters (processor.getMeters());
    transport.setTransport (processor.getTransportPhase(), processor.getHeadPositionsSeconds(), processor.getHeadEnableStates());
    valve6BR8.setButtonText (valve6BR8.getToggleState() ? "VALVE: 6BR8" : "VALVE: ECC83 / 12AX7");
}