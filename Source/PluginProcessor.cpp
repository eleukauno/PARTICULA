#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// ================================================================
//  LoudnessMeter (BS.1770-4)
// ================================================================
static constexpr int kBins = 800;          // -70 .. +10 LUFS en pasos de 0.1
static inline float toLufs (double e) { return e > 1e-12 ? (float) (-0.691 + 10.0 * std::log10 (e)) : -70.0f; }

void makeKWeighting (double rate, dsp111::Biquad& pre, dsp111::Biquad& rlb)
{
    // Etapa 1: shelf de agudos (modelo de la cabeza)
    {
        const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / rate);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
        const double a0 = 1.0 + K / Q + K * K;
        pre.b0 = (Vh + Vb * K / Q + K * K) / a0;
        pre.b1 = 2.0 * (K * K - Vh) / a0;
        pre.b2 = (Vh - Vb * K / Q + K * K) / a0;
        pre.a1 = 2.0 * (K * K - 1.0) / a0;
        pre.a2 = (1.0 - K / Q + K * K) / a0;
        pre.reset();
    }
    // Etapa 2: pasa altos RLB
    {
        const double f0 = 38.13547087602444, Q = 0.5003270373238773;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / rate);
        const double den = 1.0 + K / Q + K * K;
        rlb.b0 = 1.0; rlb.b1 = -2.0; rlb.b2 = 1.0;
        rlb.a1 = 2.0 * (K * K - 1.0) / den;
        rlb.a2 = (1.0 - K / Q + K * K) / den;
        rlb.reset();
    }
}

void LoudnessMeter::prepare (double rate)
{
    for (int c = 0; c < 2; ++c) makeKWeighting (rate, pre[c], rlb[c]);
    blockLen = juce::jmax (1, juce::roundToInt (rate * 0.1));
    ring.assign (30, 0.0);
    histE.assign (kBins, 0.0);
    histN.assign (kBins, 0);
    reset();
}

void LoudnessMeter::reset()
{
    blockPos = 0; blockSum = 0; ringPos = 0; ringCount = 0;
    std::fill (ring.begin(), ring.end(), 0.0);
    std::fill (histE.begin(), histE.end(), 0.0);
    std::fill (histN.begin(), histN.end(), 0);
    for (auto& b : pre) b.reset();
    for (auto& b : rlb) b.reset();
    momentary = -70.f; shortTerm = -70.f; integrated = -70.f;
}

void LoudnessMeter::finishBlock()
{
    ring[(size_t) ringPos] = blockSum / blockLen;
    ringPos = (ringPos + 1) % 30;
    ringCount = juce::jmin (30, ringCount + 1);
    blockSum = 0;

    auto meanOfLast = [this] (int k)
    {
        k = juce::jmin (k, ringCount);
        double s = 0;
        for (int i = 1; i <= k; ++i) s += ring[(size_t) ((ringPos - i + 30) % 30)];
        return k > 0 ? s / k : 0.0;
    };

    const double eM = meanOfLast (4);
    momentary = toLufs (eM);
    shortTerm = toLufs (meanOfLast (30));

    if (ringCount >= 4)
    {
        const float l = toLufs (eM);
        if (l > -70.0f)
        {
            const int bin = juce::jlimit (0, kBins - 1, (int) ((l + 70.0f) * 10.0f));
            histE[(size_t) bin] += eM;
            histN[(size_t) bin] += 1;
        }
        // integrado con compuerta relativa de -10 LU
        double sE = 0; long sN = 0;
        for (int b = 0; b < kBins; ++b) { sE += histE[(size_t) b]; sN += histN[(size_t) b]; }
        if (sN > 0)
        {
            const float rel = toLufs (sE / sN) - 10.0f;
            const int startBin = juce::jlimit (0, kBins - 1, (int) ((rel + 70.0f) * 10.0f));
            double gE = 0; long gN = 0;
            for (int b = startBin; b < kBins; ++b) { gE += histE[(size_t) b]; gN += histN[(size_t) b]; }
            if (gN > 0) integrated = toLufs (gE / gN);
        }
    }
}

