#pragma once
#include "PluginProcessor.h"
#include "Displays.h"
#include "VintageArt.h"

namespace pwskin
{
// The whole interface is laid out on this fixed canvas and scaled to the window.
constexpr int kBaseW = 1420, kBaseH = 978;
}

// Same look as AUTO AIUTO: hammertone panel, bakelite knobs, lamp-lit plates, engraved lettering.
class PhaseWidthLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PhaseWidthLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    int  getSliderThumbRadius (juce::Slider&) override { return 12; }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override;
};

// All controls and displays, laid out in base coordinates (pwskin::kBaseW x kBaseH).
class PhaseWidthContent : public juce::Component, private juce::Timer
{
public:
    explicit PhaseWidthContent (PhaseWidthProcessor&);
    ~PhaseWidthContent() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct BandUI
    {
        BandUI (pw::Engine& e, int band) : gon (e, band) {}
        juce::Slider target, amount, attack, decay, pan;
        juce::ToggleButton solo { "SOLO" };
        juce::TextButton resetTarget { "RESET" }, resetAmount { "RESET" };
        pwui::PhaseBar inBar, outBar;
        pwui::ChangeBar change;
        pwui::Goniometer gon;
        std::unique_ptr<SliderAtt> aTarget, aAmount, aAttack, aDecay, aPan;
        std::unique_ptr<ButtonAtt> aSolo;
        // smoothed readings: slow = 3 s average (number readouts / bars), fast = 0.3 s (change display)
        float inSlow = 0.5f, outSlow = 0.5f, inFast = 0.5f, outFast = 0.5f;
    };

    // engraved captions are painted, not separate Label components
    struct Caption { juce::String text; juce::Rectangle<float> area; juce::Justification just; float size; bool muted; };

    void timerCallback() override;
    void resetParam (const juce::String& id);
    void resetAll();
    void resetPans();
    void styleDial (juce::Slider&, const juce::String& suffix);

    PhaseWidthProcessor& proc;
    std::array<std::unique_ptr<BandUI>, pw::kBands> bands;
    std::vector<Caption> captions;

    juce::Label inDb, outDb;
    juce::Slider xo[3];
    juce::TextButton xoReset[3] { juce::TextButton ("RESET"), juce::TextButton ("RESET"), juce::TextButton ("RESET") };
    std::unique_ptr<SliderAtt> aXo[3];
    juce::ToggleButton bypass { "BYPASS" }, gonioToggle { "GONIOMETERS" };
    juce::TextButton masterReset { "MASTER RESET ALL" }, masterPanReset { "MASTER PAN RESET" };
    std::unique_ptr<ButtonAtt> aBypass;
    pwui::LevelMeter inMeter[2], outMeter[2];
    float inHold[2] = { 0, 0 }, outHold[2] = { 0, 0 };

    // hammertone panel: made once, redrawn scaled while the window is being dragged, re-made sharp afterwards
    juce::Image panelTexture;
    float panelScale = 0.f, pendingScale = 0.f;
    int settleTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhaseWidthContent)
};

// The plugin window: a scaled copy of the content, resizable from the bottom-right corner or by the host.
class PhaseWidthEditor : public juce::AudioProcessorEditor
{
public:
    explicit PhaseWidthEditor (PhaseWidthProcessor&);
    ~PhaseWidthEditor() override;
    void resized() override;

private:
    PhaseWidthLookAndFeel look;
    PhaseWidthContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhaseWidthEditor)
};
