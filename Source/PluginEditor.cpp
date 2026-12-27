#include "PluginEditor.h"

namespace {
constexpr int kX = 25, kY = 39, kW = 1484, kH = 931;   // panel dentro de la imagen
const juce::Colour bg(0xff11131a), border(0xff2a2f3d), grid(0xff3a4054), text(0xffc4c8e0),
                   dim(0xff232735), accent(0xff5b8cf0), lavender(0xffaab4ff);
const juce::Colour voiceColour[] = { juce::Colour(0xff57a0ff), juce::Colour(0xff55dcf0),
                                     juce::Colour(0xffffdc6e), juce::Colour(0xffd257f0) };

juce::Font font(float h, bool bold = false) {
    return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain));
}
void label(juce::Graphics& g, const juce::String& s, float cx, float cy, float size = 18,
           juce::Colour c = text) {
    g.setColour(c); g.setFont(font(size));
    g.drawText(s, juce::Rectangle<float>(160, 28).withCentre({ cx, cy }), juce::Justification::centred);
}
void dot(juce::Graphics& g, juce::Point<float> p, juce::Colour c, float r = 11.5f) {
    g.setColour(c.withAlpha(0.2f)); g.fillEllipse(juce::Rectangle<float>(r * 3, r * 3).withCentre(p));
    g.setColour(c);                 g.fillEllipse(juce::Rectangle<float>(r * 2, r * 2).withCentre(p));
}
float freqToX(float f) {   // 62 Hz -> 1166, 4 kHz -> 1403
    return 1166.0f + 237.0f * std::log(f / 62.0f) / std::log(4000.0f / 62.0f);
}
float dbToY(float db) { return 255.0f - db * 6.0f; }
}

NionLook::NionLook() {
    setColour(juce::PopupMenu::backgroundColourId, bg);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, border);
    setColour(juce::Label::textColourId, text);
    setDefaultSansSerifTypefaceName("Segoe UI");
}

void NionLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                float start, float end, juce::Slider& s) {
    auto r = juce::Rectangle<int>(x, y, w, h).toFloat();
    const auto kind = s.getProperties()["kind"].toString();
    if (kind == "box") {
        g.setColour(juce::Colour(0xff1d202c)); g.fillRoundedRectangle(r, 8);
        g.setColour(juce::Colours::white);     g.setFont(font(22));
        g.drawText(s.getTextFromValue(s.getValue()), r, juce::Justification::centred);
        return;
    }
    const auto c = s.findColour(juce::Slider::rotarySliderFillColourId);
    const float rad = juce::jmin(r.getWidth(), r.getHeight()) * 0.5f - 4;
    const float a = start + pos * (end - start);
    const auto mid = r.getCentre();
    g.setColour(juce::Colour(0xff0e1016));
    g.fillEllipse(juce::Rectangle<float>(rad * 1.6f, rad * 1.6f).withCentre(mid));
    auto arc = [&](float to, juce::Colour col) {
        juce::Path p; p.addCentredArc(mid.x, mid.y, rad, rad, 0, start, to, true);
        g.setColour(col);
        g.strokePath(p, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    arc(end, dim); arc(a, c);
    g.setColour(c.brighter(0.5f));
    g.drawLine({ mid.getPointOnCircumference(rad * 0.45f, a), mid.getPointOnCircumference(rad * 0.85f, a) }, 3);
}

void NionLook::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                float, float, juce::Slider::SliderStyle, juce::Slider&) {
    const float cx = x + w * 0.5f;
    g.setColour(dim);    g.fillRoundedRectangle(cx - 7, (float) y, 14, (float) h, 6);
    g.setColour(accent); g.fillRoundedRectangle(cx - 7, pos, 14, (float) (y + h) - pos, 6);
    const auto t = juce::Rectangle<float>(30, 58).withCentre({ cx, pos });
    g.setColour(juce::Colour(0xff6c7086)); g.fillRoundedRectangle(t, 6);
    g.setColour(juce::Colours::white);     g.fillRect(t.getX() + 2, pos - 1, t.getWidth() - 4, 2.0f);
}

void NionLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                    bool over, bool) {
    auto r = b.getLocalBounds().toFloat();
    const auto kind = b.getProperties()["kind"].toString();
    if (kind == "dot") {
        g.setColour(juce::Colour(0xff252a70)); g.fillEllipse(r.reduced(1));
        g.setColour(b.getToggleState() ? juce::Colour(0xffdde2ff) : dim); g.fillEllipse(r.reduced(8));
    } else if (kind == "power") {          // encendido = bypass desactivado
        const auto c = r.getCentre();
        juce::Path p; p.addCentredArc(c.x, c.y, 15, 15, 0, 0.65f, juce::MathConstants<float>::twoPi - 0.65f, true);
        p.startNewSubPath(c.x, c.y - 19); p.lineTo(c.x, c.y - 4);
        g.setColour(b.getToggleState() ? grid : text); g.strokePath(p, juce::PathStrokeType(3.5f));
    } else if (kind != "flat") {
        g.setColour(juce::Colour(over ? 0xff20242f : 0xff0f1117)); g.fillRoundedRectangle(r, 8);
        g.setColour(border); g.drawRoundedRectangle(r.reduced(0.5f), 8, 1.5f);
    }
}

