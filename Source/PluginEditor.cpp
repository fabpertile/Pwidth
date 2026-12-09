#include "PluginEditor.h"

using juce::String;
using pwui::cream;
using pwui::mutedCream;
using pwui::amberLed;

namespace
{
// layout, in base coordinates
constexpr int kBayTop = 100, kBayH = 836, kBayW = 266, kBayPitch = 276, kBayLeft = 24, kPad = 12, kInner = 242;
constexpr int kRightBayX = kBayLeft + 4 * kBayPitch;          // 1128
constexpr int kRightBayW = pwskin::kBaseW - 24 - kRightBayX;  // 268

juce::Colour lampFor (const String& text)
{
    if (text.containsIgnoreCase ("BYPASS"))      return juce::Colour (0xffff4a30);   // red
    if (text.containsIgnoreCase ("GONIOMETER"))  return juce::Colour (0xff55e060);   // green
    return juce::Colour (0xffffa83a);                                                // amber
}
}

// ================================================================================================ look and feel

PhaseWidthLookAndFeel::PhaseWidthLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, cream());
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff292a22));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xffb9bcbc).withAlpha (0.8f));
    setColour (juce::Label::textColourId, cream());
    setColour (juce::TextButton::textColourOffId, cream());
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xff201d15));
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff10120f));
    setColour (juce::TextEditor::textColourId, cream());
    setColour (juce::TextEditor::highlightColourId, amberLed().withAlpha (0.4f));
    setColour (juce::TextEditor::outlineColourId, juce::Colour (0xffb9bcbc));
    setColour (juce::TextEditor::focusedOutlineColourId, amberLed());
    setColour (juce::CaretComponent::caretColourId, amberLed());
}

void PhaseWidthLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    const auto bounds = label.getLocalBounds().toFloat();
    const bool inSliderBox = dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr;
    if (inSliderBox || label.getProperties().contains ("window"))
    {
        vintage::drawWindow (g, bounds.reduced (1.5f, 1.5f));
        if (! label.isBeingEdited())
        {
            g.setColour (label.findColour (juce::Label::textColourId));
            g.setFont (pwui::boldFont (inSliderBox ? 13.0f : 11.5f));
            g.drawText (label.getText(), label.getLocalBounds(), juce::Justification::centred, false);
        }
        return;
    }
    vintage::drawEngraved (g, label.getText(), bounds, label.getJustificationType(),
                           label.findColour (juce::Label::textColourId), label.getFont());
}

void PhaseWidthLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float startAngle, float endAngle, juce::Slider& s)
{
    const auto scale = (int) s.getProperties().getWithDefault ("knobScale", 0) == 1 ? vintage::KnobScale::pan
                                                                                    : vintage::KnobScale::numerals;
    vintage::drawKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height),
                       sliderPos, startAngle, endAngle, 0u, scale);
}

void PhaseWidthLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float, float,
                                              juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearBar)
        return;                                   // the crossover readouts are just windows (drawn by drawLabel)

    if (style != juce::Slider::LinearHorizontal)
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0.f, 0.f, style, slider);
        return;
    }

    const float cy = (float) y + (float) height * 0.5f;
    {
        const auto slot = juce::Rectangle<float> ((float) x + 2.f, cy - 4.5f, (float) width - 4.f, 9.f);
        vintage::drawFaderSlotH (g, slot);

        // scale: ticks every quarter, legends from the slider's "marks" property (left | middle | right)
        const auto marks = juce::StringArray::fromTokens (slider.getProperties().getWithDefault ("marks", "").toString(), "|", "");
        for (int i = 0; i <= 4; ++i)
        {
            const float p = (float) i * 0.25f;
            const float tx = slider.getPositionOfValue (slider.proportionOfLengthToValue ((double) p));
            const float len = (i % 2 == 0) ? 6.f : 4.f;
            g.setColour (cream().withAlpha ((i % 2 == 0) ? 0.85f : 0.5f));
            g.drawLine (tx, cy + 9.f, tx, cy + 9.f + len, 1.f);
        }
        const float legendY = cy + 16.f;
        for (int i = 0; i < marks.size(); ++i)
        {
            const float p = marks.size() == 1 ? 0.f : (float) i / (float) (marks.size() - 1);
            const float tx = slider.getPositionOfValue (slider.proportionOfLengthToValue ((double) p));
            const auto just = i == 0 ? juce::Justification::centredLeft
                                     : (i == marks.size() - 1 ? juce::Justification::centredRight : juce::Justification::centred);
            const float bx = i == 0 ? (float) x : (i == marks.size() - 1 ? (float) (x + width) - 60.f : tx - 30.f);
            vintage::drawEngraved (g, marks[i], juce::Rectangle<float> (bx, legendY, 60.f, 11.f), just,
                                   mutedCream(), pwui::boldFont (8.5f));
        }
        vintage::drawFaderCapH (g, juce::Rectangle<float> (22.f, 26.f).withCentre ({ sliderPos, cy }));
    }
}

void PhaseWidthLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool hovered, bool down)
{
    vintage::drawPlate (g, button.getLocalBounds().toFloat().reduced (2.5f), button.getToggleState(), hovered, down,
                        lampFor (button.getButtonText()));
}

void PhaseWidthLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down)
{
    vintage::drawLegend (g, button.getLocalBounds(), button.getButtonText(), button.getToggleState() || down,
                         lampFor (button.getButtonText()));
}

void PhaseWidthLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down)
{
    // drawn directly; the stock tick-box path is avoided (it was implicated in the Nuendo editor-construction crash in AUTO AIUTO)
    const auto lamp = lampFor (button.getButtonText());
    vintage::drawPlate (g, button.getLocalBounds().toFloat().reduced (2.5f), button.getToggleState(), highlighted, down, lamp);
    vintage::drawLegend (g, button.getLocalBounds(), button.getButtonText(), button.getToggleState() || down, lamp);
}

void PhaseWidthLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool, bool)
{
    vintage::drawCornerGrip (g, w, h);
}

// ================================================================================================ content

void PhaseWidthContent::styleDial (juce::Slider& s, const String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
    s.setTextValueSuffix (suffix);
    s.setNumDecimalPlacesToDisplay (2);
    addAndMakeVisible (s);
}

void PhaseWidthContent::resetParam (const String& id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
}

void PhaseWidthContent::resetPans()
{
    for (int b = 1; b <= pw::kBands; ++b) resetParam ("pan" + String (b));
}

void PhaseWidthContent::resetAll()
{
    for (int i = 1; i <= 3; ++i) resetParam ("xo" + String (i));
    for (int b = 1; b <= pw::kBands; ++b) { resetParam ("tgt" + String (b)); resetParam ("amt" + String (b)); }
    resetPans();
}

