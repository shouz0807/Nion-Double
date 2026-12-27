#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"

class NionProcessor : public juce::AudioProcessor {
public:
    NionProcessor();

    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nion Double"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

    int getNumPrograms() override { return 3; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState state;

    // Comunicación audio -> GUI sin locks
    std::atomic<float> peakL { 0 }, peakR { 0 };
    std::atomic<float> lfo[nion::kVoices] {};
    std::atomic<int> resetRequests { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct VoiceRaw { std::atomic<float> *gain, *pan, *delay, *fdbk, *oct, *detune, *depth, *rate; };
    std::atomic<float> *direct, *dGain, *dPan, *align, *range, *lowG, *highF, *highG, *output, *bypass, *modReset;
    VoiceRaw voice[nion::kVoices];

    nion::Engine engine;
    int program = 0, resetsSeen = 0;
    bool resetWasOn = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NionProcessor)
};
