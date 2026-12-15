#pragma once
#include "PluginProcessor.h"

// Barra horizontal de reduccion de ganancia
class GRBar : public juce::Component
{
public:
    explicit GRBar (juce::String n, float maxDb = 12.0f) : name (std::move (n)), range (maxDb) {}
    void setGR (float db) { val = db > val ? db : val + (db - val) * 0.15f; repaint(); }
    void paint (juce::Graphics& g) override
    {
        using namespace colours111;
        auto b = getLocalBounds().toFloat();
        auto lab = b.removeFromLeft (52);
        auto num = b.removeFromRight (46);
        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (name, lab, juce::Justification::centredLeft);
        g.setColour (text);
        g.drawText ("-" + juce::String (val, 1), num, juce::Justification::centredRight);
        auto bar = b.reduced (0, b.getHeight() * 0.28f);
        g.setColour (panelHi);
        g.fillRoundedRectangle (bar, 3.0f);
        const float t = juce::jlimit (0.0f, 1.0f, val / range);
        g.setColour (val > range * 0.66f ? warn : accent);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * t), 3.0f);
    }
private:
    juce::String name; float range, val = 0;
};

// Barra vertical de pico
class PeakBar : public juce::Component
{
public:
    explicit PeakBar (juce::String n) : name (std::move (n)) {}
    void setLevel (float lin)
    {
        const float db = juce::Decibels::gainToDecibels (lin, -48.0f);
        level = db > level ? db : level - 1.2f;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        using namespace colours111;
        auto b = getLocalBounds().toFloat();
        auto txt = b.removeFromBottom (16);
        g.setColour (panelHi);
        g.fillRoundedRectangle (b, 3.0f);
        const float t = juce::jlimit (0.0f, 1.0f, (level + 48.0f) / 48.0f);
        g.setColour (level > -1.5f ? warn : accent);
        g.fillRoundedRectangle (b.withTop (b.getBottom() - b.getHeight() * t), 3.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (name, txt, juce::Justification::centred);
    }
private:
    juce::String name; float level = -48.0f;
};

class ParticulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ParticulaEditor (ParticulaProcessor&);
    ~ParticulaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void refreshPresetBox();

    ParticulaProcessor& proc;
    Look111 look;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton monoBtn { "BASS MONO" }, compareBtn { "A/B IGUALADO" }, resetBtn { "RESET" };

    Knob111 drive { "Input" };
    Knob111 low { "Low", true }, mid { "Presencia", true }, air { "Air", true }, width { "Width", true };
    Knob111 glue { "Glue" }, tight { "Tight" }, sat { "Saturacion" }, ceiling { "Ceiling" };

    GRBar glueBar { "GLUE" }, tightBar { "TIGHT" }, limBar { "LIMIT" };
    PeakBar pkL { "L" }, pkR { "R" };

    juce::Rectangle<int> meterArea;
    float lufsM = -70, lufsS = -70, lufsI = -70, match = 0;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sAtt;
    std::unique_ptr<BA> aMono, aCompare;

    int lastPresetStamp = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParticulaEditor)
};
