#include "PluginEditor.h"

// ============================================================================
// Dynamic Multi-Theme LookAndFeel
// ============================================================================
DynamicStudioLookAndFeel::DynamicStudioLookAndFeel() {}

void DynamicStudioLookAndFeel::applyTheme (const ModelTheme& t)
{
    theme = t;
    setColour (juce::Slider::textBoxTextColourId,       t.textBoxText);
    setColour (juce::Slider::textBoxBackgroundColourId, t.textBoxBg);
    setColour (juce::Slider::textBoxOutlineColourId,    t.bayBorder);
    setColour (juce::TextButton::textColourOffId,       t.titleText);
    setColour (juce::TextButton::textColourOnId,        juce::Colours::white);
}

void DynamicStudioLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                 int x, int y, int width, int height,
                                                 float sliderPosProportional,
                                                 float rotaryStartAngle,
                                                 float rotaryEndAngle,
                                                 juce::Slider&)
{
    const float diameter = static_cast<float> (juce::jmin (width, height)) - 14.0f;
    const float radius   = diameter * 0.5f;
    const float cx       = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy       = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle    = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Track arc
    const float trackR = radius + 4.0f;
    juce::Path bgTrack;
    bgTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (theme.trackBg);
    g.strokePath (bgTrack, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valTrack;
    valTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (theme.accent);
    g.strokePath (valTrack, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Tick marks
    const int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float r1 = radius + 6.5f;
        const float r2 = radius + ((i % 5 == 0) ? 9.8f : 8.2f);
        g.setColour (theme.labelText.withAlpha ((i % 5 == 0) ? 0.72f : 0.36f));
        g.drawLine (cx + std::sin (tickAngle) * r1, cy - std::cos (tickAngle) * r1,
                    cx + std::sin (tickAngle) * r2, cy - std::cos (tickAngle) * r2,
                    (i % 5 == 0) ? 1.4f : 1.0f);
    }

    // Drop shadow
    g.setColour (juce::Colours::black.withAlpha (theme.isDarkFaceplate ? 0.45f : 0.18f));
    g.fillEllipse (cx - radius + 1.5f, cy - radius + 4.0f, diameter, diameter);

    // Outer machined collar
    juce::ColourGradient collarGrad (theme.knobCollarTop, cx - radius * 0.5f, cy - radius * 0.5f,
                                     theme.knobCollarBot, cx + radius * 0.6f, cy + radius * 0.6f, true);
    g.setGradientFill (collarGrad);
    g.fillEllipse (cx - radius, cy - radius, diameter, diameter);
    g.setColour (theme.knobCollarBot.darker (0.25f));
    g.drawEllipse (cx - radius, cy - radius, diameter, diameter, 1.0f);

    // Inner knob body
    const float bodyR = radius * 0.83f;
    juce::ColourGradient bodyGrad (theme.knobBodyTop, cx - bodyR * 0.45f, cy - bodyR * 0.45f,
                                   theme.knobBodyBot, cx + bodyR * 0.55f, cy + bodyR * 0.55f, false);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // Accent bevel ring
    const float capR = radius * 0.66f;
    g.setColour (theme.accent.withAlpha (0.50f));
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // Pointer indicator
    juce::Path pointer;
    const float pLen = bodyR * 0.84f;
    const float pW   = 2.5f;
    pointer.addRoundedRectangle (-pW * 0.5f, -pLen, pW, pLen * 0.55f, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (juce::Colour (0xfffaf6ee));
    g.fillPath (pointer);
}

void DynamicStudioLookAndFeel::drawToggleButton (juce::Graphics& g,
                                                 juce::ToggleButton& button,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool)
{
    const auto id = button.getComponentID();
    const bool state = button.getToggleState();
    auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);

    g.setColour (juce::Colours::black.withAlpha (0.14f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 1.8f), 12.0f);

    if (id == "bypass")
    {
        // state == true -> BYPASSED, false -> ACTIVE
        const bool isBypassed = state;
        const auto bgTop = isBypassed ? juce::Colour (0xffd9dde4) : juce::Colour (0xff232830);
        const auto bgBot = isBypassed ? juce::Colour (0xffc6ccd6) : juce::Colour (0xff14171c);
        juce::ColourGradient grad (bgTop, bounds.getX(), bounds.getY(), bgBot, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 12.0f);

        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : (isBypassed ? juce::Colour (0xffa9b1bd) : juce::Colour (0xff3c434f)));
        g.drawRoundedRectangle (bounds, 12.0f, 1.2f);

        const float ledR = 4.2f;
        const float ledX = bounds.getX() + 13.0f;
        const float ledY = bounds.getCentreY();
        if (! isBypassed)
        {
            g.setColour (juce::Colour (0xff2ecc71).withAlpha (0.35f));
            g.fillEllipse (ledX - ledR * 1.9f, ledY - ledR * 1.9f, ledR * 3.8f, ledR * 3.8f);
            g.setColour (juce::Colour (0xff34d399));
            g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xffa65a5a).withAlpha (0.45f));
            g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        }

        g.setColour (isBypassed ? juce::Colour (0xff4d5460) : juce::Colour (0xfff4f6f9));
        g.setFont (juce::Font (10.5f, juce::Font::bold));
        g.drawText (isBypassed ? "BYPASS" : "ACTIVE", bounds.withTrimmedLeft (20.0f).withTrimmedRight (5.0f), juce::Justification::centred);
    }
    else
    {
        // Hardware mode switch (COMPRESS/LIMIT or STEREO/M-S)
        const auto bgTop = state ? theme.accent.brighter (0.12f) : theme.textBoxBg;
        const auto bgBot = state ? theme.accent.darker (0.15f)   : theme.textBoxBg.darker (0.08f);
        juce::ColourGradient grad (bgTop, bounds.getX(), bounds.getY(), bgBot, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 12.0f);

        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : theme.bayBorder);
        g.drawRoundedRectangle (bounds, 12.0f, 1.1f);

        juce::String label;
        if (id == "limit")   label = state ? "LIMIT"    : "COMPRESS";
        if (id == "ms_mode") label = state ? "MID/SIDE" : "STEREO";

        g.setColour (state ? juce::Colours::white : theme.labelText);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText (label, bounds, juce::Justification::centred);
    }
}

void DynamicStudioLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                     juce::Button& button,
                                                     const juce::Colour&,
                                                     bool shouldDrawButtonAsHighlighted,
                                                     bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn = button.getToggleState();

    if (isOn)
    {
        g.setColour (theme.accent);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (theme.accent.darker (0.25f));
        g.drawRoundedRectangle (bounds, 6.0f, 1.1f);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? theme.bayBg.brighter (0.05f) : theme.textBoxBg);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (shouldDrawButtonAsHighlighted ? theme.accent : theme.bayBorder);
        g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
    }
}

// ============================================================================
// Illuminated Studio VU Meter
// ============================================================================
StudioVuMeter::StudioVuMeter() {}

void StudioVuMeter::setState (float newGrDb, bool isBypassed)
{
    bypassed = isBypassed;
    const float target = isBypassed ? 0.0f : juce::jlimit (-20.0f, 0.0f, newGrDb);
    const float coeff  = (target < displayedGrDb) ? 0.55f : 0.16f;
    displayedGrDb += coeff * (target - displayedGrDb);
    repaint();
}

void StudioVuMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), 9.0f);

    juce::ColourGradient bezelGrad (juce::Colour (0xff2b3038), bounds.getX(), bounds.getY(),
                                    juce::Colour (0xff15181d), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (bezelGrad);
    g.fillRoundedRectangle (bounds, 9.0f);

    g.setColour (theme.accent.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 8.5f, 1.2f);

    auto face = bounds.reduced (7.0f);

    const auto topCol = bypassed ? juce::Colour (0xffcfd3da) : theme.vuTop;
    const auto botCol = bypassed ? juce::Colour (0xffaeb4be) : theme.vuBot;
    juce::ColourGradient bgGrad (topCol, face.getCentreX(), face.getY() + 8.0f,
                                 botCol, face.getCentreX(), face.getBottom(), true);
    g.setGradientFill (bgGrad);
    g.fillRoundedRectangle (face, 4.5f);

    const float pivotX = face.getCentreX();
    const float pivotY = face.getBottom() + face.getHeight() * 0.28f;
    const float arcR   = face.getHeight() * 0.92f;

    const float minAngle = juce::degreesToRadians (-42.0f);
    const float maxAngle = juce::degreesToRadians ( 42.0f);

    auto dbToAngle = [=] (float db)
    {
        const float norm   = juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 20.0f);
        const float curved = std::pow (norm, 0.82f);
        return minAngle + curved * (maxAngle - minAngle);
    };

    juce::Path arcPath;
    arcPath.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, minAngle, maxAngle, true);
    g.setColour (juce::Colour (0xff242830));
    g.strokePath (arcPath, juce::PathStrokeType (1.5f));

    juce::Path redArc;
    redArc.addCentredArc (pivotX, pivotY, arcR - 3.5f, arcR - 3.5f, 0.0f, minAngle, dbToAngle (-10.0f), true);
    g.setColour (bypassed ? juce::Colour (0xff8a6565) : juce::Colour (0xffc0392b));
    g.strokePath (redArc, juce::PathStrokeType (3.0f));

    const float marks[] = { -20.0f, -15.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f, 0.0f };
    g.setFont (juce::Font (11.0f, juce::Font::bold));

    for (float db : marks)
    {
        const float a = dbToAngle (db);
        const bool isRed = (db <= -10.0f);
        g.setColour (isRed
            ? (bypassed ? juce::Colour (0xff7d5a5a) : juce::Colour (0xffb52b20))
            : juce::Colour (0xff20242a));

        const float x1 = pivotX + std::sin (a) * (arcR - 5.0f);
        const float y1 = pivotY - std::cos (a) * (arcR - 5.0f);
        const float x2 = pivotX + std::sin (a) * (arcR + 5.0f);
        const float y2 = pivotY - std::cos (a) * (arcR + 5.0f);
        g.drawLine (x1, y1, x2, y2, 1.5f);

        const float tx = pivotX + std::sin (a) * (arcR + 15.0f);
        const float ty = pivotY - std::cos (a) * (arcR + 15.0f);
        g.drawText (juce::String (static_cast<int> (std::abs (db))),
                    static_cast<int> (tx - 12.0f), static_cast<int> (ty - 7.0f), 24, 14,
                    juce::Justification::centred);
    }

    g.setColour (juce::Colour (0xff3a3e46));
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawText ("GAIN REDUCTION", face.withTrimmedTop (face.getHeight() * 0.48f).withHeight (15.0f), juce::Justification::centred);
    g.setFont (juce::Font (9.5f));
    g.drawText (bypassed ? "BYPASSED" : theme.displayName, face.withTrimmedTop (face.getHeight() * 0.62f).withHeight (14.0f), juce::Justification::centred);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());

        const float needleAngle = dbToAngle (displayedGrDb);
        const float nx = pivotX + std::sin (needleAngle) * (arcR + 6.0f);
        const float ny = pivotY - std::cos (needleAngle) * (arcR + 6.0f);

        g.setColour (juce::Colours::black.withAlpha (0.20f));
        g.drawLine (pivotX + 2.0f, pivotY + 2.0f, nx + 2.0f, ny + 2.0f, 2.2f);

        g.setColour (juce::Colour (0xff191c22));
        g.drawLine (pivotX, pivotY, nx, ny, 2.0f);

        g.setColour (juce::Colour (0xff23272f));
        g.fillEllipse (pivotX - 18.0f, face.getBottom() - 10.0f, 36.0f, 24.0f);
    }

    juce::ColourGradient glass (juce::Colours::white.withAlpha (0.28f), face.getX(), face.getY(),
                                juce::Colours::transparentWhite, face.getX(), face.getY() + face.getHeight() * 0.35f, false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (face, 4.5f);

    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawRoundedRectangle (face, 4.5f, 1.5f);

    g.setColour (juce::Colour (0xff2c3038).withAlpha (0.85f));
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText (juce::String (displayedGrDb, 1) + " dB",
                face.reduced (7.0f, 4.0f), juce::Justification::bottomRight);
}

