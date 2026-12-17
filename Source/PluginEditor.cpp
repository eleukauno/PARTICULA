#include "PluginEditor.h"

ParticulaEditor::ParticulaEditor (ParticulaProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    content.owner = this;
    addAndMakeVisible (content);
    auto& s = proc.apvts;
    auto attach = [&] (LMKnob& k, const char* id) { content.addAndMakeVisible (k); sAtt.push_back (std::make_unique<SA> (s, id, k.slider)); };
    attach (drive, "drive");
    attach (low, "low");   attach (mid, "mid");     attach (air, "air");   attach (width, "width");
    attach (glue, "glue"); attach (tight, "tight"); attach (sat, "sat");   attach (ceiling, "ceiling");

    for (auto* b : { &monoBtn, &compareBtn }) { b->setClickingTogglesState (true); content.addAndMakeVisible (*b); }
    aMono    = std::make_unique<BA> (s, "bassmono", monoBtn);
    aCompare = std::make_unique<BA> (s, "compare",  compareBtn);
    compareBtn.setTooltip ("Escucha el original al mismo volumen que el procesado, para comparar sin enganarte con el volumen");

    resetBtn.onClick = [this] { proc.loudness.resetRequest = true; };
    content.addAndMakeVisible (resetBtn);

    juce::String lastCat;
    for (int i = 0; i < numParticulaPresets; ++i)
    {
        const juce::String cat (particulaPresets[i].category);
        if (cat != lastCat) { presetBox.addSectionHeading (cat.toUpperCase()); lastCat = cat; }
        presetBox.addItem (particulaPresets[i].name, i + 1);
    }
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
    };
    content.addAndMakeVisible (presetBox);
    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + numParticulaPresets) % numParticulaPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numParticulaPresets); };
    content.addAndMakeVisible (prevBtn);
    content.addAndMakeVisible (nextBtn);

    refreshPresetBox();
    setLookAndFeel (&look);

    // ventana escalable con proporcion fija
    const float startScale = juce::jlimit (0.6f, 2.0f, proc.uiScale);
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f), baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    proc.uiScale = startScale;
    setSize (juce::roundToInt (baseW * startScale), juce::roundToInt (baseH * startScale));
    startTimerHz (30);
}

ParticulaEditor::~ParticulaEditor() { setLookAndFeel (nullptr); }

void ParticulaEditor::refreshPresetBox()
{
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    lastPresetStamp = proc.presetChanged.load();
}

void ParticulaEditor::timerCallback()
{
    auto fall = [] (float& v, float target) { v = target > v ? target : v + (target - v) * 0.15f; };
    fall (grG, proc.grGlue.load()); fall (grT, proc.grTight.load()); fall (grL, proc.grLimit.load());
    auto pk = [] (float& v, float lin) { const float db = juce::Decibels::gainToDecibels (lin, -48.0f); v = db > v ? db : v - 1.2f; };
    pk (pkL, proc.peakL.load()); pk (pkR, proc.peakR.load());
    lufsM = proc.loudness.momentary.load();
    lufsS = proc.loudness.shortTerm.load();
    lufsI = proc.loudness.integrated.load();
    match = proc.matchDb.load();
    content.repaint (meterArea);
    if (proc.presetChanged.load() != lastPresetStamp) refreshPresetBox();
}

static juce::String fmtLufs (float v) { return v <= -69.9f ? juce::String ("--.-") : juce::String (v, 1); }

void ParticulaEditor::paint (juce::Graphics& g) { g.fillAll (lmui::bg); }

