#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>

// =====================================================================================
//  LOUDMASTERZ (antes PARTICULA): negro profundo, dorado fino y tipografia serif.
//  Ventana escalable (60 % a 200 %).
// =====================================================================================
namespace lmui
{
    const juce::Colour bg    { 0xff0a0908 };
    const juce::Colour panel { 0xff11100e };
    const juce::Colour line  { 0xff2b2721 };
    const juce::Colour gold  { 0xffc9a568 };
    const juce::Colour goldD { 0xff7d6438 };
    const juce::Colour cream { 0xffefe7d7 };
    const juce::Colour dim   { 0xff8d8577 };
    const juce::Colour hot   { 0xffd2523d };

    inline juce::Typeface::Ptr face (bool bold)
    {
        static auto b = juce::Typeface::createSystemTypefaceFor (BinaryData::CrimsonTextSemiBold_ttf, BinaryData::CrimsonTextSemiBold_ttfSize);
        static auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::CrimsonTextRegular_ttf, BinaryData::CrimsonTextRegular_ttfSize);
        return bold ? b : r;
    }
    inline juce::Font serif (float h, bool bold = true, float kern = 0.0f)
    {
        return juce::Font (juce::FontOptions (face (bold)).withHeight (h * 1.15f)).withExtraKerningFactor (kern);
    }
}

class LMLook : public juce::LookAndFeel_V4
{
public:
    LMLook()
    {
        using namespace lmui;
        setColour (juce::ComboBox::backgroundColourId, panel);
        setColour (juce::ComboBox::textColourId, cream);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, gold);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, goldD);
        setColour (juce::PopupMenu::headerTextColourId, gold);
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::TextButton::textColourOffId, cream);
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, cream);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return lmui::serif (17.0f, true); }
    juce::Font getPopupMenuFont() override { return lmui::serif (17.0f, false); }
    juce::Font getLabelFont (juce::Label&) override { return lmui::serif (16.0f, false, 0.04f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return lmui::serif (17.0f, true); }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        using namespace lmui;
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (panel); g.fillRect (r);
        g.setColour (line); g.drawRect (r, 1.0f);
        juce::Path a; const float cx = (float) w - 16, cy = h * 0.5f;
        a.addTriangle (cx - 5, cy - 2, cx + 5, cy - 2, cx, cy + 4);
        g.setColour (gold); g.fillPath (a);
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace lmui;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (b.getToggleState() ? goldD.withAlpha (0.35f) : (over || down ? panel.brighter (0.1f) : panel));
        g.fillRect (r);
        g.setColour (b.getToggleState() ? gold : line); g.drawRect (r, 1.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace lmui;
        auto r = b.getLocalBounds().toFloat();
        if (b.getClickingTogglesState())
        {
            const auto c = juce::Point<float> (r.getX() + 16, r.getCentreY());
            if (b.getToggleState()) { g.setColour (gold.withAlpha (0.3f)); g.fillEllipse (c.x - 8, c.y - 8, 16, 16); }
            g.setColour (b.getToggleState() ? gold : line.brighter (0.3f)); g.fillEllipse (c.x - 4, c.y - 4, 8, 8);
            r.removeFromLeft (20);
        }
        g.setColour (b.getToggleState() ? cream : cream.withAlpha (0.85f));
        g.setFont (serif (16.0f, true, 0.12f));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
    }
    // perilla negra con aro dorado fino y escala grabada
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        using namespace lmui;
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        const bool big = r > 70.0f;
        const bool bip = s.getProperties().getWithDefault ("bipolar", false);
        for (int i = 0; i <= (big ? 40 : 20); ++i)
        {
            const int N = big ? 40 : 20;
            const float a = a0 + (a1 - a0) * i / N;
            const bool major = i % (big ? 10 : 5) == 0;
            const float r1 = r - (major ? (big ? 10.0f : 7.0f) : (big ? 5.0f : 3.5f));
            g.setColour ((a <= ang ? gold : dim).withAlpha (major ? 0.95f : 0.6f));
            g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, c.x + std::sin (a) * r, c.y - std::cos (a) * r, major ? 1.6f : 1.0f);
        }
        // arco de valor
        const float ar = r - (big ? 16.0f : 11.0f);
        const float from = bip ? (a0 + a1) * 0.5f : a0;
        juce::Path track, val;
        track.addCentredArc (c.x, c.y, ar, ar, 0, a0, a1, true);
        val.addCentredArc (c.x, c.y, ar, ar, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (line); g.strokePath (track, juce::PathStrokeType (big ? 3.0f : 2.0f));
        g.setColour (gold); g.strokePath (val, juce::PathStrokeType (big ? 3.0f : 2.0f));
        // cuerpo
        const float kr = ar - (big ? 12.0f : 8.0f);
        for (int i = 8; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.1f)); g.fillEllipse (c.x - kr - i * 0.6f, c.y - kr - i * 0.6f + 5, (kr + i * 0.6f) * 2, (kr + i * 0.6f) * 2); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2724), c.x, c.y - kr, juce::Colour (0xff0a0908), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (goldD.withAlpha (0.8f)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.2f);
        const float cr = kr * 0.8f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff22201d), c.x - cr * 0.4f, c.y - cr * 0.7f, juce::Colour (0xff0c0b0a), c.x + cr * 0.5f, c.y + cr * 0.8f, true));
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        for (float rr = cr * 0.2f; rr < cr; rr += 1.8f) { g.setColour (juce::Colours::white.withAlpha (0.018f)); g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f); }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), c.x, c.y - cr, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false));
        g.fillEllipse (c.x - cr * 0.8f, c.y - cr * 0.95f, cr * 1.6f, cr);
        // indicador
        g.setColour (cream);
        const float p1 = kr * 0.45f, p2 = kr * 0.92f;
        g.drawLine (c.x + std::sin (ang) * p1, c.y - std::cos (ang) * p1, c.x + std::sin (ang) * p2, c.y - std::cos (ang) * p2, big ? 3.2f : 2.2f);
        if (s.isMouseOverOrDragging()) { g.setColour (gold.withAlpha (0.18f)); g.drawEllipse (c.x - kr - 3, c.y - kr - 3, kr * 2 + 6, kr * 2 + 6, 2.0f); }
    }
};