// ============================================================================
// 4 Distinct Hardware Emulation Themes (Dynamic Background Color)
// ============================================================================
ModelTheme VariMu670AudioProcessorEditor::getThemeForModel (int modelIndex)
{
    switch (modelIndex)
    {
        case 1: // Solaris Mu (Inspired by iconic Silver-Blue Mastering Vari-Mu)
            return {
                "SOLARIS MU", "MASTERING TUBE LIMITER  |  BY JOAQUIN BONILLA",
                juce::Colour (0xffdbe6f2), juce::Colour (0xffb7c9de),
                juce::Colour (0xffcddbeb), juce::Colour (0xff9ab0ca),
                juce::Colour (0xff8ea6c2), juce::Colour (0xff205b9c),
                juce::Colour (0xff102640), juce::Colour (0xff1b3554),
                juce::Colour (0xfff4f8fc), juce::Colour (0xff9eb2c9),
                juce::Colour (0xff233447), juce::Colour (0xff101a26),
                juce::Colour (0xffa8bcd4), juce::Colour (0xffe6eff7), juce::Colour (0xff102640),
                juce::Colour (0xfff2f8ff), juce::Colour (0xffcbe0f5),
                false
            };

        case 2: // Vintage 176 (Warm Cream & Copper Studio Tube)
            return {
                "VINTAGE 176", "VARIABLE-BIAS TUBE COMPRESSOR  |  BY JOAQUIN BONILLA",
                juce::Colour (0xfff5efe2), juce::Colour (0xffe3d6be),
                juce::Colour (0xffede4d1), juce::Colour (0xffc9b899),
                juce::Colour (0xffbfa984), juce::Colour (0xffa85a2a),
                juce::Colour (0xff2e2116), juce::Colour (0xff473322),
                juce::Colour (0xfffffaf0), juce::Colour (0xffc4b295),
                juce::Colour (0xff3b2d22), juce::Colour (0xff1c1510),
                juce::Colour (0xffd1c2a7), juce::Colour (0xfff7f1e6), juce::Colour (0xff2e2116),
                juce::Colour (0xfffff5d9), juce::Colour (0xffe6c78c),
                false
            };

        case 3: // Brit 436 (Classic British Studio Olive-Green & Brass)
            return {
                "BRIT 436", "VINTAGE BRITISH VARI-MU  |  BY JOAQUIN BONILLA",
                juce::Colour (0xff3c4c43), juce::Colour (0xff26332c),
                juce::Colour (0xff314038), juce::Colour (0xff52665b),
                juce::Colour (0xff5c7065), juce::Colour (0xffd4a94e),
                juce::Colour (0xfff2ebd9), juce::Colour (0xffd9d4c3),
                juce::Colour (0xffb8c2ba), juce::Colour (0xff66736a),
                juce::Colour (0xff282e2a), juce::Colour (0xff121714),
                juce::Colour (0xff4c5e54), juce::Colour (0xff1f2923), juce::Colour (0xfff2ebd9),
                juce::Colour (0xfffdf2d2), juce::Colour (0xffd9b468),
                true
            };

        default: // 0: JB-White (Signature Pearl White & Champagne Gold)
            return {
                "JB-WHITE", "SIGNATURE VARI-MU COMPRESSOR  |  BY JOAQUIN BONILLA",
                juce::Colour (0xfffafbfc), juce::Colour (0xffe8ecf2),
                juce::Colour (0xfff1f3f7), juce::Colour (0xffd4dae3),
                juce::Colour (0xffcbd2dc), juce::Colour (0xffb88c46),
                juce::Colour (0xff191d24), juce::Colour (0xff2a303b),
                juce::Colour (0xffffffff), juce::Colour (0xffbcc3ce),
                juce::Colour (0xff3b4049), juce::Colour (0xff1a1d23),
                juce::Colour (0xffd2d7e0), juce::Colour (0xffe9ecf1), juce::Colour (0xff1b2028),
                juce::Colour (0xfffffaf0), juce::Colour (0xffe8d7b7),
                false
            };
    }
}

