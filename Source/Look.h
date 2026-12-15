#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// ============================================================
//  Utilidades DSP compartidas
// ============================================================
namespace dsp111
{
    // Biquad simple (formulas RBJ), sin alocar memoria en el hilo de audio
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double z1 = 0, z2 = 0;

        void reset() { z1 = z2 = 0; }

        inline float process (float x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }

        void setPassthrough() { b0 = 1; b1 = b2 = a1 = a2 = 0; }

        void setHighPass (double fs, double f, double q = 0.7071)
        {
            const double w = juce::MathConstants<double>::twoPi * f / fs;
            const double c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double a0 = 1 + al;
            b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = (1 + c) / 2 / a0;
            a1 = -2 * c / a0; a2 = (1 - al) / a0;
        }

        void setLowShelf (double fs, double f, double gainDb, double q = 0.7071)
        {
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = juce::MathConstants<double>::twoPi * f / fs;
            const double c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double sq = 2 * std::sqrt (A) * al;
            const double a0 = (A + 1) + (A - 1) * c + sq;
            b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
            b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
            b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
            a2 = ((A + 1) + (A - 1) * c - sq) / a0;
        }

        void setHighShelf (double fs, double f, double gainDb, double q = 0.7071)
        {
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = juce::MathConstants<double>::twoPi * f / fs;
            const double c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double sq = 2 * std::sqrt (A) * al;
            const double a0 = (A + 1) - (A - 1) * c + sq;
            b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
            b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
            b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
            a2 = ((A + 1) - (A - 1) * c - sq) / a0;
        }

        void setPeak (double fs, double f, double gainDb, double q)
        {
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = juce::MathConstants<double>::twoPi * f / fs;
            const double c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double a0 = 1 + al / A;
            b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0;
            a1 = -2 * c / a0; a2 = (1 - al / A) / a0;
        }
    };

    // Bloqueador de continua (DC) de un polo
    struct DCBlock
    {
        float x1 = 0, y1 = 0, r = 0.9995f;
        void prepare (double fs) { r = (float) std::exp (-juce::MathConstants<double>::twoPi * 8.0 / fs); x1 = y1 = 0; }
        inline float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
    };

    // Saturacion tipo valvula: ganancia unitaria en senales chicas,
    // la asimetria (bias) agrega armonicos pares
    inline float tube (float x, float amount) noexcept
    {
        if (amount <= 0.0001f) return x;
        const float k = 1.0f + amount * 1.5f;
        const float b = 0.18f * amount;
        const float tb = std::tanh (b);
        const float y = (std::tanh (k * x + b) - tb) / (k * (1.0f - tb * tb));
        const float wet = juce::jmin (1.0f, amount * 1.5f);
        return x + (y - x) * wet;
    }

    // Saturacion de master: lineal hasta -6 dBFS, redondea los picos hacia 0 dBFS
    // (funciona como clipper suave antes del limitador) + un toque de armonicos pares
    inline float masterSat (float x, float amount) noexcept
    {
        if (amount <= 0.0001f) return x;
        const float T = 0.5f;
        const float a = std::abs (x);
        float y = a <= T ? a : T + (1.0f - T) * std::tanh ((a - T) / (1.0f - T));
        y = x < 0 ? -y : y;
        y += amount * 0.08f * x * x;              // pares (el DC lo saca el DCBlock)
        const float wet = juce::jmin (1.0f, amount * 1.4f);
        return x + (y - x) * wet;
    }

    inline float coefFromMs (double ms, double fs) noexcept
    {
        return (float) std::exp (-1.0 / (juce::jmax (0.001, ms) * 0.001 * fs));
    }
}

// ============================================================
//  Estetica 111: oscuro + violeta
// ============================================================
namespace colours111
{
    const juce::Colour bg       { 0xff0e0d12 };
    const juce::Colour panel    { 0xff17151d };
    const juce::Colour panelHi  { 0xff221f2b };
    const juce::Colour accent   { 0xff8b5cf6 };
    const juce::Colour accentHi { 0xffb79cff };
    const juce::Colour text     { 0xffe9e6f2 };
    const juce::Colour textDim  { 0xff8a8597 };
    const juce::Colour warn     { 0xffff5c7a };
}

class Look111 : public juce::LookAndFeel_V4
{
public:
    Look111()
    {
        using namespace colours111;
        setColour (juce::ComboBox::backgroundColourId, panelHi);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, accent.withAlpha (0.4f));
        setColour (juce::ComboBox::arrowColourId, accentHi);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
        setColour (juce::PopupMenu::headerTextColourId, accentHi);
        setColour (juce::TextButton::buttonColourId, panelHi);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, textDim);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& s) override
    {
        using namespace colours111;
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const float track = juce::jmax (3.0f, r * 0.11f);

        // pista
        juce::Path bgArc;
        bgArc.addCentredArc (c.x, c.y, r - track, r - track, 0, startA, endA, true);
        g.setColour (panelHi);
        g.strokePath (bgArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // arco de valor (si el parametro es bipolar, arranca del centro)
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? (startA + endA) * 0.5f : startA;
        juce::Path valArc;
        valArc.addCentredArc (c.x, c.y, r - track, r - track, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (s.isEnabled() ? accent : textDim);
        g.strokePath (valArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // perilla
        const float kr = r - track * 2.2f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2836), c.x, c.y - kr,
                                                 juce::Colour (0xff131118), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

        // indicador
        juce::Path p;
        p.addRoundedRectangle (-1.6f, -kr * 0.92f, 3.2f, kr * 0.45f, 1.5f);
        g.setColour (accentHi);
        g.fillPath (p, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        using namespace colours111;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        auto col = b.getToggleState() ? accent : panelHi;
        if (over) col = col.brighter (0.12f);
        if (down) col = col.darker (0.2f);
        g.setColour (col);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (accent.withAlpha (0.45f));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (14.0f, h * 0.55f), juce::Font::bold));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (14.0f)); }
};

// Perilla con etiqueta abajo
struct Knob111 : public juce::Component
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label label;

    Knob111 (const juce::String& name, bool bipolar = false)
    {
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        slider.getProperties().set ("bipolar", bipolar);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (slider);
        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (label);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (16));
        slider.setBounds (r);
    }
};
