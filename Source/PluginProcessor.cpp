#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout NionProcessor::createLayout() {
    APVTS::ParameterLayout layout;
    using Fn = std::function<juce::String(float, int)>;

    auto addFloat = [&](const juce::String& id, const juce::String& name, float lo, float hi,
                        float step, float def, Fn text) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float>(lo, hi, step), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction(text)));
    };
    auto addBool = [&](const juce::String& id, const juce::String& name, bool def) {
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def));
    };
    auto addChoice = [&](const juce::String& id, const juce::String& name, juce::StringArray c, int def) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name, c, def));
    };

    Fn db   = [](float v, int) { return juce::String(v, 1) + " dB"; };
    Fn gain = [](float v, int) { return v <= nion::kMuteDb ? juce::String("-inf") : juce::String(v, 1) + " dB"; };
    Fn pan  = [](float v, int) {
        const int p = juce::roundToInt(v * 100);
        return p == 0 ? juce::String("C") : (p < 0 ? "L" : "R") + juce::String(std::abs(p));
    };
    Fn one  = [](float v, int) { return juce::String(v, 1); };
    Fn whole = [](float v, int) { return juce::String(juce::roundToInt(v)); };
    Fn khz  = [](float v, int) { return juce::String(v / 1000.0f, 1) + " kHz"; };

    addBool("direct", "Direct", true);
    addFloat("dgain", "Direct Gain", -24, 12, 0.1f, 0, db);
    addFloat("dpan", "Direct Pan", -1, 1, 0.01f, 0, pan);
    addBool("align", "Align", true);
    addChoice("range", "Range", { "Off", "80Hz", "120Hz", "200Hz" }, 1);
    addBool("modreset", "Mod Reset", false);
    addFloat("lowg", "Low Gain", -12, 12, 0.1f, 0, db);
    addFloat("highf", "High Freq", 1000, 4000, 10, 4000, khz);
    addFloat("highg", "High Gain", -12, 12, 0.1f, 0, db);
    addFloat("output", "Output", -24, 0, 0.1f, 0, db);
    addBool("bypass", "Bypass", false);

    const float pans[]    = { -0.8f, -0.55f, 0.8f, 0.55f };
    const float delays[]  = { 10.0f, 30.0f, 20.0f, 40.2f };
    const float fdbks[]   = { 8, 12, 9, 13 };
    const float detunes[] = { -5, 5, 5, -4 };
    const float rates[]   = { 1.0f, 39.9f, 1.0f, 20.0f };

    for (int i = 0; i < nion::kVoices; ++i) {
        const auto id = "v" + juce::String(i + 1);
        const auto nm = "Voice " + juce::String(i + 1) + " ";
        addFloat(id + "gain", nm + "Gain", nion::kMuteDb, 6, 0.1f, -6, gain);
        addFloat(id + "pan", nm + "Pan", -1, 1, 0.01f, pans[i], pan);
        addFloat(id + "delay", nm + "Delay", 0, 100, 0.1f, delays[i], one);
        addFloat(id + "fdbk", nm + "Feedback", 0, 100, 1, fdbks[i], whole);
        addChoice(id + "oct", nm + "Octave", { "-1", "0", "+1" }, 1);
        addFloat(id + "detune", nm + "Detune", -12, 12, 1, detunes[i], whole);
        addFloat(id + "depth", nm + "Depth", 0, 100, 1, 0, whole);
        addFloat(id + "rate", nm + "Rate", 0.1f, 40, 0.1f, rates[i], one);
    }
    return layout;
}

NionProcessor::NionProcessor()
    : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Out", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "NION", createLayout()) {
    auto raw = [this](const juce::String& id) { return state.getRawParameterValue(id); };
    direct = raw("direct"); dGain = raw("dgain"); dPan = raw("dpan"); align = raw("align");
    range = raw("range"); modReset = raw("modreset"); lowG = raw("lowg"); highF = raw("highf");
    highG = raw("highg"); output = raw("output"); bypass = raw("bypass");
    for (int i = 0; i < nion::kVoices; ++i) {
        const auto id = "v" + juce::String(i + 1);
        voice[i] = { raw(id + "gain"), raw(id + "pan"), raw(id + "delay"), raw(id + "fdbk"),
                     raw(id + "oct"), raw(id + "detune"), raw(id + "depth"), raw(id + "rate") };
    }
}

