#include "PluginEditor.h"

ParticulaEditor::ParticulaEditor (ParticulaProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    auto& s = proc.apvts;
    auto attach = [&] (Knob111& k, const char* id) { addAndMakeVisible (k); sAtt.push_back (std::make_unique<SA> (s, id, k.slider)); };
    attach (drive, "drive");
    attach (low, "low");   attach (mid, "mid");     attach (air, "air");   attach (width, "width");
    attach (glue, "glue"); attach (tight, "tight"); attach (sat, "sat");   attach (ceiling, "ceiling");

    drive.label.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    drive.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);

    for (auto* b : { &monoBtn, &compareBtn }) { b->setClickingTogglesState (true); addAndMakeVisible (*b); }
    aMono    = std::make_unique<BA> (s, "bassmono", monoBtn);
    aCompare = std::make_unique<BA> (s, "compare",  compareBtn);
    compareBtn.setTooltip ("Escucha el original al mismo volumen que el procesado, para comparar sin enganarte con el volumen");

    resetBtn.onClick = [this] { proc.loudness.resetRequest = true; };
    addAndMakeVisible (resetBtn);

    for (auto* c : std::initializer_list<juce::Component*> { &glueBar, &tightBar, &limBar, &pkL, &pkR })
        addAndMakeVisible (c);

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
    addAndMakeVisible (presetBox);
    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + numParticulaPresets) % numParticulaPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numParticulaPresets); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    refreshPresetBox();
    setLookAndFeel (&look);
    setSize (940, 500);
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
    glueBar.setGR (proc.grGlue.load());
    tightBar.setGR (proc.grTight.load());
    limBar.setGR (proc.grLimit.load());
    pkL.setLevel (proc.peakL.load());
    pkR.setLevel (proc.peakR.load());
    lufsM = proc.loudness.momentary.load();
    lufsS = proc.loudness.shortTerm.load();
    lufsI = proc.loudness.integrated.load();
    match = proc.matchDb.load();
    repaint (meterArea);
    if (proc.presetChanged.load() != lastPresetStamp) refreshPresetBox();
}

static juce::String fmtLufs (float v) { return v <= -69.9f ? juce::String ("--.-") : juce::String (v, 1); }

void ParticulaEditor::paint (juce::Graphics& g)
{
    using namespace colours111;
    g.fillAll (bg);

    auto top = getLocalBounds().removeFromTop (56).toFloat();
    g.setColour (panel);
    g.fillRect (top);
    g.setColour (accent.withAlpha (0.5f));
    g.fillRect (top.removeFromBottom (1.5f));

    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("PARTICULA", 20, 8, 170, 40, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("CADENA DE MASTER  /  111", 192, 22, 220, 16, juce::Justification::centredLeft);

    // halo detras de la perilla principal
    auto db = drive.getBounds().toFloat();
    const float rr = juce::jmin (db.getWidth(), db.getHeight()) * 0.5f;
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.20f), db.getCentreX(), db.getCentreY() + 8,
                                             accent.withAlpha (0.0f), db.getCentreX() + rr * 1.1f, db.getCentreY() + 8, true));
    g.fillEllipse (db.getCentreX() - rr * 1.1f, db.getCentreY() + 8 - rr * 1.1f, rr * 2.2f, rr * 2.2f);

    // paneles
    auto panelFor = [&] (juce::Rectangle<int> r, const char* title)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (textDim.withAlpha (0.7f));
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (title, r.reduced (12, 6).removeFromTop (12), juce::Justification::centredLeft);
    };
    auto knobsArea = getLocalBounds().withTrimmedTop (56).reduced (14).withTrimmedLeft (230).withTrimmedRight (230);
    panelFor (knobsArea.removeFromTop (knobsArea.getHeight() / 2 - 4), "TONO  /  IMAGEN");
    knobsArea.removeFromTop (8);
    panelFor (knobsArea, "DINAMICA  /  SALIDA");

    // medidor de loudness
    panelFor (meterArea, "LOUDNESS (LUFS)");
    auto m = meterArea.reduced (14).withTrimmedTop (14);
    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (46.0f, juce::Font::bold)));
    g.drawText (fmtLufs (lufsS), m.removeFromTop (54), juce::Justification::centred);
    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("CORTO PLAZO", m.removeFromTop (14), juce::Justification::centred);
    m.removeFromTop (10);

    auto row = m.removeFromTop (40);
    auto half = row.removeFromLeft (row.getWidth() / 2);
    auto small = [&] (juce::Rectangle<int> r, const juce::String& v, const char* t)
    {
        g.setColour (text);
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawText (v, r.removeFromTop (24), juce::Justification::centred);
        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (t, r, juce::Justification::centred);
    };
    small (half, fmtLufs (lufsM), "MOMENTANEO");
    small (row, fmtLufs (lufsI), "INTEGRADO");

    // referencia de volumen
    m.removeFromTop (6);
    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("Streaming -14  |  Trap/Club -9 a -7", m.removeFromTop (14), juce::Justification::centred);
    g.drawText ("Ganancia vs original: " + juce::String (match > 0 ? "+" : "") + juce::String (match, 1) + " dB",
                m.removeFromTop (14), juce::Justification::centred);
}

void ParticulaEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (56).reduced (14, 12);
    nextBtn.setBounds (top.removeFromRight (32));
    top.removeFromRight (6);
    presetBox.setBounds (top.removeFromRight (260));
    top.removeFromRight (6);
    prevBtn.setBounds (top.removeFromRight (32));

    r.reduce (14, 14);

    // izquierda: INPUT gigante + botones
    auto left = r.removeFromLeft (216);
    auto btns = left.removeFromBottom (78);
    monoBtn.setBounds (btns.removeFromTop (34).reduced (14, 0));
    btns.removeFromTop (8);
    compareBtn.setBounds (btns.removeFromTop (34).reduced (14, 0));
    drive.setBounds (left.reduced (4, 20));
    r.removeFromLeft (14);

    // derecha: medidores
    auto right = r.removeFromRight (216);
    r.removeFromRight (14);
    meterArea = right.removeFromTop (226);
    resetBtn.setBounds (meterArea.getRight() - 64, meterArea.getY() + 6, 54, 20);
    right.removeFromTop (10);
    auto bars = right.removeFromRight (52);
    pkL.setBounds (bars.removeFromLeft (22));
    bars.removeFromLeft (8);
    pkR.setBounds (bars.removeFromLeft (22));
    right.removeFromRight (10);
    const int bh = right.getHeight() / 3;
    glueBar.setBounds (right.removeFromTop (bh));
    tightBar.setBounds (right.removeFromTop (bh));
    limBar.setBounds (right);

    // centro: dos filas de perillas
    auto row1 = r.removeFromTop (r.getHeight() / 2 - 4).reduced (8, 0).withTrimmedTop (18);
    r.removeFromTop (8);
    auto row2 = r.reduced (8, 0).withTrimmedTop (18);
    auto layoutRow = [] (juce::Rectangle<int> row, std::initializer_list<Knob111*> ks)
    {
        const int w = row.getWidth() / (int) ks.size();
        for (auto* k : ks) k->setBounds (row.removeFromLeft (w).reduced (4, 2));
    };
    layoutRow (row1, { &low, &mid, &air, &width });
    layoutRow (row2, { &glue, &tight, &sat, &ceiling });
}