PhaseWidthContent::PhaseWidthContent (PhaseWidthProcessor& p) : proc (p)
{
    for (int i = 0; i < 3; ++i)
    {
        auto& s = xo[i];
        s.setSliderStyle (juce::Slider::LinearBar);
        s.setTextBoxIsEditable (true);
        s.setTextValueSuffix (" Hz");
        s.setNumDecimalPlacesToDisplay (0);
        s.setColour (juce::Slider::textBoxTextColourId, amberLed());
        addAndMakeVisible (s);
        aXo[i] = std::make_unique<SliderAtt> (proc.apvts, "xo" + String (i + 1), s);
        s.setDoubleClickReturnValue (true, i == 0 ? 200.0 : (i == 1 ? 1000.0 : 5000.0));
        addAndMakeVisible (xoReset[i]);
        xoReset[i].onClick = [this, i] { resetParam ("xo" + String (i + 1)); };
    }

    for (int b = 0; b < pw::kBands; ++b)
    {
        bands[(size_t) b] = std::make_unique<BandUI> (proc.engine, b);
        auto& u = *bands[(size_t) b];
        const String n (b + 1);

        u.target.setSliderStyle (juce::Slider::LinearHorizontal);
        u.target.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 22);
        u.target.setNumDecimalPlacesToDisplay (2);
        u.target.getProperties().set ("marks", "MONO|NONE|OUT");
        addAndMakeVisible (u.target);
        styleDial (u.amount, ""); styleDial (u.attack, " s"); styleDial (u.decay, " s"); styleDial (u.pan, "");
        u.pan.getProperties().set ("knobScale", 1);
        u.pan.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
        u.target.setDoubleClickReturnValue (true, 0.5);
        u.amount.setDoubleClickReturnValue (true, 0.0);
        u.pan.setDoubleClickReturnValue (true, 0.0);
        u.aTarget = std::make_unique<SliderAtt> (proc.apvts, "tgt" + n, u.target);
        u.aAmount = std::make_unique<SliderAtt> (proc.apvts, "amt" + n, u.amount);
        u.aAttack = std::make_unique<SliderAtt> (proc.apvts, "atk" + n, u.attack);
        u.aDecay  = std::make_unique<SliderAtt> (proc.apvts, "dec" + n, u.decay);
        u.aPan    = std::make_unique<SliderAtt> (proc.apvts, "pan" + n, u.pan);
        // set after the attachment: it installs its own text functions, which would show 0.000 instead of C / L 35 / R 35
        u.pan.textFromValueFunction = [] (double v)
        {
            const int pct = (int) std::lround (std::abs (v) * 100.0);
            return pct == 0 ? String ("C") : String (v < 0 ? "L " : "R ") + String (pct);
        };
        u.pan.valueFromTextFunction = [] (const String& t)
        {
            const String s = t.trim().toUpperCase();
            if (s.isEmpty() || s.startsWith ("C")) return 0.0;
            const double v = juce::jlimit (-100.0, 100.0, s.containsAnyOf ("LR") ? s.substring (1).getDoubleValue() : s.getDoubleValue()) / 100.0;
            return s.startsWith ("L") ? -v : v;
        };
        u.pan.updateText();

        addAndMakeVisible (u.solo);
        u.aSolo = std::make_unique<ButtonAtt> (proc.apvts, "solo" + n, u.solo);
        addAndMakeVisible (u.resetTarget); addAndMakeVisible (u.resetAmount);
        u.resetTarget.onClick = [this, n] { resetParam ("tgt" + n); };
        u.resetAmount.onClick = [this, n] { resetParam ("amt" + n); };
        addAndMakeVisible (u.inBar); addAndMakeVisible (u.outBar); addAndMakeVisible (u.change); addAndMakeVisible (u.gon);
    }

    // right-hand panel
    for (int c = 0; c < 2; ++c) { addAndMakeVisible (inMeter[c]); addAndMakeVisible (outMeter[c]); }
    for (auto* l : { &inDb, &outDb })
    {
        l->getProperties().set ("window", true);
        l->setJustificationType (juce::Justification::centred);
        l->setColour (juce::Label::textColourId, cream());
        l->setText ("-inf", juce::dontSendNotification);
        addAndMakeVisible (*l);
    }

    addAndMakeVisible (bypass);
    aBypass = std::make_unique<ButtonAtt> (proc.apvts, "bypass", bypass);
    addAndMakeVisible (gonioToggle);
    gonioToggle.setToggleState (proc.gonioOn.load(), juce::dontSendNotification);
    gonioToggle.onClick = [this]
    {
        const bool on = gonioToggle.getToggleState();
        proc.gonioOn.store (on);
        for (auto& b : bands) b->gon.setActive (on);
    };
    addAndMakeVisible (masterReset);
    masterReset.onClick = [this] { resetAll(); };
    addAndMakeVisible (masterPanReset);
    masterPanReset.onClick = [this] { resetPans(); };

    setSize (pwskin::kBaseW, pwskin::kBaseH);   // only now: setSize() calls resized(), which needs every control to exist
    startTimerHz (30);
}

