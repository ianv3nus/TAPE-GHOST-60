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
    // The slider area is rarely square: draw in a square so every knob is round.
    bounds = bounds.withSizeKeepingCentre (radius * 2.0f, radius * 2.0f);
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Heavy, dark bakelite skirt with a machined brass retaining ring.
    g.setColour (juce::Colour (0x66000000));
    g.fillEllipse (bounds.translated (0.0f, 3.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffff8e6), centre.x, bounds.getY(),
                                             juce::Colour (0xffb9b098), centre.x, bounds.getBottom(), false));
    g.fillEllipse (bounds);
    g.setColour (juce::Colour (0xff3b2c1d));
    g.drawEllipse (bounds, 2.2f);

    auto face = bounds.reduced (radius * 0.16f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6efdc), face.getX(), face.getY(),
                                             juce::Colour (0xffcdc3a8), face.getRight(), face.getBottom(), true));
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
    g.setColour (juce::Colour (0xff17313c));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colour (0xffc6a66a));
    g.fillEllipse (centre.x - 3.0f, centre.y - 3.0f, 6.0f, 6.0f);
}

void ProjectTapeGhost60AudioProcessorEditor::VintageLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool pressed)
{
    auto area = button.getLocalBounds().toFloat().reduced (3.0f);
    const bool active = button.getToggleState();
    if (button.getComponentID() == "key")
    {
        auto key = area.withTrimmedTop (active ? 5.0f : 0.0f).withTrimmedBottom (active ? 0.0f : 5.0f);
        g.setColour (juce::Colour (0x88000000));
        g.fillRoundedRectangle (area, 4.0f);
        g.setColour (juce::Colour (active ? 0xffd9cfb4 : 0xfff3ecd8).brighter (highlighted ? 0.1f : 0.0f));
        g.fillRoundedRectangle (key, 4.0f);
        g.setColour (juce::Colour (active ? 0xffc2402c : 0xff8a8170));
        g.fillEllipse (key.getCentreX() - 4.0f, key.getY() + 7.0f, 8.0f, 8.0f);
        g.setColour (juce::Colour (0xff17313c));
        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        g.drawText (button.getButtonText(), key.withTrimmedTop (18.0f).toNearestInt(), juce::Justification::centred);
        return;
    }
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

    const float cell = bounds.getWidth() / 3.0f;
    drawVu (bounds.removeFromLeft (cell).reduced (3.0f, 0.0f), inputL, "INPUT");
    drawVu (bounds.removeFromLeft (cell).reduced (3.0f, 0.0f), outputL, "OUTPUT L");
    drawVu (bounds.reduced (3.0f, 0.0f), outputR, "OUTPUT R");
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::setTransport (float p, std::array<float, 3> heads, std::array<bool, 3> enables) noexcept
{
    phase = p; headSeconds = heads; headEnabled = enables; repaint();
}

void ProjectTapeGhost60AudioProcessorEditor::TransportComponent::paint (juce::Graphics& g)
{
    // Drawn on a 920 x 130 grid: tension arm on the left, guide roller on the right.
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 920.0f, (float) getHeight() / 130.0f));

    g.setColour (juce::Colour (0xff6f9fae));
    g.fillRoundedRectangle (52.0f, 16.0f, 32.0f, 110.0f, 16.0f);

    juce::Path loop;
    loop.startNewSubPath (68.0f, 16.0f);
    loop.lineTo (850.0f, 30.0f);
    loop.lineTo (850.0f, 58.0f);
    loop.lineTo (700.0f, 86.0f);
    loop.lineTo (140.0f, 86.0f);
    loop.lineTo (68.0f, 112.0f);
    loop.closeSubPath();
    g.setColour (juce::Colour (0xff6b4630));
    g.strokePath (loop, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved));

    // Rollers turn with the tape, so they follow the transport speed.
    const juce::Point<float> rollers[] = { { 68.0f, 30.0f }, { 68.0f, 106.0f }, { 844.0f, 44.0f } };
    for (const auto& p : rollers)
    {
        g.setColour (juce::Colour (0xffc9ced0));
        g.fillEllipse (p.x - 15.0f, p.y - 15.0f, 30.0f, 30.0f);
        const float angle = phase * juce::MathConstants<float>::twoPi * 12.0f;
        g.setColour (juce::Colour (0xff3a4448));
        g.drawLine (p.x, p.y, p.x + std::cos (angle) * 13.0f, p.y + std::sin (angle) * 13.0f, 3.0f);
    }

    const char* const names[] = { "Record", "1", "2", "3" };
    for (int i = 0; i < 4; ++i)
    {
        const float x = 170.0f + 145.0f * (float) i;
        const bool on = i == 0 || headEnabled[(size_t) (i - 1)];
        g.setColour (juce::Colour (0xffaeb6b9));
        g.fillRoundedRectangle (x - 22.0f, 72.0f, 44.0f, 36.0f, 5.0f);
        g.setColour (juce::Colour (on ? 0xffe0553d : 0xff4d5a60));
        g.fillEllipse (x - 5.0f, 95.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xfff3ecd8));
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText (names[i], juce::Rectangle<float> (x - 35.0f, 111.0f, 70.0f, 16.0f).toNearestInt(), juce::Justification::centred);
    }

    const auto splice = loop.getPointAlongPath (phase * loop.getLength());
    g.setColour (juce::Colour (0xffffe9a8));
    g.fillEllipse (splice.x - 5.0f, splice.y - 5.0f, 10.0f, 10.0f);
}

