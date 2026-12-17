#pragma once
#include "Look.h"
#include "Presets.h"
#include <atomic>
#include <vector>

// Filtros de ponderacion K (BS.1770) para cualquier sample rate
void makeKWeighting (double fs, dsp111::Biquad& pre, dsp111::Biquad& rlb);

// Medidor de loudness (ITU-R BS.1770 / EBU R128): momentaneo, corto plazo e integrado
class LoudnessMeter
{
public:
    void prepare (double fs);
    void reset();
    void process (const float* L, const float* R, int n);   // R puede ser nullptr

    std::atomic<float> momentary { -70.f }, shortTerm { -70.f }, integrated { -70.f };
    std::atomic<bool>  resetRequest { false };

private:
    void finishBlock();

    dsp111::Biquad pre[2], rlb[2];
    int blockLen = 4800, blockPos = 0;
    double blockSum = 0;
    std::vector<double> ring;   // 30 bloques de 100 ms
    int ringPos = 0, ringCount = 0;
    std::vector<double> histE;  // energia acumulada por bin (bloques de 400 ms)
    std::vector<int>    histN;
    bool stereo = true;
};

class ParticulaProcessor : public juce::AudioProcessor
{
public:
    ParticulaProcessor();
    ~ParticulaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LOUDMASTERZ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return numParticulaPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // medidores
    LoudnessMeter loudness;
    std::atomic<float> grLimit { 0.f }, grGlue { 0.f }, grTight { 0.f };
    std::atomic<float> peakL { 0.f }, peakR { 0.f };
    std::atomic<float> matchDb { 0.f };
    std::atomic<int>   presetChanged { 0 };

    int currentPreset = 0;
    float uiScale = 1.0f;   // tamano de la ventana (se guarda con el proyecto)

private:
    void updateEq();
    void limiterPrepare();

    static constexpr int osFactorLog2 = 2;   // 4x
    juce::dsp::Oversampling<float> oversampling { 2, osFactorLog2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };

    double fs = 48000.0, osRate = 192000.0;

    // EQ
    dsp111::Biquad eqLow[2], eqMid[2], eqAir[2];
    float lastLow = 99, lastMid = 99, lastAir = 99;

    // division de bandas para TIGHT / BASS MONO
    juce::dsp::LinkwitzRileyFilter<float> xover;

    // compresores
    dsp111::Biquad glueSc;
    float glueGr = 0, tightGr = 0;
    dsp111::DCBlock dc[2];

    // limitador con look-ahead (a 4x)
    int lookahead = 288;
    std::vector<float> delayL, delayR;
    int delayPos = 0;
    std::vector<float> dqVal; std::vector<long long> dqIdx;
    int dqHead = 0, dqTail = 0, dqCount = 0;
    long long sampleIdx = 0;
    std::vector<float> avgRing; int avgPos = 0; double avgSum = 0;
    float relState = 1.0f;

    // A/B con volumen igualado
    juce::AudioBuffer<float> dryCopy;
    std::vector<float> dryDelay[2];
    int dryPos = 0, dryLen = 1;
    double inMS = 1e-9, outMS = 1e-9;
    dsp111::Biquad kwInPre[2], kwInRlb[2], kwOutPre[2], kwOutRlb[2];
    float glueMakeDb = 0, tightMakeDb = 0;
    juce::SmoothedValue<float> compareSm, driveSm, widthSm;

    std::atomic<float>* pDrive; std::atomic<float>* pLow;  std::atomic<float>* pMid;  std::atomic<float>* pAir;
    std::atomic<float>* pGlue;  std::atomic<float>* pTight; std::atomic<float>* pSat; std::atomic<float>* pWidth;
    std::atomic<float>* pMono;  std::atomic<float>* pCeil;  std::atomic<float>* pCompare;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParticulaProcessor)
};