PhaseWidthContent::~PhaseWidthContent() { stopTimer(); }

void PhaseWidthContent::paint (juce::Graphics& g)
{
    // Hammertone relic paint is generated once and cached. While the window is being dragged the cached
    // image is simply drawn scaled; a sharp one is made at the new size shortly after the dragging stops.
    const float phys = juce::jlimit (1.0f, 3.0f, (float) g.getInternalContext().getPhysicalPixelScaleFactor());
    const float want = std::round (phys * 2.0f) / 2.0f;
    if (! panelTexture.isValid())
    {
        panelTexture = vintage::makeHammertonePanel (pwskin::kBaseW, pwskin::kBaseH, want);
        panelScale = pendingScale = want;
    }
    else if (want != panelScale)
    {
        pendingScale = want;
        settleTicks = 8;
    }
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (panelTexture, getLocalBounds().toFloat());

    const float W = (float) pwskin::kBaseW, H = (float) pwskin::kBaseH;
    for (auto point : { juce::Point<float> (31, 31), juce::Point<float> (W - 31, 31),
                        juce::Point<float> (31, H - 31), juce::Point<float> (W - 31, H - 31) })
        vintage::drawScrew (g, point, 8.5f, point.x * 0.037f + point.y * 0.011f);

    // engraved, paint-filled lettering
    const juce::Font big = pwui::boldFont (30.0f).withExtraKerningFactor (0.07f);
    vintage::drawEngraved (g, "PHASE WIDTH 4", juce::Rectangle<float> (58, 20, 380, 42), juce::Justification::left, cream().withAlpha (0.95f), big);
    vintage::drawEngraved (g, "FABIO PERTILE", juce::Rectangle<float> (W - 438, 20, 380, 42), juce::Justification::right, cream().withAlpha (0.95f), big);
    vintage::drawEngraved (g, "FOUR-BAND DYNAMIC STEREO WIDTH / PHASE", juce::Rectangle<float> (60, 61, 380, 20), juce::Justification::left, mutedCream(),
                           pwui::boldFont (11.0f).withExtraKerningFactor (0.08f));
    vintage::drawEngraved (g, "BUILD " __DATE__ " " __TIME__ " UTC", juce::Rectangle<float> (60, H - 30, 400, 14), juce::Justification::left,
                           mutedCream().withAlpha (0.6f), pwui::boldFont (8.5f).withExtraKerningFactor (0.05f));

    for (int b = 0; b < pw::kBands; ++b)
        vintage::drawRecessedBay (g, juce::Rectangle<float> ((float) (kBayLeft + b * kBayPitch), (float) kBayTop, (float) kBayW, (float) kBayH));
    vintage::drawRecessedBay (g, juce::Rectangle<float> ((float) kRightBayX, (float) kBayTop, (float) kRightBayW, (float) kBayH));

    for (const auto& c : captions)
        vintage::drawEngraved (g, c.text, c.area, c.just, c.muted ? mutedCream() : cream(),
                               pwui::boldFont (c.size).withExtraKerningFactor (0.04f));
}

