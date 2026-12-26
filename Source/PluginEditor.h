#pragma once
#include "PluginProcessor.h"

// Todo se dibuja en las coordenadas de la imagen de referencia (1536x1024)
// y se escala al tamaño real de la ventana (760x490).
class LimiterLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LimiterLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawComboBoxTextWhenNothingSelected (juce::Graphics&, juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

class Canvas : public juce::Component, private juce::Timer
{
public:
    explicit Canvas (LimiterJMProcessor&);
    ~Canvas() override;
    void paint (juce::Graphics&) override;
    std::function<void()> onScaleChanged;

private:
    void timerCallback() override;
    void choosePreset (int);
    void savePreset();
    void openPreset();
    void showSettings();

    LimiterJMProcessor& processor;
    juce::Slider knobs[4];
    juce::TextButton presetButtons[numPresets], save, open, settings;
    juce::ComboBox presetBox, modeBox;
    juce::ToggleButton knee;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAttach[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> kneeAttach;
    std::unique_ptr<juce::FileChooser> chooser;
    float levels[4] { -100.0f, -100.0f, -100.0f, -100.0f };
    juce::String values[4];
    int shownPreset = -2;
};

class LimiterJMEditor : public juce::AudioProcessorEditor
{
public:
    explicit LimiterJMEditor (LimiterJMProcessor&);
    ~LimiterJMEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff160a26)); }

private:
    LimiterJMProcessor& processor;
    LimiterLookAndFeel look;
    Canvas canvas;
};