void NionLook::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    g.setColour(juce::Colours::white); g.setFont(font(22, true));
    g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void NionLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) {
    const bool isOct = c.getProperties()["kind"].toString() == "oct";
    auto tri = [&](float cx) {
        juce::Path p; p.addTriangle(cx - 9, h * 0.5f - 6, cx + 9, h * 0.5f - 6, cx, h * 0.5f + 8);
        g.setColour(juce::Colour(0xff8a8fae)); g.fillPath(p);
    };
    g.setColour(juce::Colours::white); g.setFont(font(22, true));
    if (isOct) {                                   // "▼" con 0; muestra -1 / +1
        if (c.getSelectedItemIndex() == 1) tri(w * 0.5f);
        else g.drawText(c.getText(), 0, 0, w, h, juce::Justification::centred);
    } else {
        g.setColour(juce::Colour(0xff0f1117)); g.fillRoundedRectangle(0, 0, (float) w, (float) h, 8);
        g.setColour(juce::Colours::white);
        g.drawText(c.getText(), 0, 0, w - 30, h, juce::Justification::centred);
        tri((float) w - 26);
    }
}

NionCanvas::NionCanvas(NionProcessor& p) : proc(p) {
    setBounds(0, 0, kW, kH);
    setOpaque(true);

    // Fila media
    knob("dgain", 229, 513, 76, 76, lavender, "knob");
    knob("dpan", 376, 514, 90, 58, lavender, "box");
    knob("lowg", 1148, 513, 76, 76, lavender, "knob");
    knob("highf", 1285, 513, 76, 76, lavender, "knob");
    knob("highg", 1421, 513, 76, 76, lavender, "knob");

    directBtn.getProperties().set("kind", "dot");   button(directBtn, 95, 514, 46, 46);
    button(alignBtn, 508, 514, 92, 56);
    button(resetBtn, 943, 514, 146, 56);
    directBtn.setClickingTogglesState(true);
    alignBtn.setClickingTogglesState(true);
    buttonAtts.add(new BA(proc.state, "direct", directBtn));
    alignBtn.onStateChange = [this] { alignBtn.setButtonText(alignBtn.getToggleState() ? "YES" : "NO"); };
    buttonAtts.add(new BA(proc.state, "align", alignBtn));
    alignBtn.onStateChange();
    resetBtn.onClick = [this] { proc.resetRequests.fetch_add(1); };
    combo("range", 704, 514, 128, 56);

    // Cabecera
    powerBtn.getProperties().set("kind", "power");  button(powerBtn, 1453, 82, 50, 50);
    powerBtn.setClickingTogglesState(true);
    buttonAtts.add(new BA(proc.state, "bypass", powerBtn));
    for (auto* b : { &prevBtn, &nextBtn }) b->getProperties().set("kind", "flat");
    button(prevBtn, 1305, 82, 34, 40);
    button(nextBtn, 1356, 82, 34, 40);
    prevBtn.onClick = [this] { proc.setCurrentProgram((proc.getCurrentProgram() + 2) % 3); showProgram(); };
    nextBtn.onClick = [this] { proc.setCurrentProgram((proc.getCurrentProgram() + 1) % 3); showProgram(); };
    presetName.setBounds(1078 - kX, 62 - kY, 200, 40);
    presetName.setFont(font(23));
    addAndMakeVisible(presetName);
    showProgram();

    // Matriz de voces
    const int rowY[] = { 700, 769, 836, 903 };
    for (int i = 0; i < nion::kVoices; ++i) {
        const auto id = "v" + juce::String(i + 1);
        const auto c = voiceColour[i];
        const int y = rowY[i];
        knob(id + "gain", 224, y, 58, 58, c, "knob");
        knob(id + "pan", 348, y, 58, 58, c, "knob");
        knob(id + "delay", 493, y, 94, 46, c, "box");
        knob(id + "fdbk", 614, y, 94, 46, c, "box");
        combo(id + "oct", 723, y, 60, 46);
        knob(id + "detune", 841, y, 102, 46, c, "box");
        knob(id + "depth", 966, y, 92, 46, c, "box");
        knob(id + "rate", 1083, y, 92, 46, c, "box");
    }

    auto& fader = *sliders.add(new juce::Slider(juce::Slider::LinearVertical, juce::Slider::NoTextBox));
    fader.setBounds(1298 - kX, 678 - kY, 40, 250);   // el pulgar recorre de y=707 a 899
    fader.setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(fader);
    sliderAtts.add(new SA(proc.state, "output", fader));

    startTimerHz(30);
}