void ParticulaEditor::paintPanel (juce::Graphics& g)
{
    using namespace lmui;
    const float W = (float) baseW, H = (float) baseH;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff15130f), W * 0.5f, H * 0.35f, bg, 0, H, true));
    g.fillAll();
    // marco doble dorado
    g.setColour (goldD.withAlpha (0.6f)); g.drawRect (juce::Rectangle<float> (14, 14, W - 28, H - 28), 1.0f);
    g.setColour (goldD.withAlpha (0.25f)); g.drawRect (juce::Rectangle<float> (19, 19, W - 38, H - 38), 0.8f);

    // titulo
    g.setColour (cream);
    g.setFont (serif (50.0f, true, 0.16f));
    g.drawText ("LOUDMASTERZ", juce::Rectangle<float> (46, 30, 600, 60), juce::Justification::centredLeft);
    g.setColour (gold);
    g.setFont (serif (15.0f, false, 0.55f));
    g.drawText ("MASTERING CHAIN", juce::Rectangle<float> (50, 88, 400, 20), juce::Justification::centredLeft);
    // ornamento
    g.setColour (goldD); g.drawLine (46, 118, W - 46, 118, 1.0f);
    juce::Path d; d.addStar ({ W * 0.5f, 118 }, 4, 3, 7, 0.0f);
    g.setColour (bg); g.fillEllipse (W * 0.5f - 14, 104, 28, 28);
    g.setColour (gold); g.fillPath (d);

    // paneles
    auto box = [&] (juce::Rectangle<int> r, const juce::String& t)
    {
        auto f = r.toFloat();
        g.setColour (panel.withAlpha (0.8f)); g.fillRect (f);
        g.setColour (line); g.drawRect (f, 1.0f);
        g.setFont (serif (14.0f, false, 0.45f));
        const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), t) + 24;
        auto tr = juce::Rectangle<float> (f.getCentreX() - tw * 0.5f, f.getY() - 9, tw, 18);
        g.setColour (bg); g.fillRect (tr);
        g.setColour (gold); g.drawText (t, tr, juce::Justification::centred);
    };
    box (toneArea, "TONO  &  IMAGEN");
    box (dynArea, "DINAMICA  &  SALIDA");
    box (meterArea, "LOUDNESS");

    // halo de la perilla principal
    auto db = drive.getBounds().toFloat();
    const float rr = juce::jmin (db.getWidth(), db.getHeight()) * 0.5f;
    g.setGradientFill (juce::ColourGradient (gold.withAlpha (0.10f), db.getCentreX(), db.getCentreY() + 16, gold.withAlpha (0.0f), db.getCentreX() + rr * 1.05f, db.getCentreY() + 16, true));
    g.fillEllipse (db.getCentreX() - rr * 1.05f, db.getCentreY() + 16 - rr * 1.05f, rr * 2.1f, rr * 2.1f);

    // ---- medidores
    auto m = meterArea.toFloat().reduced (22, 24);
    g.setColour (cream); g.setFont (serif (64.0f, true));
    g.drawText (fmtLufs (lufsS), m.removeFromTop (66), juce::Justification::centred);
    g.setColour (gold); g.setFont (serif (13.0f, false, 0.4f));
    g.drawText ("LUFS  CORTO PLAZO", m.removeFromTop (18), juce::Justification::centred);
    m.removeFromTop (10);
    auto row = m.removeFromTop (54);
    auto half = row.removeFromLeft (row.getWidth() * 0.5f);
    auto small = [&] (juce::Rectangle<float> r, const juce::String& v, const char* t)
    {
        g.setColour (cream); g.setFont (serif (28.0f, true));
        g.drawText (v, r.removeFromTop (32), juce::Justification::centred);
        g.setColour (dim); g.setFont (serif (12.0f, false, 0.12f));
        g.drawText (t, r, juce::Justification::centred);
    };
    small (half, fmtLufs (lufsM), "MOMENTANEO");
    small (row, fmtLufs (lufsI), "INTEGRADO");
    g.setColour (line); g.drawHorizontalLine ((int) m.getY() + 6, m.getX(), m.getRight());
    m.removeFromTop (16);
    // reduccion de ganancia: lineas finas doradas
    auto bars = m.removeFromTop (96);
    auto pkArea = bars.removeFromRight (40);
    auto grBar = [&] (juce::Rectangle<float> r, const char* t, float v, float range)
    {
        g.setColour (dim); g.setFont (serif (13.0f, false, 0.12f));
        g.drawText (t, r.removeFromLeft (58), juce::Justification::centredLeft);
        g.setColour (cream); g.setFont (serif (14.0f, true));
        g.drawText ("-" + juce::String (v, 1), r.removeFromRight (46), juce::Justification::centredRight);
        auto b = r.reduced (6, r.getHeight() * 0.42f);
        g.setColour (line); g.fillRect (b);
        g.setColour (v > range * 0.66f ? hot : gold);
        g.fillRect (b.withWidth (b.getWidth() * juce::jlimit (0.0f, 1.0f, v / range)));
    };
    const float bh = bars.getHeight() / 3.0f;
    grBar (bars.removeFromTop (bh), "GLUE", grG, 12.0f);
    grBar (bars.removeFromTop (bh), "TIGHT", grT, 12.0f);
    grBar (bars, "LIMIT", grL, 12.0f);
    auto peakBar = [&] (juce::Rectangle<float> r, float v)
    {
        g.setColour (line); g.fillRect (r);
        const float t = juce::jlimit (0.0f, 1.0f, (v + 48.0f) / 48.0f);
        g.setColour (v > -1.5f ? hot : gold);
        g.fillRect (r.withTop (r.getBottom() - r.getHeight() * t));
    };
    peakBar (pkArea.removeFromLeft (14).withTrimmedLeft (4), pkL);
    pkArea.removeFromLeft (6);
    peakBar (pkArea.removeFromLeft (14), pkR);
    m.removeFromTop (14);
    g.setColour (dim); g.setFont (serif (13.0f, false));
    g.drawText ("Streaming -14   |   Trap / Club -9 a -7", m.removeFromTop (18), juce::Justification::centred);
    g.setColour (cream.withAlpha (0.85f));
    g.drawText ("Ganancia vs original: " + juce::String (match > 0 ? "+" : "") + juce::String (match, 1) + " dB", m.removeFromTop (18), juce::Justification::centred);

    // pie
    g.setColour (dim); g.setFont (serif (12.0f, false, 0.5f));
    g.drawText ("ZEROFIVE  /  111", juce::Rectangle<float> (0, H - 44, W, 16), juce::Justification::centred);
}

void ParticulaEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    proc.uiScale = s;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (juce::AffineTransform::scale (s));
    layout();
}

void ParticulaEditor::layout()
{
    nextBtn.setBounds (baseW - 82, 44, 36, 34);
    presetBox.setBounds (baseW - 82 - 6 - 300, 44, 300, 34);
    prevBtn.setBounds (presetBox.getX() - 42, 44, 36, 34);

    // izquierda: INPUT grande + botones
    drive.setBounds (46, 150, 300, 360);
    monoBtn.setBounds (66, 530, 260, 38);
    compareBtn.setBounds (66, 578, 260, 38);

    // centro: dos filas
    toneArea = { 372, 150, 470, 224 };
    dynArea  = { 372, 396, 470, 224 };
    auto rowLayout = [] (juce::Rectangle<int> r, std::initializer_list<LMKnob*> ks)
    {
        r = r.reduced (10, 0).withTrimmedTop (22).withTrimmedBottom (8);
        const int w = r.getWidth() / (int) ks.size();
        for (auto* k : ks) k->setBounds (r.removeFromLeft (w).reduced (4, 0));
    };
    rowLayout (toneArea, { &low, &mid, &air, &width });
    rowLayout (dynArea, { &glue, &tight, &sat, &ceiling });

    // derecha: loudness
    meterArea = { 866, 150, 268, 470 };
    resetBtn.setBounds (meterArea.getRight() - 78, meterArea.getBottom() - 46, 62, 30);
}
