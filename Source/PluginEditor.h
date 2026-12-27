#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class NionLook : public juce::LookAndFeel_V4 {
public:
    NionLook();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label& l) override { l.setBounds(0, 0, 0, 0); }
};

// Todo se dibuja en coordenadas de la imagen de diseño y se escala de una vez.
class NionCanvas : public juce::Component, private juce::Timer {
public:
    explicit NionCanvas(NionProcessor&);
    ~NionCanvas() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void drawBackground(juce::Graphics&);
    juce::Slider& knob(const juce::String& id, int cx, int cy, int w, int h,
                       juce::Colour, const juce::String& kind);
    void button(juce::Button&, int cx, int cy, int w, int h);
    void combo(const juce::String& id, int cx, int cy, int w, int h);
    void showProgram();
    float value(const juce::String& id) const { return proc.state.getRawParameterValue(id)->load(); }
    juce::Point<float> lowNode() const, highNode() const;

    NionProcessor& proc;
    juce::Image cache;
    float cacheScale = 0, meterL = 0, meterR = 0;
    int dragging = 0;

    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<SA> sliderAtts;
    juce::OwnedArray<BA> buttonAtts;
    juce::OwnedArray<CA> comboAtts;
    juce::TextButton directBtn, alignBtn, resetBtn { "RESET" }, powerBtn,
                     prevBtn { "<" }, nextBtn { ">" };
    juce::Label presetName;
};

class NionEditor : public juce::AudioProcessorEditor {
public:
    explicit NionEditor(NionProcessor&);
    ~NionEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff0b0c11)); }
    void resized() override;
private:
    NionLook look;
    NionCanvas canvas;
};