NionCanvas::~NionCanvas() { stopTimer(); }

juce::Slider& NionCanvas::knob(const juce::String& id, int cx, int cy, int w, int h,
                               juce::Colour c, const juce::String& kind) {
    auto& s = *sliders.add(new juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag,
                                            juce::Slider::NoTextBox));
    s.getProperties().set("kind", kind);
    s.setColour(juce::Slider::rotarySliderFillColourId, c);
    s.setBounds(juce::Rectangle<int>(w, h).withCentre({ cx - kX, cy - kY }));
    if (kind == "knob") s.setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(s);
    sliderAtts.add(new SA(proc.state, id, s));
    return s;
}

void NionCanvas::button(juce::Button& b, int cx, int cy, int w, int h) {
    b.setBounds(juce::Rectangle<int>(w, h).withCentre({ cx - kX, cy - kY }));
    addAndMakeVisible(b);
}

void NionCanvas::combo(const juce::String& id, int cx, int cy, int w, int h) {
    auto& c = *combos.add(new juce::ComboBox());
    c.getProperties().set("kind", id == "range" ? "range" : "oct");
    c.addItemList(static_cast<juce::AudioParameterChoice*>(proc.state.getParameter(id))->choices, 1);
    c.setBounds(juce::Rectangle<int>(w, h).withCentre({ cx - kX, cy - kY }));
    addAndMakeVisible(c);
    comboAtts.add(new CA(proc.state, id, c));
}

void NionCanvas::showProgram() {
    presetName.setText(proc.getProgramName(proc.getCurrentProgram()), juce::dontSendNotification);
}

juce::Point<float> NionCanvas::lowNode() const  { return { freqToX(62), dbToY(value("lowg")) }; }
juce::Point<float> NionCanvas::highNode() const { return { freqToX(value("highf")), dbToY(value("highg")) }; }

void NionCanvas::timerCallback() {
    meterL = juce::jmax(proc.peakL.exchange(0), meterL * 0.75f);
    meterR = juce::jmax(proc.peakR.exchange(0), meterR * 0.75f);
    repaint(40, 90, 1430, 330);                  // visualizadores
    repaint(1400 - kX, 672 - kY, 60, 248);       // VU
}