// ============================================================================
// Main Plugin Editor (820 x 490)
// ============================================================================
VariMu670AudioProcessorEditor::VariMu670AudioProcessorEditor (VariMu670AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&studioLnf);

    addAndMakeVisible (vuMeter);

    // Preset bar controls
    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
    presetMenuBtn.onClick = [this] { openPresetMenu(); };
    addAndMakeVisible (presetMenuBtn);

    prevPresetBtn.onClick = [this] { stepFactoryPreset (-1); };
    nextPresetBtn.onClick = [this] { stepFactoryPreset ( 1); };
    savePresetBtn.onClick = [this] { openSavePresetDialog(); };
    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);

    // 4 Emulation Model Buttons
    const char* modelLabels[4] = { "JB-WHITE", "SOLARIS MU", "VINTAGE 176", "BRIT 436" };
    for (int i = 0; i < 4; ++i)
    {
        modelBtns[i].setButtonText (modelLabels[i]);
        modelBtns[i].setClickingTogglesState (false);
        modelBtns[i].onClick = [this, i]
        {
            if (auto* param = audioProcessor.apvts.getParameter ("model"))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (i)));
        };
        addAndMakeVisible (modelBtns[i]);
    }

    // Hardware toggle switches
    limitButton.setComponentID  ("limit");
    msButton.setComponentID     ("ms_mode");
    bypassButton.setComponentID ("bypass");
    limitButton.setClickingTogglesState  (true);
    msButton.setClickingTogglesState     (true);
    bypassButton.setClickingTogglesState (true);
    addAndMakeVisible (limitButton);
    addAndMakeVisible (msButton);
    addAndMakeVisible (bypassButton);

    // 10 Knobs
    setupKnob (inputSlider,   inputLabel,   "INPUT",      " dB");
    setupKnob (outputSlider,  outputLabel,  "OUTPUT",     " dB");
    setupKnob (threshSlider,  threshLabel,  "THRESHOLD",  " dB");
    setupKnob (biasSlider,    biasLabel,    "DC BIAS",    " %");
    setupKnob (scHpfSlider,   scHpfLabel,   "SC HPF",     " Hz");
    setupKnob (attackSlider,  attackLabel,  "ATTACK",     " ms");
    setupKnob (releaseSlider, releaseLabel, "RELEASE",    " ms");
    setupKnob (warmthSlider,  warmthLabel,  "TUBE DRIVE", " %");
    setupKnob (airSlider,     airLabel,     "TRAFO AIR",  " dB");
    setupKnob (mixSlider,     mixLabel,     "MIX",        " %");

    auto& apvts = audioProcessor.apvts;
    inputAtt   = std::make_unique<SliderAtt> (apvts, "input",   inputSlider);
    outputAtt  = std::make_unique<SliderAtt> (apvts, "output",  outputSlider);
    threshAtt  = std::make_unique<SliderAtt> (apvts, "thresh",  threshSlider);
    biasAtt    = std::make_unique<SliderAtt> (apvts, "bias",    biasSlider);
    scHpfAtt   = std::make_unique<SliderAtt> (apvts, "sc_hpf",  scHpfSlider);
    attackAtt  = std::make_unique<SliderAtt> (apvts, "attack",  attackSlider);
    releaseAtt = std::make_unique<SliderAtt> (apvts, "release", releaseSlider);
    warmthAtt  = std::make_unique<SliderAtt> (apvts, "warmth",  warmthSlider);
    airAtt     = std::make_unique<SliderAtt> (apvts, "air",     airSlider);
    mixAtt     = std::make_unique<SliderAtt> (apvts, "mix",     mixSlider);

    limitAtt   = std::make_unique<ButtonAtt> (apvts, "limit",   limitButton);
    msAtt      = std::make_unique<ButtonAtt> (apvts, "ms_mode", msButton);
    bypassAtt  = std::make_unique<ButtonAtt> (apvts, "bypass",  bypassButton);

    applyCurrentTheme (static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("model")->load())));
    setSize (820, 490);
    startTimerHz (30);
}