void LoudnessMeter::process (const float* L, const float* R, int n)
{
    if (resetRequest.exchange (false)) reset();
    for (int i = 0; i < n; ++i)
    {
        const float l = rlb[0].process (pre[0].process (L[i]));
        double e = (double) l * l;
        if (R) { const float r = rlb[1].process (pre[1].process (R[i])); e += (double) r * r; }
        else   e *= 2.0;   // mono: se escucha por los dos parlantes
        blockSum += e;
        if (++blockPos >= blockLen) { blockPos = 0; finishBlock(); }
    }
}

// ================================================================
//  ParticulaProcessor
// ================================================================
ParticulaProcessor::ParticulaProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARTICULA", createLayout())
{
    pDrive = apvts.getRawParameterValue ("drive");
    pLow   = apvts.getRawParameterValue ("low");
    pMid   = apvts.getRawParameterValue ("mid");
    pAir   = apvts.getRawParameterValue ("air");
    pGlue  = apvts.getRawParameterValue ("glue");
    pTight = apvts.getRawParameterValue ("tight");
    pSat   = apvts.getRawParameterValue ("sat");
    pWidth = apvts.getRawParameterValue ("width");
    pMono  = apvts.getRawParameterValue ("bassmono");
    pCeil  = apvts.getRawParameterValue ("ceiling");
    pCompare = apvts.getRawParameterValue ("compare");
}

APVTS::ParameterLayout ParticulaProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto db1 = [] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; };
    auto pct = [] (float v, int) { return juce::String (juce::roundToInt (v)); };
    auto addF = [&] (const char* id, const char* name, float lo, float hi, float def, auto fn, float skew = 1.0f)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (lo, hi, 0.01f, skew), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
    };

    addF ("drive", "Input",       0.f, 18.f, 0.f, db1);
    addF ("low",   "Low",        -6.f,  6.f, 0.f, db1);
    addF ("mid",   "Presencia",  -6.f,  6.f, 0.f, db1);
    addF ("air",   "Air",        -6.f,  6.f, 0.f, db1);
    addF ("glue",  "Glue",        0.f, 100.f, 0.f, pct);
    addF ("tight", "Tight",       0.f, 100.f, 0.f, pct);
    addF ("sat",   "Saturacion",  0.f, 100.f, 0.f, pct);
    addF ("width", "Width",       0.f, 200.f, 100.f, [] (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; });
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bassmono", 1 }, "Bass Mono", false));
    addF ("ceiling", "Ceiling",  -3.f, 0.f, -1.f, [] (float v, int) { return juce::String (v, 1) + " dB"; });
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "compare", 1 }, "A/B Igualado", false));

    return { p.begin(), p.end() };
}

bool ParticulaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out == l.getMainInputChannelSet();
}

void ParticulaProcessor::limiterPrepare()
{
    // look-ahead de ~1.5 ms, multiplo de 4 para que la latencia sea entera a la tasa original
    lookahead = juce::jmax (4, juce::roundToInt (0.0015 * osRate / 4.0) * 4);
    delayL.assign ((size_t) lookahead, 0.f);
    delayR.assign ((size_t) lookahead, 0.f);
    delayPos = 0;
    dqVal.assign ((size_t) lookahead + 4, 1.f);
    dqIdx.assign ((size_t) lookahead + 4, 0);
    dqHead = dqTail = dqCount = 0;
    sampleIdx = 0;
    avgRing.assign ((size_t) lookahead, 1.f);
    avgPos = 0; avgSum = lookahead;
    relState = 1.0f;
}

void ParticulaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    osRate = fs * (1 << osFactorLog2);

    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);
    limiterPrepare();

    const int lat = juce::roundToInt (oversampling.getLatencyInSamples()) + lookahead / (1 << osFactorLog2);
    setLatencySamples (lat);

    dryLen = juce::jmax (1, lat);
    for (auto& d : dryDelay) d.assign ((size_t) dryLen, 0.f);
    dryPos = 0;
    dryCopy.setSize (2, samplesPerBlock);

    for (int c = 0; c < 2; ++c) { eqLow[c].reset(); eqMid[c].reset(); eqAir[c].reset(); dc[c].prepare (osRate); }
    lastLow = lastMid = lastAir = 99;
    updateEq();

    juce::dsp::ProcessSpec spec { fs, (juce::uint32) samplesPerBlock, 2 };
    xover.prepare (spec);
    xover.setCutoffFrequency (120.0f);
    xover.reset();

    glueSc.setHighPass (fs, 90.0); glueSc.reset();
    glueGr = tightGr = 0;
    inMS = outMS = 1e-9;
    for (int c = 0; c < 2; ++c) { makeKWeighting (fs, kwInPre[c], kwInRlb[c]); makeKWeighting (fs, kwOutPre[c], kwOutRlb[c]); }
    glueMakeDb = tightMakeDb = 0;

    driveSm.reset (fs, 0.05);   driveSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));
    widthSm.reset (fs, 0.05);   widthSm.setCurrentAndTargetValue (pWidth->load() * 0.01f);
    compareSm.reset (fs, 0.03); compareSm.setCurrentAndTargetValue (pCompare->load() > 0.5f ? 1.f : 0.f);

    loudness.prepare (fs);
}

void ParticulaProcessor::updateEq()
{
    const float lo = pLow->load(), mi = pMid->load(), ai = pAir->load();
    if (lo != lastLow) { for (auto& f : eqLow) { if (std::abs (lo) < 0.01f) f.setPassthrough(); else f.setLowShelf (fs, 90.0, lo, 0.6); } lastLow = lo; }
    if (mi != lastMid) { for (auto& f : eqMid) { if (std::abs (mi) < 0.01f) f.setPassthrough(); else f.setPeak (fs, 2500.0, mi, 0.7); } lastMid = mi; }
    if (ai != lastAir) { for (auto& f : eqAir) { if (std::abs (ai) < 0.01f) f.setPassthrough(); else f.setHighShelf (fs, 11000.0, ai, 0.6); } lastAir = ai; }
}

// curva de compresion con rodilla suave (devuelve dB de reduccion)
static inline float compCurve (float levelDb, float thr, float ratio, float knee) noexcept
{
    const float slope = 1.0f - 1.0f / ratio;
    const float over = levelDb - thr;
    if (over <= -knee * 0.5f) return 0.0f;
    if (over < knee * 0.5f) { const float k = over + knee * 0.5f; return slope * k * k / (2.0f * knee); }
    return slope * over;
}

void ParticulaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (numCh == 0 || n == 0) return;

    if (dryCopy.getNumSamples() < n) dryCopy.setSize (2, n, false, false, true);
    for (int c = 0; c < numCh; ++c) dryCopy.copyFrom (c, 0, buffer, c, 0, n);

    updateEq();
    driveSm.setTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));
    widthSm.setTargetValue (pWidth->load() * 0.01f);
    compareSm.setTargetValue (pCompare->load() > 0.5f ? 1.f : 0.f);

    const float glue = pGlue->load(), tight = pTight->load();
    const float glueThr = -4.0f - glue * 0.22f;
    const float tightRatio = 1.0f + tight * 0.04f;
    const bool  bassMono = pMono->load() > 0.5f;
    const float satAmt = pSat->load() * 0.01f;
    const float ceilLin = juce::Decibels::decibelsToGain (pCeil->load());

    const float gA = dsp111::coefFromMs (30.0, fs), gR = dsp111::coefFromMs (280.0, fs);
    const float tA = dsp111::coefFromMs (12.0, fs), tR = dsp111::coefFromMs (140.0, fs);
    const float slow = 1.0f - dsp111::coefFromMs (2500.0, fs);
    const float mk = 1.0f - dsp111::coefFromMs (1200.0, fs);   // auto makeup lento (no bombea)

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    float maxGlue = 0, maxTight = 0;

    // ---------------- etapa a tasa original ----------------
    for (int i = 0; i < n; ++i)
    {
        float xl = L[i], xr = R ? R[i] : xl;
        {
            const float kl = kwInRlb[0].process (kwInPre[0].process (xl));
            const float kr = kwInRlb[1].process (kwInPre[1].process (xr));
            inMS += (0.5 * ((double) kl * kl + (double) kr * kr) - inMS) * slow;
        }

        const float drive = driveSm.getNextValue();
        const float width = widthSm.getNextValue();
        xl *= drive; xr *= drive;

        // EQ de color
        xl = eqAir[0].process (eqMid[0].process (eqLow[0].process (xl)));
        xr = eqAir[1].process (eqMid[1].process (eqLow[1].process (xr)));

        // division en 120 Hz
        float lowL, highL, lowR, highR;
        xover.processSample (0, xl, lowL, highL);
        xover.processSample (1, xr, lowR, highR);

        // TIGHT: controla el subgrave/808 (compresion solo del grave)
        if (tight > 0.01f)
        {
            const float lvl = juce::Decibels::gainToDecibels (juce::jmax (std::abs (lowL), std::abs (lowR)), -100.0f);
            const float tgt = compCurve (lvl, -20.0f, tightRatio, 6.0f);
            tightGr = tgt + (tgt > tightGr ? tA : tR) * (tightGr - tgt);
            tightMakeDb += (tightGr * 0.9f - tightMakeDb) * mk;
            const float g = juce::Decibels::decibelsToGain (tightMakeDb - tightGr);
            lowL *= g; lowR *= g;
            maxTight = juce::jmax (maxTight, tightGr);
        }
        else { tightGr = 0; tightMakeDb = 0; }

        if (bassMono) { const float m = 0.5f * (lowL + lowR); lowL = lowR = m; }

        // WIDTH sobre lo que esta arriba de 120 Hz
        const float M = 0.5f * (highL + highR), S = 0.5f * (highL - highR) * width;
        float yl = lowL + M + S, yr = lowR + M - S;

        // GLUE: compresor de bus 2:1, detector sin graves para que no bombee con el bombo
        if (glue > 0.01f)
        {
            const float sc = std::abs (glueSc.process (0.5f * (yl + yr)));
            const float lvl = juce::Decibels::gainToDecibels (sc, -100.0f);
            const float tgt = compCurve (lvl, glueThr, 2.0f, 6.0f);
            glueGr = tgt + (tgt > glueGr ? gA : gR) * (glueGr - tgt);
            glueMakeDb += (glueGr - glueMakeDb) * mk;
            const float g = juce::Decibels::decibelsToGain (glueMakeDb - glueGr);
            yl *= g; yr *= g;
            maxGlue = juce::jmax (maxGlue, glueGr);
        }
        else { glueGr = 0; glueMakeDb = 0; }

        L[i] = yl;
        if (R) R[i] = yr;
    }

    // ---------------- saturacion + limitador a 4x ----------------
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) n);
    auto up = oversampling.processSamplesUp (block);
    const int un = (int) up.getNumSamples();
    float* uL = up.getChannelPointer (0);
    float* uR = numCh > 1 ? up.getChannelPointer (1) : nullptr;

    const float relCoef = dsp111::coefFromMs (90.0, osRate);
    const int W = lookahead + 1;
    const int cap = (int) dqVal.size();
    float minGain = 1.0f;

    for (int i = 0; i < un; ++i)
    {
        float l = uL[i], r = uR ? uR[i] : l;
        if (satAmt > 0.001f)
        {
            l = dc[0].process (dsp111::masterSat (l, satAmt));
            if (uR) r = dc[1].process (dsp111::masterSat (r, satAmt)); else r = l;
        }

        // ganancia necesaria para no pasar el techo
        const float pk = juce::jmax (std::abs (l), std::abs (r));
        const float req = pk > ceilLin ? ceilLin / pk : 1.0f;

        // minimo deslizante (deque monotono)
        while (dqCount > 0)
        {
            const int back = (dqTail - 1 + cap) % cap;
            if (dqVal[(size_t) back] >= req) { dqTail = back; --dqCount; } else break;
        }
        dqVal[(size_t) dqTail] = req; dqIdx[(size_t) dqTail] = sampleIdx;
        dqTail = (dqTail + 1) % cap; ++dqCount;
        while (dqCount > 0 && dqIdx[(size_t) dqHead] <= sampleIdx - W) { dqHead = (dqHead + 1) % cap; --dqCount; }
        const float h = dqVal[(size_t) dqHead];

        // ataque instantaneo (ya anticipado), release suave
        relState = h < relState ? h : h + relCoef * (relState - h);

        // suavizado de la ganancia sobre la ventana de look-ahead
        avgSum += relState - avgRing[(size_t) avgPos];
        avgRing[(size_t) avgPos] = relState;
        avgPos = (avgPos + 1) % lookahead;
        const float gain = (float) (avgSum / lookahead);
        minGain = juce::jmin (minGain, gain);

        // audio retrasado
        const float dl = delayL[(size_t) delayPos], dr = delayR[(size_t) delayPos];
        delayL[(size_t) delayPos] = l; delayR[(size_t) delayPos] = r;
        delayPos = (delayPos + 1) % lookahead;

        uL[i] = dl * gain;
        if (uR) uR[i] = dr * gain;
        ++sampleIdx;
    }

    oversampling.processSamplesDown (block);

    // ---------------- techo de seguridad + A/B igualado ----------------
    float pl = 0, pr = 0;
    for (int i = 0; i < n; ++i)
    {
        float yl = juce::jlimit (-ceilLin, ceilLin, L[i]);
        float yr = R ? juce::jlimit (-ceilLin, ceilLin, R[i]) : yl;
        {
            const float kl = kwOutRlb[0].process (kwOutPre[0].process (yl));
            const float kr = kwOutRlb[1].process (kwOutPre[1].process (yr));
            outMS += (0.5 * ((double) kl * kl + (double) kr * kr) - outMS) * slow;
        }

        // seco retrasado la misma latencia que el procesado
        const float dlx = dryDelay[0][(size_t) dryPos], drx = dryDelay[1][(size_t) dryPos];
        dryDelay[0][(size_t) dryPos] = dryCopy.getSample (0, i);
        dryDelay[1][(size_t) dryPos] = numCh > 1 ? dryCopy.getSample (1, i) : dryCopy.getSample (0, i);
        dryPos = (dryPos + 1) % dryLen;

        const float cmp = compareSm.getNextValue();
        if (cmp > 0.0001f)
        {
            const float match = (float) juce::jlimit (0.05, 20.0, std::sqrt (outMS / juce::jmax (1e-12, inMS)));
            yl += (dlx * match - yl) * cmp;
            yr += (drx * match - yr) * cmp;
        }

        L[i] = yl;
        if (R) R[i] = yr;
        pl = juce::jmax (pl, std::abs (yl));
        pr = juce::jmax (pr, std::abs (yr));
    }

    loudness.process (L, R, n);
    grLimit.store (-juce::Decibels::gainToDecibels (minGain, -60.0f));
    grGlue.store (maxGlue);
    grTight.store (maxTight);
    peakL.store (pl);
    peakR.store (R ? pr : pl);
    matchDb.store ((float) (10.0 * std::log10 (juce::jmax (1e-12, outMS) / juce::jmax (1e-12, inMS))));
}

void ParticulaProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= numParticulaPresets) return;
    currentPreset = index;
    const auto& pr = particulaPresets[index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("drive", pr.drive); set ("low", pr.low); set ("mid", pr.mid); set ("air", pr.air);
    set ("glue", pr.glue);   set ("tight", pr.tight); set ("sat", pr.sat); set ("width", pr.width);
    set ("bassmono", pr.bassMono ? 1.f : 0.f); set ("ceiling", pr.ceiling);
    presetChanged.fetch_add (1);
}

const juce::String ParticulaProcessor::getProgramName (int index)
{
    if (index < 0 || index >= numParticulaPresets) return {};
    return juce::String (particulaPresets[index].category) + " - " + particulaPresets[index].name;
}

void ParticulaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ParticulaProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, numParticulaPresets - 1, (int) vt.getProperty ("preset", 0));
            uiScale = juce::jlimit (0.6f, 2.0f, (float) vt.getProperty ("uiScale", 1.0f));
            apvts.replaceState (vt);
            presetChanged.fetch_add (1);
        }
}

juce::AudioProcessorEditor* ParticulaProcessor::createEditor() { return new ParticulaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ParticulaProcessor(); }