void NionCanvas::drawBackground(juce::Graphics& g) {
    g.fillAll(bg);
    g.addTransform(juce::AffineTransform::translation((float) -kX, (float) -kY));

    g.setColour(border);
    g.drawRoundedRectangle((float) kX + 1, (float) kY + 1, kW - 2.0f, kH - 2.0f, 16, 2);
    for (int y : { 121, 416, 589 }) g.fillRect(26, y, 1482, 2);
    g.fillRect(282, 57, 2, 52); g.fillRect(1401, 57, 2, 52); g.fillRect(531, 153, 2, 240);
    for (int x : { 596, 826, 1056 }) g.fillRect(x, 436, 2, 136);
    g.fillRect(1179, 616, 2, 335); g.fillRect(1376, 674, 2, 245);
    g.drawRoundedRectangle(1072, 56, 311, 53, 8, 1.5f);

    juce::Path logo;                               // "N"
    logo.startNewSubPath(79, 99); logo.lineTo(95, 66); logo.lineTo(108, 99); logo.lineTo(128, 66);
    g.setColour(text);
    g.strokePath(logo, juce::PathStrokeType(7, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    g.setFont(font(31));
    g.drawText("Nion", 155, 63, 110, 40, juce::Justification::centredLeft);
    g.drawText("Double", 321, 63, 150, 40, juce::Justification::centredLeft);

    // Radar
    g.setColour(grid);
    for (float r : { 100.0f, 152.0f, 202.0f }) {
        juce::Path a; a.addCentredArc(276, 358, r, r, 0, -1.5708f, 1.5708f, true);
        g.strokePath(a, juce::PathStrokeType(2));
    }
    g.drawLine(74, 358, 477, 358, 2); g.drawLine(276, 358, 276, 156, 2);
    g.drawLine(276, 358, 132, 214, 2); g.drawLine(276, 358, 420, 214, 2);

    // Gráfica DELAY / modulación
    for (int i = 0; i <= 5; ++i) g.fillRect(564.0f + i * 79.4f, 154.0f, 2.0f, 204.0f);
    for (float y : { 154.0f, 204.0f, 254.0f, 306.0f, 356.0f }) g.fillRect(564.0f, y, 399.0f, 2.0f);
    for (int i = 0; i <= 5; ++i) label(g, juce::String(i * 20), 565.0f + i * 79.4f, 387);
    label(g, "+100", 998, 157); label(g, "0", 992, 255); label(g, "-100", 998, 352);

    // EQ
    g.setColour(grid);
    g.drawRect(1085.0f, 154.0f, 360.0f, 204.0f, 2.0f);
    for (float x : { 1166.0f, 1246.0f, 1324.0f, 1403.0f }) g.fillRect(x, 154.0f, 2.0f, 204.0f);
    g.fillRect(1085.0f, 254.0f, 360.0f, 2.0f);
    label(g, "62", 1166, 387); label(g, "250", 1246, 387); label(g, "1K", 1323, 387);
    label(g, "4K", 1402, 387); label(g, "0", 1467, 257);

    const char* mid[] = { "DIRECT", "GAIN", "PAN", "ALIGN", "RANGE", "MODULATION", "GAIN", "FREQ", "GAIN" };
    const float midX[] = { 98, 229, 376, 508, 703, 942, 1147, 1281, 1421 };
    for (int i = 0; i < 9; ++i) label(g, mid[i], midX[i], 451);

    const char* head[] = { "VOICE", "GAIN", "PAN", "DELAY", "FDBK", "OCT", "DETUNE", "DEPTH", "RATE" };
    const float headX[] = { 91, 230, 348, 493, 613, 723, 841, 966, 1082 };
    for (int i = 0; i < 9; ++i) label(g, head[i], headX[i], i < 3 ? 633.0f : 630.0f);
    label(g, "OUTPUT", 1341, 630);
    label(g, "0", 1261, 707); label(g, "-24", 1250, 899);
    g.setColour(grid); g.fillRect(1276, 706, 18, 2); g.fillRect(1276, 898, 18, 2);

    const float rowY[] = { 700, 769, 836, 903 };
    for (int i = 0; i < nion::kVoices; ++i) {
        g.setColour(voiceColour[i]); g.fillEllipse(74, rowY[i] - 17, 35, 35);
        label(g, juce::String(i + 1), 91.5f, rowY[i], 21, bg);
    }
}

void NionCanvas::paint(juce::Graphics& g) {
    // Fondo estático cacheado; solo se regenera si cambia la escala
    const float scale = juce::jlimit(0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (cache.isNull() || std::abs(scale - cacheScale) > 0.01f) {
        cacheScale = scale;
        cache = juce::Image(juce::Image::RGB, juce::roundToInt(kW * scale), juce::roundToInt(kH * scale), true);
        juce::Graphics cg(cache);
        cg.addTransform(juce::AffineTransform::scale(scale));
        drawBackground(cg);
    }
    g.drawImage(cache, getLocalBounds().toFloat());
    g.addTransform(juce::AffineTransform::translation((float) -kX, (float) -kY));

    // Radar: ángulo = PAN, radio = DELAY
    const juce::Point<float> centre(276, 358);
    dot(g, centre.getPointOnCircumference(202, value("dpan") * 1.2f),
        juce::Colour(value("direct") > 0.5f ? 0xffe8eaf8 : 0xff555a70), 12);
    for (int i = 0; i < nion::kVoices; ++i) {
        const auto id = "v" + juce::String(i + 1);
        const float delay = value(id + "delay");
        const float alpha = value(id + "gain") <= nion::kMuteDb ? 0.25f : 1.0f;
        const auto c = voiceColour[i].withAlpha(alpha);
        dot(g, centre.getPointOnCircumference(150.0f + delay * 0.5f, value(id + "pan") * 1.2f), c);

        const juce::Point<float> pt(565.0f + delay * 3.97f, 255.0f - proc.lfo[i].load() * 100.0f);
        dot(g, pt, c);
    }

    // Curva EQ
    const float sr = (float) (proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0);
    nion::Biquad hp, lo, hi;
    const float hpfs[] = { 0, 80, 120, 200 };
    const int range = juce::jlimit(0, 3, (int) value("range"));
    if (range > 0) hp.highPass(hpfs[range], sr);
    lo.shelf(false, 62, value("lowg"), sr);
    hi.shelf(true, value("highf"), value("highg"), sr);
    juce::Path curve;
    for (int x = 1087; x <= 1443; x += 4) {
        const float f = 62.0f * std::pow(4000.0f / 62.0f, (x - 1166.0f) / 237.0f);
        float m = lo.magnitude(f, sr) * hi.magnitude(f, sr);
        if (range > 0) m *= hp.magnitude(f, sr);
        const float y = juce::jlimit(157.0f, 355.0f, dbToY(20.0f * std::log10(m + 1.0e-6f)));
        if (x == 1087) curve.startNewSubPath((float) x, y); else curve.lineTo((float) x, y);
    }
    juce::Path fill(curve);
    fill.lineTo(1443, 356); fill.lineTo(1087, 356); fill.closeSubPath();
    g.setColour(accent.withAlpha(0.12f)); g.fillPath(fill);
    g.setColour(accent); g.strokePath(curve, juce::PathStrokeType(3));
    dot(g, lowNode(), juce::Colour(0xffe8eaf8), 14);  label(g, "L", lowNode().x, lowNode().y, 18, bg);
    dot(g, highNode(), juce::Colour(0xffe8eaf8), 14); label(g, "H", highNode().x, highNode().y, 18, bg);

    // VU estéreo segmentado (-48..0 dB)
    const float levels[] = { meterL, meterR };
    for (int ch = 0; ch < 2; ++ch) {
        const float db = juce::Decibels::gainToDecibels(levels[ch], -48.0f);
        const int lit = juce::roundToInt((db + 48.0f) / 48.0f * 14.0f);
        for (int s = 0; s < 14; ++s) {
            g.setColour(s < lit ? accent : dim);
            g.fillRect(1414.0f + ch * 15.0f, 896.0f - s * 16.0f, 12.0f, 10.0f);
        }
    }
}

// Nodos L / H arrastrables
void NionCanvas::mouseDown(const juce::MouseEvent& e) {
    const auto p = e.position + juce::Point<float>((float) kX, (float) kY);
    dragging = p.getDistanceFrom(lowNode()) < 20 ? 1 : p.getDistanceFrom(highNode()) < 20 ? 2 : 0;
    if (dragging == 1) proc.state.getParameter("lowg")->beginChangeGesture();
    if (dragging == 2) for (auto* id : { "highf", "highg" }) proc.state.getParameter(id)->beginChangeGesture();
}

void NionCanvas::mouseDrag(const juce::MouseEvent& e) {
    if (dragging == 0) return;
    const float x = e.position.x + kX, db = (255.0f - (e.position.y + kY)) / 6.0f;
    auto set = [this](const char* id, float v) {
        auto* p = proc.state.getParameter(id);
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(p->getNormalisableRange().start,
                                                               p->getNormalisableRange().end, v)));
    };
    if (dragging == 1) set("lowg", db);
    else { set("highg", db); set("highf", 62.0f * std::pow(4000.0f / 62.0f, (x - 1166.0f) / 237.0f)); }
}

void NionCanvas::mouseUp(const juce::MouseEvent&) {
    if (dragging == 1) proc.state.getParameter("lowg")->endChangeGesture();
    if (dragging == 2) for (auto* id : { "highf", "highg" }) proc.state.getParameter(id)->endChangeGesture();
    dragging = 0;
}

NionEditor::NionEditor(NionProcessor& p) : AudioProcessorEditor(p), canvas(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(canvas);
    setResizable(true, true);
    setResizeLimits(742, 466, 1484, 931);
    getConstrainer()->setFixedAspectRatio((double) kW / kH);
    setSize(1039, 652);
}

NionEditor::~NionEditor() { setLookAndFeel(nullptr); }

void NionEditor::resized() {
    canvas.setTransform(juce::AffineTransform::scale((float) getWidth() / kW));
}