VariMu670AudioProcessorEditor::~VariMu670AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VariMu670AudioProcessorEditor::applyCurrentTheme (int modelIndex)
{
    displayedModelIndex = modelIndex;
    currentTheme = getThemeForModel (modelIndex);
    studioLnf.applyTheme (currentTheme);
    vuMeter.setTheme (currentTheme);

    juce::Label* allLabels[] = {
        &inputLabel, &outputLabel, &threshLabel, &biasLabel,
        &scHpfLabel, &attackLabel, &releaseLabel, &warmthLabel, &airLabel, &mixLabel
    };
    for (auto* lbl : allLabels)
        lbl->setColour (juce::Label::textColourId, currentTheme.labelText);

    juce::Slider* allSliders[] = {
        &inputSlider, &outputSlider, &threshSlider, &biasSlider,
        &scHpfSlider, &attackSlider, &releaseSlider, &warmthSlider, &airSlider, &mixSlider
    };
    for (auto* s : allSliders)
    {
        s->setColour (juce::Slider::textBoxTextColourId,       currentTheme.textBoxText);
        s->setColour (juce::Slider::textBoxBackgroundColourId, currentTheme.textBoxBg);
        s->setColour (juce::Slider::textBoxOutlineColourId,    currentTheme.bayBorder);
    }

    for (int i = 0; i < 4; ++i)
    {
        modelBtns[i].setToggleState (i == modelIndex, juce::dontSendNotification);
        modelBtns[i].setColour (juce::TextButton::textColourOffId, currentTheme.labelText);
        modelBtns[i].setColour (juce::TextButton::textColourOnId,  juce::Colours::white);
    }

    presetMenuBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    prevPresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    nextPresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);
    savePresetBtn.setColour (juce::TextButton::textColourOffId, currentTheme.titleText);

    repaint();
}

