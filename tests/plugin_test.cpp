// Test interno de PARTICULA
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

// "mezcla" sintetica: bombo + 808 + hats + ruido rosado, picos ~ -6 dBFS
static void makeMix (juce::AudioBuffer<float>& b, double fs)
{
    juce::Random rnd (7);
    float p0 = 0, p1 = 0, p2 = 0;
    for (int s = 0; s < b.getNumSamples(); ++s)
    {
        const double t = s / fs;
        const double tb = std::fmod (t, 0.5), th = std::fmod (t, 0.125);
        const float kick = (float) (std::exp (-tb * 14) * std::sin (2 * juce::MathConstants<double>::pi * 55 * tb * (1 + 1.5 * std::exp (-tb * 30))));
        const float bass = (float) (0.35 * std::sin (2 * juce::MathConstants<double>::pi * 49 * t) * (0.6 + 0.4 * std::sin (t * 3)));
        const float w = rnd.nextFloat() * 2 - 1;
        p0 = 0.997f * p0 + 0.029591f * w; p1 = 0.985f * p1 + 0.032534f * w; p2 = 0.95f * p2 + 0.048056f * w;
        const float pink = (p0 + p1 + p2 + 0.05f * w) * 0.6f;
        const float hat = (float) (std::exp (-th * 120)) * w * 0.25f;
        const float l = 0.5f * (kick * 0.8f + bass + pink * 0.8f + hat);
        const float r = 0.5f * (kick * 0.8f + bass + pink * 0.7f - hat * 0.5f);
        b.setSample (0, s, l); b.setSample (1, s, r);
    }
}

static void run (ParticulaProcessor& p, juce::AudioBuffer<float>& buf, int block)
{
    juce::MidiBuffer m;
    for (int pos = 0; pos < buf.getNumSamples(); pos += block)
    {
        juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, juce::jmin (block, buf.getNumSamples() - pos));
        p.processBlock (sub, m);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0;
    const int block = 480;
    bool ok = true;

    // 1) medidor de loudness: seno 1 kHz a -20 dBFS en ambos canales debe dar -20 LUFS
    {
        LoudnessMeter lm; lm.prepare (fs);
        std::vector<float> s ((size_t) fs * 5);
        for (size_t i = 0; i < s.size(); ++i) s[i] = 0.1f * (float) std::sin (2 * juce::MathConstants<double>::pi * 1000 * i / fs);
        lm.process (s.data(), s.data(), (int) s.size());
        std::printf ("Seno 1k -20 dBFS -> M %.2f  S %.2f  I %.2f LUFS (esperado -20.0)\n",
                     lm.momentary.load(), lm.shortTerm.load(), lm.integrated.load());
        if (std::abs (lm.integrated.load() + 20.0f) > 0.15f) ok = false;
    }

    ParticulaProcessor p;
    p.setPlayConfigDetails (2, 2, fs, block);
    p.prepareToPlay (fs, block);
    std::printf ("Latencia: %d muestras (%.2f ms)\n", p.getLatencySamples(), p.getLatencySamples() * 1000.0 / fs);

    // 2) la latencia reportada coincide con un impulso
    {
        p.setCurrentProgram (0);
        p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> imp (2, 4800); imp.clear();
        imp.setSample (0, 100, 0.5f); imp.setSample (1, 100, 0.5f);
        run (p, imp, block);
        int at = 0; float mx = 0;
        for (int s = 0; s < imp.getNumSamples(); ++s) if (std::abs (imp.getSample (0, s)) > mx) { mx = std::abs (imp.getSample (0, s)); at = s; }
        std::printf ("Impulso: pico en %d (esperado ~%d)\n", at - 100, p.getLatencySamples());
        if (std::abs ((at - 100) - p.getLatencySamples()) > 3) ok = false;
    }

    const int len = (int) (fs * 12);
    juce::AudioBuffer<float> src (2, len), buf (2, len);
    makeMix (src, fs);
    {
        LoudnessMeter lm; lm.prepare (fs);
        lm.process (src.getReadPointer (0), src.getReadPointer (1), len);
        std::printf ("Mezcla original: pico %.1f dBFS, %.1f LUFS\n\n",
                     juce::Decibels::gainToDecibels (src.getMagnitude (0, len)), lm.integrated.load());
    }

    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr);
        p.prepareToPlay (fs, block);
        buf.makeCopyOf (src);
        run (p, buf, block);
        bool finite = true;
        for (int c = 0; c < 2; ++c) for (int s = 0; s < len; ++s) if (! std::isfinite (buf.getSample (c, s))) finite = false;
        const float pk = juce::Decibels::gainToDecibels (buf.getMagnitude (0, len));
        const float ceil = particulaPresets[pr].ceiling;
        std::printf ("%-34s %6.1f LUFS | pico %5.2f dBFS (techo %4.1f) | limiter -%.1f dB %s\n",
                     p.getProgramName (pr).toRawUTF8(), p.loudness.integrated.load(), pk, ceil, p.grLimit.load(),
                     finite ? "" : "<-- NaN!");
        if (! finite || pk > ceil + 0.01f) ok = false;
    }

    // 3) A/B igualado: el original debe sonar al mismo volumen que el procesado
    {
        p.setCurrentProgram (1);
        p.prepareToPlay (fs, block);
        buf.makeCopyOf (src);
        run (p, buf, block);
        const float proc = p.loudness.integrated.load();
        p.apvts.getParameter ("compare")->setValueNotifyingHost (1.0f);
        p.loudness.resetRequest = true;
        buf.makeCopyOf (src);
        run (p, buf, block);
        const float cmp = p.loudness.integrated.load();
        std::printf ("\nA/B igualado: procesado %.1f LUFS vs original igualado %.1f LUFS\n", proc, cmp);
        if (std::abs (proc - cmp) > 1.5f) ok = false;
        p.apvts.getParameter ("compare")->setValueNotifyingHost (0.0f);
    }

    if (argc > 1)
    {
        p.setCurrentProgram (1);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        for (int i = 0; i < 20; ++i) dynamic_cast<ParticulaEditor*> (ed.get())->timerCallback();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (argv[1]); f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("UI guardada en %s\n", argv[1]);
    }

    std::printf (ok ? "TODO OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