struct LMKnob : public juce::Component
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::String name; bool big;
    LMKnob (juce::String n, bool bipolar = false, bool isBig = false) : name (std::move (n)), big (isBig)
    {
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 120, big ? 30 : 22);
        slider.getProperties().set ("bipolar", bipolar);
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedTop (big ? 34 : 24)); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (lmui::cream);
        g.setFont (lmui::serif (big ? 24.0f : 15.5f, true, big ? 0.3f : 0.05f));
        g.drawText (name.toUpperCase(), getLocalBounds().removeFromTop (big ? 32 : 22), juce::Justification::centred);
    }
};

class ParticulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ParticulaEditor (ParticulaProcessor&);
    ~ParticulaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    static constexpr int baseW = 1180, baseH = 680;

private:
    struct Content : public juce::Component
    {
        ParticulaEditor* owner = nullptr;
        void paint (juce::Graphics& g) override { owner->paintPanel (g); }
    };
    void paintPanel (juce::Graphics&);
    void layout();
    void refreshPresetBox();

    ParticulaProcessor& proc;
    LMLook look;
    Content content;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton monoBtn { "BASS MONO" }, compareBtn { "A/B IGUALADO" }, resetBtn { "RESET" };

    LMKnob drive { "Input", false, true };
    LMKnob low { "Low", true }, mid { "Presencia", true }, air { "Air", true }, width { "Width" };
    LMKnob glue { "Glue" }, tight { "Tight" }, sat { "Saturacion" }, ceiling { "Ceiling" };

    juce::Rectangle<int> meterArea, toneArea, dynArea;
    float lufsM = -70, lufsS = -70, lufsI = -70, match = 0;
    float grG = 0, grT = 0, grL = 0, pkL = -48, pkR = -48;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sAtt;
    std::unique_ptr<BA> aMono, aCompare;

    int lastPresetStamp = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParticulaEditor)
};