void NionProcessor::prepareToPlay(double sr, int) { engine.prepare(sr); }

bool NionProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == st)) || (in == st && out == st);
}

void NionProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (n == 0 || numOut == 0) return;

    nion::Params p;
    p.direct = direct->load() > 0.5f;   p.align = align->load() > 0.5f;
    p.bypass = bypass->load() > 0.5f;   p.directDb = dGain->load();
    p.directPan = dPan->load();
    const float freqs[] = { 0, 80, 120, 200 };
    p.hpfHz = freqs[juce::jlimit(0, 3, (int) range->load())];
    p.lowDb = lowG->load(); p.highHz = highF->load(); p.highDb = highG->load();
    p.outputDb = output->load();
    for (int i = 0; i < nion::kVoices; ++i) {
        const auto& v = voice[i];
        p.v[i] = { v.gain->load(), v.pan->load(), v.delay->load(), v.fdbk->load(),
                   v.oct->load() - 1.0f, v.detune->load(), v.depth->load(), v.rate->load() };
    }

    const bool resetOn = modReset->load() > 0.5f;
    const int requests = resetRequests.load();
    if ((resetOn && ! resetWasOn) || requests != resetsSeen) engine.resetLfos(p.align);
    resetWasOn = resetOn; resetsSeen = requests;

    float* l = buffer.getWritePointer(0);
    if (numOut > 1) {
        float* r = buffer.getWritePointer(1);
        engine.process(l, numIn > 1 ? r : l, l, r, n, p);
    } else {
        // mono -> mono: procesa en bloques fijos en la pila (sin asignar)
        float right[256];
        for (int start = 0; start < n; start += 256) {
            const int len = juce::jmin(256, n - start);
            engine.process(l + start, l + start, l + start, right, len, p);
            for (int i = 0; i < len; ++i) l[start + i] = 0.5f * (l[start + i] + right[i]);
        }
    }

    auto publish = [](std::atomic<float>& a, float v) { if (v > a.load()) a.store(v); };
    publish(peakL, buffer.getMagnitude(0, 0, n));
    publish(peakR, buffer.getMagnitude(numOut > 1 ? 1 : 0, 0, n));
    for (int i = 0; i < nion::kVoices; ++i) lfo[i].store(engine.lfoValue[i]);
}

const juce::String NionProcessor::getProgramName(int i) {
    const char* names[] = { "Default Preset", "Wide Vocals", "Subtle Double" };
    return names[juce::jlimit(0, 2, i)];
}

void NionProcessor::setCurrentProgram(int index) {
    if (index == program || index < 0 || index > 2) return;
    program = index;
    for (auto* p : getParameters())
        if (p != getBypassParameter()) p->setValueNotifyingHost(p->getDefaultValue());

    auto set = [this](const juce::String& id, float v) {
        if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    for (int i = 0; i < nion::kVoices; ++i) {
        const auto id = "v" + juce::String(i + 1);
        if (index == 1) { set(id + "pan", i % 2 == 0 ? -1.0f : 1.0f); set(id + "depth", 20); set(id + "rate", 0.3f + 0.2f * (float) i); }
        if (index == 2) { set(id + "gain", i < 2 ? -9.0f : nion::kMuteDb); set(id + "fdbk", 0); }
    }
}

void NionProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto tree = state.copyState();
    tree.setProperty("program", program, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary(*xml, dest);
}

void NionProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(state.state.getType())) {
            auto tree = juce::ValueTree::fromXml(*xml);
            program = juce::jlimit(0, 2, (int) tree.getProperty("program", 0));
            state.replaceState(tree);
        }
}

juce::AudioProcessorEditor* NionProcessor::createEditor() { return new NionEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NionProcessor(); }