void PhaseWidthContent::resized()
{
    for (const auto& band : bands)
        if (band == nullptr) return;                       // controls not created yet

    captions.clear();
    using J = juce::Justification;
    auto cap = [this] (const String& text, int x, int y, int w, int h, J just, float size, bool muted = false)
    {
        captions.push_back ({ text, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h), just, size, muted });
    };

    // top strip: crossovers
    cap ("CROSSOVER FREQUENCIES (HZ)    LOW < MID < HIGH", 440, 26, 560, 16, J::left, 10.5f);
    for (int i = 0; i < 3; ++i)
    {
        xo[i].setBounds (440 + i * 196, 48, 128, 28);
        xoReset[i].setBounds (440 + i * 196 + 132, 48, 52, 28);
    }

    const char* names[4] = { "BELOW CROSSOVER 1", "BETWEEN CROSSOVERS 1 AND 2", "BETWEEN CROSSOVERS 2 AND 3", "ABOVE CROSSOVER 3" };
    for (int b = 0; b < pw::kBands; ++b)
    {
        auto& u = *bands[(size_t) b];
        const int x = kBayLeft + b * kBayPitch + kPad;
        int y = kBayTop + 10;

        cap ("BAND " + String (b + 1), x, y, 120, 20, J::left, 15.f);
        cap (names[b], x, y + 20, 170, 14, J::left, 9.f, true);
        u.solo.setBounds (x + kInner - 72, y + 2, 72, 30);
        y += 46;

        cap ("PHASE TARGET", x, y, kInner, 14, J::left, 10.5f);                      y += 16;
        u.target.setBounds (x, y, kInner - 50, 56);
        u.resetTarget.setBounds (x + kInner - 46, y + 14, 46, 28);                   y += 62;

        cap ("AMOUNT", x, y, 80, 14, J::centred, 10.5f);
        cap ("ATTACK", x + 81, y, 80, 14, J::centred, 10.5f);
        cap ("DECAY", x + 162, y, 80, 14, J::centred, 10.5f);                        y += 14;
        u.amount.setBounds (x, y, 80, 100);
        u.attack.setBounds (x + 81, y, 80, 100);
        u.decay.setBounds (x + 162, y, 80, 100);                                     y += 102;
        u.resetAmount.setBounds (x + 2, y, 76, 28);                                  y += 36;

        cap ("MEASURED INPUT PHASE (3 S AVERAGE)", x, y, kInner, 14, J::left, 9.5f); y += 14;
        u.inBar.setBounds (x, y, kInner, 36);                                        y += 40;
        cap ("MEASURED OUTPUT PHASE (3 S AVERAGE)", x, y, kInner, 14, J::left, 9.5f); y += 14;
        u.outBar.setBounds (x, y, kInner, 36);                                       y += 40;
        cap ("CHANGE: WIDTH (DB), PHASE IN / OUT", x, y, kInner, 14, J::left, 9.5f); y += 14;
        u.change.setBounds (x, y, kInner, 82);                                       y += 88;

        cap ("OUTPUT GONIOMETER", x, y, kInner, 14, J::left, 9.5f);                  y += 16;
        u.gon.setBounds (x + (kInner - 180) / 2, y, 180, 180);                       y += 186;

        // pan knob: under the goniometer, centred on it
        const int cx = x + kInner / 2;
        cap ("PAN", cx - 40, y, 80, 14, J::centred, 10.5f);                          y += 14;
        u.pan.setBounds (cx - 48, y, 96, 116);
    }

    // right-hand panel
    const int rx = kRightBayX, rw = kRightBayW;
    const int inCx = rx + rw / 4, outCx = rx + rw * 3 / 4;
    cap ("INPUT", inCx - 50, kBayTop + 12, 100, 16, J::centred, 11.f);
    cap ("OUTPUT", outCx - 50, kBayTop + 12, 100, 16, J::centred, 11.f);
    const int mTop = kBayTop + 36, mH = 410;
    for (int c = 0; c < 2; ++c)
    {
        inMeter[c].setBounds (inCx - 33 + c * 36, mTop, 30, mH);
        outMeter[c].setBounds (outCx - 33 + c * 36, mTop, 30, mH);
        cap (c == 0 ? "L" : "R", inCx - 33 + c * 36, mTop + mH + 2, 30, 14, J::centred, 10.f);
        cap (c == 0 ? "L" : "R", outCx - 33 + c * 36, mTop + mH + 2, 30, 14, J::centred, 10.f);
    }
    cap ("PEAK DB", inCx - 50, mTop + mH + 18, 100, 14, J::centred, 9.f, true);
    cap ("PEAK DB", outCx - 50, mTop + mH + 18, 100, 14, J::centred, 9.f, true);
    inDb.setBounds (inCx - 54, mTop + mH + 34, 108, 24);
    outDb.setBounds (outCx - 54, mTop + mH + 34, 108, 24);

    const int bx = rx + (rw - 204) / 2;
    int by = mTop + mH + 80;
    bypass.setBounds (bx, by, 204, 46);              by += 56;
    gonioToggle.setBounds (bx, by, 204, 40);         by += 50;
    masterReset.setBounds (bx, by, 204, 40);         by += 50;
    masterPanReset.setBounds (bx, by, 204, 40);
}