ProjectTapeGhost60AudioProcessorEditor::ProjectTapeGhost60AudioProcessorEditor (ProjectTapeGhost60AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizable (true, true);
    setResizeLimits (700, 476, 1500, 1020);
    getConstrainer()->setFixedAspectRatio (1000.0 / 680.0);
    setSize (1000, 680);

    auto setupSlider = [this] (juce::Slider& s, const juce::String& text)
    {
        addAndMakeVisible (s);
        s.setSliderStyle (knobStyle);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        s.setName (text);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xfff3ecd8));
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    };

    auto setupLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xfff3ecd8));
        l.setFont (juce::Font (juce::FontOptions (11.5f)));
        addAndMakeVisible (l);
    };

    setupSlider (inputGain, "INPUT"); setupSlider (echoLevel, "ECHO"); setupSlider (sustain, "SUSTAIN"); setupSlider (tapeAge, "TAPE AGE"); setupSlider (wow, "WOW"); setupSlider (flutter, "FLUTTER"); setupSlider (outputGain, "OUTPUT"); setupSlider (head1Time, "HEAD 1 ms"); setupSlider (head2Time, "HEAD 2 ms"); setupSlider (head3Time, "HEAD 3 ms"); setupSlider (tapeSpeed, "TAPE SPEED");
    tapeSpeed.setRange (0.5, 2.0, 0.001); tapeSpeed.setNumDecimalPlacesToDisplay (2); tapeSpeed.setTextValueSuffix (" x");
    for (auto* s : { &head1Time, &head2Time, &head3Time }) { s->setRange (25.0, 1200.0, 0.1); s->setNumDecimalPlacesToDisplay (1); s->setTextValueSuffix (" ms"); }
    setupLabel (inputLabel, "INPUT"); setupLabel (outputLabel, "OUTPUT"); setupLabel (echoLabel, "ECHO"); setupLabel (sustainLabel, "SUSTAIN"); setupLabel (tapeAgeLabel, "TAPE AGE"); setupLabel (wowLabel, "WOW"); setupLabel (flutterLabel, "FLUTTER"); setupLabel (head1TimeLabel, "HEAD 1 TIME"); setupLabel (head2TimeLabel, "HEAD 2 TIME"); setupLabel (head3TimeLabel, "HEAD 3 TIME"); setupLabel (tapeSpeedLabel, "TAPE SPEED");
    addAndMakeVisible (bypass);
    for (int i = 0; i < 3; ++i)
    {
        auto& key = headKeys[(size_t) i];
        key.setComponentID ("key");
        key.setButtonText ("Head " + juce::String (i + 1));
        addAndMakeVisible (key);
        headKeyAttachments[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, "HEAD " + juce::String (i + 1), key);
    }
    const auto addKnob = [this] (juce::Slider& s, const juce::String& id, bool showText)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (showText ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, true, 90, 18);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xfff3ecd8));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setPopupDisplayEnabled (! showText, false, this);
        addAndMakeVisible (s);
        extraAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, s));
    };
    addKnob (mix, "MIX", true);
    mixLabel.setText ("MIX", juce::dontSendNotification);
    mixLabel.setJustificationType (juce::Justification::centred);
    mixLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff3ecd8));
    addAndMakeVisible (mixLabel);
    for (int h = 0; h < 3; ++h)
    {
        addKnob (headLevels[(size_t) h], "HEAD " + juce::String (h + 1) + " LEVEL", false);
        addKnob (headDivs[(size_t) h], "HEAD " + juce::String (h + 1) + " DIV", true);
    }

    bypass.setButtonText ("BYPASS");
    valve6BR8.setButtonText ("VALVE: ECC83 / 12AX7");
    addAndMakeVisible (valve6BR8);
    inputJack.setButtonText ("INPUT 1 (HOT)"); addAndMakeVisible (inputJack);
    inputJackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "INPUT 1", inputJack);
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
    // Drawn on a 1000 x 680 grid and stretched to the window.
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1000.0f, (float) getHeight() / 680.0f));
    g.fillAll (juce::Colour (0xffb9bdb6));

    // Speckled cloth covering of the carrying case.
    juce::Random random (60);
    for (int i = 0; i < 5000; ++i)
    {
        g.setColour (juce::Colour (random.nextBool() ? 0xff8d928c : 0xffdcded6));
        g.fillRect (random.nextInt (1000), random.nextInt (680), 2, 2);
    }

    g.setColour (juce::Colour (0xff6f9fae));
    g.fillRoundedRectangle (20.0f, 14.0f, 960.0f, 86.0f, 8.0f);
    g.setColour (juce::Colour (0xff1d5266));
    g.fillRoundedRectangle (20.0f, 108.0f, 960.0f, 426.0f, 8.0f);
    g.fillRoundedRectangle (20.0f, 544.0f, 960.0f, 124.0f, 8.0f);
    g.setColour (juce::Colour (0xffc9ced0));
    g.drawRoundedRectangle (28.0f, 116.0f, 944.0f, 410.0f, 5.0f, 1.5f);
    for (float x : { 250.0f, 750.0f })
        g.fillRoundedRectangle (x - 22.0f, 97.0f, 44.0f, 15.0f, 3.0f);

    g.setColour (juce::Colour (0xfff8f3e2));
    g.setFont (juce::Font (juce::FontOptions (38.0f).withStyle ("Bold Italic")));
    g.drawText ("Tape Ghost 60", 44, 24, 420, 44, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText ("Valve tape echo with three playback heads", 46, 68, 420, 20, juce::Justification::centredLeft);
    for (int h = 0; h < 3; ++h)
        g.drawText ("VOL", 377 + h * 145, 466, 42, 16, juce::Justification::centred);
}