void VariMu670AudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label,
                                               const juce::String& title, const juce::String& suffix)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 17);
    slider.setTextValueSuffix (suffix);
    addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (11.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void VariMu670AudioProcessorEditor::openPresetMenu()
{
    juce::PopupMenu rootMenu;
    juce::PopupMenu jbMenu;

    const auto& presets = audioProcessor.presetManager.getFactoryPresets();
    const auto categories = audioProcessor.presetManager.getCategories();

    for (const auto& cat : categories)
    {
        juce::PopupMenu catMenu;
        for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        {
            if (presets[static_cast<size_t> (i)].category == cat)
                catMenu.addItem (1000 + i, presets[static_cast<size_t> (i)].name);
        }
        jbMenu.addSubMenu (cat, catMenu);
    }

    rootMenu.addSubMenu ("Joaquin Bonilla", jbMenu);

    // User saved presets
    const auto userFiles = audioProcessor.presetManager.getUserPresetFiles();
    juce::PopupMenu userMenu;
    if (userFiles.isEmpty())
    {
        userMenu.addItem (-1, "(Sin presets guardados)", false);
    }
    else
    {
        for (int i = 0; i < userFiles.size(); ++i)
            userMenu.addItem (2000 + i, userFiles[i].getFileNameWithoutExtension());
    }
    rootMenu.addSubMenu ("Mis Presets", userMenu);

    rootMenu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetMenuBtn),
        [this, userFiles] (int result)
        {
            if (result >= 1000 && result < 2000)
            {
                currentFactoryIdx = result - 1000;
                audioProcessor.presetManager.applyFactoryPreset (currentFactoryIdx);
                presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
            }
            else if (result >= 2000)
            {
                const int idx = result - 2000;
                if (idx >= 0 && idx < userFiles.size())
                {
                    audioProcessor.presetManager.loadUserPreset (userFiles[idx]);
                    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
                }
            }
        });
}