void PhaseWidthContent::timerCallback()
{
    if (settleTicks > 0 && --settleTicks == 0 && pendingScale != panelScale)
    {
        panelTexture = vintage::makeHammertonePanel (pwskin::kBaseW, pwskin::kBaseH, pendingScale);
        panelScale = pendingScale;
        repaint();
    }

    const float dt = 1.f / 30.f;
    const float aSlow = 1.f - std::exp (-dt / 3.0f), aFast = 1.f - std::exp (-dt / 0.3f);
    auto& e = proc.engine;
    for (int b = 0; b < pw::kBands; ++b)
    {
        auto& u = *bands[(size_t) b];
        const float in = e.inPhase[b].load(), out = e.outPhase[b].load();
        u.inSlow += aSlow * (in - u.inSlow);   u.outSlow += aSlow * (out - u.outSlow);
        u.inFast += aFast * (in - u.inFast);   u.outFast += aFast * (out - u.outFast);
        u.inBar.setValue (u.inSlow);  u.outBar.setValue (u.outSlow);
        u.change.setValues (u.inFast, u.outFast);
        if (gonioToggle.getToggleState()) u.gon.repaint();
    }
    for (int c = 0; c < 2; ++c)
    {
        const float pi = e.peakIn[c].exchange (0.f), po = e.peakOut[c].exchange (0.f);
        inHold[c] = std::max (pi, inHold[c] * std::pow (10.f, -20.f * dt / 20.f));      // fall at 20 dB per second
        outHold[c] = std::max (po, outHold[c] * std::pow (10.f, -20.f * dt / 20.f));
        inMeter[c].setLevel (inHold[c]);  outMeter[c].setLevel (outHold[c]);
    }
    auto fmt = [] (float a, float b)
    {
        auto one = [] (float v) { return v > 1e-5f ? String (20.f * std::log10 (v), 1) : String ("-inf"); };
        return one (a) + "   " + one (b);
    };
    inDb.setText (fmt (inHold[0], inHold[1]), juce::dontSendNotification);
    outDb.setText (fmt (outHold[0], outHold[1]), juce::dontSendNotification);
}

// ================================================================================================ editor window

namespace
{
float lastScale = 0.f;   // kept for the next time the window is opened in this session

float defaultScale()
{
    if (lastScale > 0.f) return lastScale;
    float s = 1.f;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        s = juce::jmin ((float) (d->userArea.getHeight() - 90) / (float) pwskin::kBaseH,
                        (float) (d->userArea.getWidth() - 40) / (float) pwskin::kBaseW);
    return juce::jlimit (0.5f, 1.0f, s);
}
}

PhaseWidthEditor::PhaseWidthEditor (PhaseWidthProcessor& p) : AudioProcessorEditor (&p), content (p)
{
    const float s = defaultScale();        // before anything below can resize the editor and overwrite lastScale
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, pwskin::kBaseW, pwskin::kBaseH);

    setResizable (true, true);
    setResizeLimits (pwskin::kBaseW / 2, pwskin::kBaseH / 2, pwskin::kBaseW * 2, pwskin::kBaseH * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) pwskin::kBaseW / (double) pwskin::kBaseH);

    setSize (juce::roundToInt ((float) pwskin::kBaseW * s), juce::roundToInt ((float) pwskin::kBaseH * s));
}

PhaseWidthEditor::~PhaseWidthEditor() { setLookAndFeel (nullptr); }

void PhaseWidthEditor::resized()
{
    const float s = (float) getWidth() / (float) pwskin::kBaseW;
    content.setTransform (juce::AffineTransform::scale (s));
    lastScale = s;
}