void ProjectTapeGhost60AudioProcessorEditor::resized()
{
    const auto scale = juce::AffineTransform::scale ((float) getWidth() / 1000.0f);
    const auto place = [scale] (juce::Component& comp, int x, int y, int w, int h)
    {
        comp.setTransform (scale);
        comp.setBounds (x, y, w, h);
    };
    const auto knob = [&place] (juce::Label& label, juce::Slider& slider, int x, int y)
    {
        place (label, x, y, 105, 18);
        place (slider, x, y + 18, 105, 92);
    };

    place (meters, 520, 22, 440, 70);
    place (transport, 40, 118, 920, 130);

    // One row of five main knobs.
    juce::Label* labels[] = { &inputLabel, &echoLabel, &sustainLabel, &mixLabel, &outputLabel };
    juce::Slider* mains[] = { &inputGain, &echoLevel, &sustain, &mix, &outputGain };
    for (int i = 0; i < 5; ++i)
    {
        place (*labels[i], 208 + i * 120, 254, 105, 18);
        place (*mains[i], 208 + i * 120, 272, 105, 84);
    }

    // One column per head: key, time, volume and pan.
    juce::Slider* times[] = { &head1Time, &head2Time, &head3Time };
    juce::Label* timeLabels[] = { &head1TimeLabel, &head2TimeLabel, &head3TimeLabel };
    for (int h = 0; h < 3; ++h)
    {
        const int x = 291 + h * 145;
        timeLabels[h]->setVisible (false);
        place (headKeys[(size_t) h], x, 366, 128, 46);
        place (*times[h], x, 418, 86, 76);
        place (headDivs[(size_t) h], x, 418, 86, 76);
        place (headLevels[(size_t) h], x + 86, 420, 42, 44);
        place (headPans[(size_t) h], x + 4, 500, 120, 20);
    }

    place (inputJack, 40, 268, 150, 44);
    place (bypass, 40, 372, 150, 44);
    place (valve6BR8, 40, 430, 220, 44);
    place (historic, 780, 372, 150, 44);
    place (tempoSync, 740, 430, 210, 44);

    knob (tapeAgeLabel, tapeAge, 208, 550);
    knob (wowLabel, wow, 368, 550);
    knob (flutterLabel, flutter, 528, 550);
    knob (tapeSpeedLabel, tapeSpeed, 688, 550);
}

void ProjectTapeGhost60AudioProcessorEditor::timerCallback()
{
    inputJack.setButtonText (inputJack.getToggleState() ? "INPUT 1 (HOT)" : "INPUT 2");
    const bool sync = tempoSync.getToggleState();
    const bool free = ! historic.getToggleState() && ! sync;
    juce::Slider* times[] = { &head1Time, &head2Time, &head3Time };
    for (int h = 0; h < 3; ++h)
    {
        times[h]->setVisible (! sync);
        times[h]->setEnabled (free);
        headDivs[(size_t) h].setVisible (sync);
    }
    tapeSpeed.setEnabled (free);
    meters.setMeters (processor.getMeters());
    transport.setTransport (processor.getTransportPhase(), processor.getHeadPositionsSeconds(), processor.getHeadEnableStates());
    valve6BR8.setButtonText (valve6BR8.getToggleState() ? "VALVE: 6BR8" : "VALVE: ECC83 / 12AX7");
}