void VariMu670AudioProcessorEditor::stepFactoryPreset (int delta)
{
    const int count = static_cast<int> (audioProcessor.presetManager.getFactoryPresets().size());
    if (count == 0) return;

    currentFactoryIdx = (currentFactoryIdx + delta + count) % count;
    audioProcessor.presetManager.applyFactoryPreset (currentFactoryIdx);
    presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
}

void VariMu670AudioProcessorEditor::openSavePresetDialog()
{
    auto* aw = new juce::AlertWindow ("Guardar Preset",
                                      "Escribe un nombre para guardar tu configuracion:",
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("presetName", "Mi VariMu", "Nombre:");
    aw->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int result)
    {
        if (result == 1)
        {
            const auto name = aw->getTextEditorContents ("presetName");
            if (audioProcessor.presetManager.saveUserPreset (name))
                presetMenuBtn.setButtonText (audioProcessor.presetManager.getCurrentPresetName() + "  v");
        }
    }), true);
}

void VariMu670AudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r) const
{
    juce::ColourGradient grad (currentTheme.knobCollarTop, cx - r * 0.45f, cy - r * 0.45f,
                               currentTheme.knobCollarBot, cx + r * 0.55f, cy + r * 0.55f, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (currentTheme.knobCollarBot.darker (0.3f));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    g.drawLine (cx - r * 0.6f, cy - r * 0.35f, cx + r * 0.6f, cy + r * 0.35f, 1.4f);
}

void VariMu670AudioProcessorEditor::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    // Dynamic brushed faceplate background
    juce::ColourGradient bg (currentTheme.bgTop, 0.0f, 0.0f,
                             currentTheme.bgBot, 0.0f, area.getBottom(), false);
    g.setGradientFill (bg);
    g.fillAll();

    g.setColour ((currentTheme.isDarkFaceplate ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 0.0f, area.getWidth());

    // Top preset & utility bar strip
    g.setColour (currentTheme.bayBg.withAlpha (0.85f));
    g.fillRect (0.0f, 0.0f, area.getWidth(), 44.0f);
    g.setColour (currentTheme.bayBorder);
    g.drawLine (0.0f, 44.0f, area.getWidth(), 44.0f, 1.0f);

    // Inner studio frame
    auto frameArea = area.withTrimmedTop (44.0f).reduced (12.0f);
    g.setColour (currentTheme.frameOuter);
    g.drawRoundedRectangle (frameArea, 8.0f, 1.2f);
    g.setColour (currentTheme.accent.withAlpha (0.50f));
    g.drawRoundedRectangle (frameArea.reduced (3.0f), 6.0f, 1.0f);

    // Lower control bay
    auto lowerBay = juce::Rectangle<float> (26.0f, 322.0f, area.getWidth() - 52.0f, 140.0f);
    g.setColour (currentTheme.bayBg);
    g.fillRoundedRectangle (lowerBay, 8.0f);
    g.setColour (currentTheme.bayBorder);
    g.drawRoundedRectangle (lowerBay, 8.0f, 1.0f);

    // Corner screws
    drawScrew (g, 26.0f, 68.0f, 5.5f);
    drawScrew (g, area.getWidth() - 26.0f, 68.0f, 5.5f);
    drawScrew (g, 26.0f, area.getHeight() - 24.0f, 5.5f);
    drawScrew (g, area.getWidth() - 26.0f, area.getHeight() - 24.0f, 5.5f);

    // Brand Header
    g.setColour (currentTheme.titleText);
    g.setFont (juce::Font (21.0f, juce::Font::bold));
    g.drawText ("VARIMU", 0, 56, getWidth(), 24, juce::Justification::centred);

    g.setColour (currentTheme.accent);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText (currentTheme.subtitle, 0, 80, getWidth(), 14, juce::Justification::centred);

    // Left brand tag in top bar
    g.setColour (currentTheme.labelText.withAlpha (0.85f));
    g.setFont (juce::Font (11.5f, juce::Font::bold));
    g.drawText ("JOAQUIN BONILLA AUDIO", 16, 0, 180, 44, juce::Justification::centredLeft);
}

void VariMu670AudioProcessorEditor::resized()
{
    // --- Top Preset Bar (height 44) ---
    prevPresetBtn.setBounds (210, 9,  28, 26);
    presetMenuBtn.setBounds (242, 9, 250, 26);
    nextPresetBtn.setBounds (496, 9,  28, 26);
    savePresetBtn.setBounds (532, 9,  76, 26);
    bypassButton.setBounds  (getWidth() - 108, 9, 92, 26);

    // --- Upper Section: INPUT | VU METER + CIRCUIT SELECTOR | OUTPUT ---
    vuMeter.setBounds (256, 102, 308, 144);

    // 4 Circuit Emulation Selector Buttons directly under VU Meter
    const int mBarX = 216, mBarY = 256, mGap = 8, mW = 91, mH = 24;
    for (int i = 0; i < 4; ++i)
        modelBtns[i].setBounds (mBarX + i * (mW + mGap), mBarY, mW, mH);

    // Mode Toggles under circuit selector: COMPRESS/LIMIT & STEREO/MID-SIDE
    limitButton.setBounds (312, 288, 94, 24);
    msButton.setBounds    (414, 288, 94, 24);

    // Large I/O Knobs flanking the VU Meter
    inputLabel.setBounds  (54, 114, 136, 18);
    inputSlider.setBounds (54, 134, 136, 134);

    outputLabel.setBounds  (getWidth() - 190, 114, 136, 18);
    outputSlider.setBounds (getWidth() - 190, 134, 136, 134);

    // --- Lower Control Bay: 8 Secondary Vari-Mu Knobs ---
    juce::Slider* bottomSliders[] = {
        &threshSlider, &biasSlider, &scHpfSlider, &attackSlider,
        &releaseSlider, &warmthSlider, &airSlider, &mixSlider
    };
    juce::Label* bottomLabels[] = {
        &threshLabel, &biasLabel, &scHpfLabel, &attackLabel,
        &releaseLabel, &warmthLabel, &airLabel, &mixLabel
    };

    const int marginX = 34;
    const int totalW  = getWidth() - marginX * 2;
    const int colW    = totalW / 8;

    for (int i = 0; i < 8; ++i)
    {
        const int x = marginX + i * colW;
        bottomLabels[i]->setBounds  (x, 332, colW, 18);
        bottomSliders[i]->setBounds (x + 2, 352, colW - 4, 100);
    }
}

void VariMu670AudioProcessorEditor::timerCallback()
{
    const int modelNow = static_cast<int> (std::round (audioProcessor.apvts.getRawParameterValue ("model")->load()));
    if (modelNow != displayedModelIndex)
        applyCurrentTheme (modelNow);

    vuMeter.setState (audioProcessor.getGainReductionDb(), audioProcessor.isBypassedNow());
}
