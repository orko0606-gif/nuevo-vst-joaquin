#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

struct ModelTheme
{
    juce::String displayName;
    juce::String subtitle;
    juce::Colour bgTop;
    juce::Colour bgBot;
    juce::Colour bayBg;
    juce::Colour bayBorder;
    juce::Colour frameOuter;
    juce::Colour accent;
    juce::Colour titleText;
    juce::Colour labelText;
    juce::Colour knobCollarTop;
    juce::Colour knobCollarBot;
    juce::Colour knobBodyTop;
    juce::Colour knobBodyBot;
    juce::Colour trackBg;
    juce::Colour textBoxBg;
    juce::Colour textBoxText;
    juce::Colour vuTop;
    juce::Colour vuBot;
    bool         isDarkFaceplate;
};

class DynamicStudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DynamicStudioLookAndFeel();
    void applyTheme (const ModelTheme& t);

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g,
                           juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

private:
    ModelTheme theme;
};

class StudioVuMeter : public juce::Component
{
public:
    StudioVuMeter();
    void setTheme (const ModelTheme& t) { theme = t; repaint(); }
    void setState (float newGrDb, bool isBypassed);
    void paint (juce::Graphics& g) override;

private:
    ModelTheme theme;
    float displayedGrDb = 0.0f;
    bool  bypassed = false;
};

class VariMu670AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit VariMu670AudioProcessorEditor (VariMu670AudioProcessor&);
    ~VariMu670AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static ModelTheme getThemeForModel (int modelIndex);
    void applyCurrentTheme (int modelIndex);
    void timerCallback() override;
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& title, const juce::String& suffix);
    void drawScrew (juce::Graphics& g, float cx, float cy, float radius) const;

    void openPresetMenu();
    void openSavePresetDialog();
    void stepFactoryPreset (int delta);

    VariMu670AudioProcessor& audioProcessor;
    DynamicStudioLookAndFeel studioLnf;
    ModelTheme currentTheme;
    int displayedModelIndex = -1;
    int currentFactoryIdx   = 0;

    StudioVuMeter vuMeter;

    // Top Preset Bar
    juce::TextButton presetMenuBtn { "Joaquin Bonilla  v" };
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "Guardar" };

    // Model selector buttons (4 Vari-Mu circuits)
    juce::TextButton modelBtns[4];

    // Hardware toggle switches
    juce::ToggleButton limitButton;   // COMPRESS / LIMIT
    juce::ToggleButton msButton;      // STEREO / M-S
    juce::ToggleButton bypassButton;  // ACTIVE / BYPASS

    // 10 Knobs
    juce::Slider inputSlider, outputSlider;
    juce::Slider threshSlider, biasSlider, scHpfSlider, attackSlider, releaseSlider, warmthSlider, airSlider, mixSlider;

    juce::Label inputLabel, outputLabel;
    juce::Label threshLabel, biasLabel, scHpfLabel, attackLabel, releaseLabel, warmthLabel, airLabel, mixLabel;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> inputAtt, outputAtt;
    std::unique_ptr<SliderAtt> threshAtt, biasAtt, scHpfAtt, attackAtt, releaseAtt, warmthAtt, airAtt, mixAtt;
    std::unique_ptr<ButtonAtt> limitAtt, msAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VariMu670AudioProcessorEditor)
};
