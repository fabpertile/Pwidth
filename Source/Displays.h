// Displays.h - the custom display components (ports of the Max jsui scripts + meters + goniometer),
// dressed in the same Pultec-style look as AUTO AIUTO: recessed windows, lamp-coloured readouts.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Dsp.h"
#include "VintageArt.h"

namespace pwui
{
using juce::Colour;
using juce::Graphics;

inline Colour cream()      { return Colour (0xfff0ecdc); }
inline Colour mutedCream() { return Colour (0xffc4c6bc); }
inline Colour amberLed()   { return Colour (0xffffad35); }
inline Colour greenLed()   { return Colour (0xff4fe05a); }
inline Colour redLed()     { return Colour (0xffff4a30); }
inline Colour greyLed()    { return Colour (0xff8d9088); }

inline juce::Font boldFont (float size) { return juce::Font (juce::FontOptions (size, juce::Font::bold)); }

// colour by size of the width change as a share of full scale: under 1% grey, up to 90% green, beyond red
inline Colour colourFor (float frac)
{
    if (frac <= 0.01f + 1e-6f) return greyLed();
    if (frac <= 0.9f + 1e-6f) return greenLed();
    return redLed();
}

// a lit bar segment: soft glow, gradient body, glass catch-light
inline void drawLitBar (Graphics& g, juce::Rectangle<float> r, Colour c)
{
    if (r.getWidth() <= 0.f || r.getHeight() <= 0.f) return;
    g.setColour (c.withAlpha (0.20f));
    g.fillRoundedRectangle (r.expanded (1.5f), 2.0f);
    g.setGradientFill (juce::ColourGradient (c.brighter (0.25f), r.getX(), r.getY(), c.darker (0.2f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.drawLine (r.getX() + 1.f, r.getY() + 0.8f, r.getRight() - 1.f, r.getY() + 0.8f, 0.7f);
}

// ---------------------------------------------------------------------------------------------
// 0..1 phase reading bar (0 = mono, 0.5 = uncorrelated, 1 = fully out of phase)
class PhaseBar : public juce::Component
{
public:
    void setValue (float v) { v = juce::jlimit (0.f, 1.f, v); if (v != val) { val = v; repaint(); } }
    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), barH = 18.f;
        const auto win = juce::Rectangle<float> (0.f, 0.f, w, barH).reduced (1.5f, 1.f);
        vintage::drawWindow (g, win);
        const auto inner = win.reduced (3.f, 3.f);
        drawLitBar (g, juce::Rectangle<float> (inner.getX(), inner.getY(), val * inner.getWidth(), inner.getHeight()),
                    val < 0.01f ? greyLed() : amberLed());
        g.setColour (cream().withAlpha (0.22f));
        g.drawLine (inner.getX() + inner.getWidth() * 0.25f, inner.getY(), inner.getX() + inner.getWidth() * 0.25f, inner.getBottom());
        g.drawLine (inner.getX() + inner.getWidth() * 0.75f, inner.getY(), inner.getX() + inner.getWidth() * 0.75f, inner.getBottom());
        g.setColour (cream().withAlpha (0.9f));
        g.drawLine (inner.getCentreX(), win.getY() + 1.f, inner.getCentreX(), win.getBottom() - 1.f, 1.6f);

        g.setFont (boldFont (9.f));
        g.setColour (mutedCream());
        g.drawText ("MONO", 2, (int) barH + 1, 60, 13, juce::Justification::centredLeft);
        g.drawText ("OUT OF PHASE", getWidth() - 92, (int) barH + 1, 90, 13, juce::Justification::centredRight);
        g.setColour (cream());
        g.drawText (juce::String (val, 2), getWidth() / 2 - 25, (int) barH + 1, 50, 13, juce::Justification::centred);
    }
private:
    float val = 0.f;
};

// ---------------------------------------------------------------------------------------------
// "What did the engine do?": width change in dB (top) and input/output phase markers (bottom)
class ChangeBar : public juce::Component
{
public:
    void setValues (float in, float out)
    {
        in = juce::jlimit (0.f, 1.f, in); out = juce::jlimit (0.f, 1.f, out);
        if (in != pin || out != pout) { pin = in; pout = out; repaint(); }
    }
    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float range = 12.f;
        const float db = 10.f * std::log10 (odds (pout) / odds (pin));
        const float shown = juce::jlimit (-range, range, db);
        const Colour c = colourFor (std::abs (shown) / range);
        const float topH = 18.f, trackY = 46.f, trackH = 12.f;

        // top: width change, grows left (narrower) or right (wider) from the centre
        const auto win = juce::Rectangle<float> (0.f, 0.f, w, topH).reduced (1.5f, 1.f);
        vintage::drawWindow (g, win);
        const auto inner = win.reduced (3.f, 3.f);
        const float mid = inner.getCentreX(), half = inner.getWidth() * 0.5f, wx = mid + shown / range * half;
        drawLitBar (g, juce::Rectangle<float> (std::min (mid, wx), inner.getY(), std::abs (wx - mid), inner.getHeight()), c);
        g.setColour (cream().withAlpha (0.22f));
        g.drawLine (inner.getX() + inner.getWidth() * 0.25f, inner.getY(), inner.getX() + inner.getWidth() * 0.25f, inner.getBottom());
        g.drawLine (inner.getX() + inner.getWidth() * 0.75f, inner.getY(), inner.getX() + inner.getWidth() * 0.75f, inner.getBottom());
        g.setColour (cream().withAlpha (0.9f));
        g.drawLine (mid, win.getY() + 1.f, mid, win.getBottom() - 1.f, 1.6f);

        g.setFont (boldFont (9.f)); g.setColour (mutedCream());
        g.drawText ("NARROWER", 2, (int) topH + 1, 70, 13, juce::Justification::centredLeft);
        g.drawText ("WIDER", getWidth() - 62, (int) topH + 1, 60, 13, juce::Justification::centredRight);
        const juce::String label = std::abs (db) < 0.05f ? "0.0 dB" : ((db > 0 ? "+" : "") + juce::String (db, 1) + " dB");
        g.setColour (cream());
        g.drawText (label, getWidth() / 2 - 40, (int) topH + 1, 80, 13, juce::Justification::centred);

        // bottom: input pointer and output dot on the phase scale
        const auto tw = juce::Rectangle<float> (0.f, trackY, w, trackH).reduced (1.5f, 0.f);
        vintage::drawWindow (g, tw);
        const float x0 = tw.getX() + 6.f, span = tw.getWidth() - 12.f;
        const float ix = x0 + pin * span, ox = x0 + pout * span, cy = tw.getCentreY();
        drawLitBar (g, juce::Rectangle<float> (std::min (ix, ox), cy - 2.f, std::abs (ox - ix), 4.f), c);
        juce::Path tri;                                                       // input pointer
        tri.addTriangle (ix - 4.5f, trackY - 9.f, ix + 4.5f, trackY - 9.f, ix, trackY - 1.f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillPath (tri, juce::AffineTransform::translation (0.6f, 0.9f));
        g.setColour (cream()); g.fillPath (tri);
        g.setColour (c.withAlpha (0.30f)); g.fillEllipse (ox - 8.f, cy - 8.f, 16.f, 16.f);   // output lamp
        g.setColour (c);                   g.fillEllipse (ox - 5.f, cy - 5.f, 10.f, 10.f);
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.fillEllipse (ox - 2.8f, cy - 3.6f, 3.6f, 2.6f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (ox - 5.f, cy - 5.f, 10.f, 10.f, 1.f);

        g.setFont (boldFont (9.f)); g.setColour (mutedCream());
        g.drawText ("MONO", 2, (int) (trackY + trackH + 2), 60, 13, juce::Justification::centredLeft);
        g.drawText ("OUT OF PHASE", getWidth() - 92, (int) (trackY + trackH + 2), 90, 13, juce::Justification::centredRight);
        g.setColour (cream());
        g.drawText ("IN " + juce::String (pin, 2) + "     OUT " + juce::String (pout, 2), 0, (int) h - 15, (int) w, 14, juce::Justification::centred);
    }
private:
    static float odds (float p) { p = juce::jlimit (0.01f, 0.99f, p); return p / (1.f - p); }
    float pin = 0.5f, pout = 0.5f;
};

// ---------------------------------------------------------------------------------------------
// Goniometer: Lissajous figure of one band's output, rotated 45 degrees (mono = vertical line,
// out of phase = horizontal line, wide stereo = round cloud). The picture is auto-scaled.
class Goniometer : public juce::Component
{
public:
    Goniometer (pw::Engine& e, int band) : engine (e), index (band) {}
    void setActive (bool a) { active = a; repaint(); }
    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const auto win = getLocalBounds().toFloat().reduced (1.5f);
        vintage::drawWindow (g, win);
        g.saveState();
        g.reduceClipRegion (win.reduced (1.f).toNearestInt());
        g.setGradientFill (juce::ColourGradient (Colour (0xff0a1a0f), w * 0.5f, h * 0.5f, Colour (0xff030804), 0.f, 0.f, true));
        g.fillRect (win);
        g.setColour (Colour (0xff3a7a4e).withAlpha (0.45f));
        g.drawLine (w * 0.5f, win.getY(), w * 0.5f, win.getBottom()); g.drawLine (win.getX(), h * 0.5f, win.getRight(), h * 0.5f);
        for (int i = 1; i <= 2; ++i)
            g.drawEllipse (ringRect (w, h, (float) i * 0.25f), 1.f);

        if (! active)
        {
            g.setColour (mutedCream()); g.setFont (boldFont (11.f));
            g.drawText ("OFF", getLocalBounds(), juce::Justification::centred);
            g.restoreState();
            return;
        }

        const int n = 512;
        const int pos = engine.gonioPos[index].load (std::memory_order_acquire);
        const auto& buf = engine.gonio[(size_t) index];
        float peak = 0.05f;
        for (int i = 0; i < n; ++i)
        {
            const int k = ((pos - 1 - i) % pw::kGonioSize + pw::kGonioSize) % pw::kGonioSize;
            peak = std::max (peak, std::max (std::abs (buf[(size_t) k * 2]), std::abs (buf[(size_t) k * 2 + 1])));
        }
        scale += 0.15f * ((0.9f / peak) - scale);
        const float cx = w * 0.5f, cy = h * 0.5f, half = std::min (w, h) * 0.5f;
        for (int i = 0; i < n; ++i)
        {
            const int k = ((pos - 1 - i) % pw::kGonioSize + pw::kGonioSize) % pw::kGonioSize;
            const float x = buf[(size_t) k * 2] * scale, y = buf[(size_t) k * 2 + 1] * scale;
            const float fade = 1.f - (float) i / (float) n;
            g.setColour (Colour::fromFloatRGBA (0.35f, 1.f, 0.55f, 0.18f * fade));
            g.fillRect (cx + x * half - 1.5f, cy - y * half - 1.5f, 3.f, 3.f);                     // phosphor bloom
            g.setColour (Colour::fromFloatRGBA (0.55f, 1.f, 0.7f, fade));
            g.fillRect (cx + x * half - 0.75f, cy - y * half - 0.75f, 1.5f, 1.5f);
        }
        g.restoreState();
    }
private:
    static juce::Rectangle<float> ringRect (float w, float h, float f)
    {
        const float r = std::min (w, h) * f;
        return juce::Rectangle<float> (r * 2.f, r * 2.f).withCentre ({ w * 0.5f, h * 0.5f });
    }
    pw::Engine& engine; int index; bool active = true; float scale = 1.f;
};

// ---------------------------------------------------------------------------------------------
// Vertical peak meter as an LED ladder, -60 .. 0 dB (the segments above -12 dB are red)
class LevelMeter : public juce::Component
{
public:
    void setLevel (float lin)
    {
        const float d = lin > 1e-6f ? 20.f * std::log10 (lin) : -90.f;
        const int oldSeg = segmentFor (db), newSeg = segmentFor (d);
        db = d;
        if (oldSeg != newSeg) repaint();
    }
    float getDb() const { return db; }
    void paint (Graphics& g) override
    {
        vintage::drawLedBar (g, getLocalBounds().toFloat().reduced (1.f), juce::jlimit (-60.f, 0.f, db), -100.f);
    }
private:
    static int segmentFor (float d) { return (int) std::floor ((juce::jlimit (-60.f, 0.f, d) + 60.f) / 2.f); }
    float db = -90.f;
};
} // namespace pwui
