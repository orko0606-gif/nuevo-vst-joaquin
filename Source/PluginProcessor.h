#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PresetManager.h"
#include <atomic>
#include <cmath>

class VariMu670AudioProcessor : public juce::AudioProcessor
{
public:
    VariMu670AudioProcessor();
    ~VariMu670AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    float getGainReductionDb() const noexcept { return currentGrDb.load (std::memory_order_relaxed); }
    bool  isBypassedNow()      const noexcept { return currentBypassed.load (std::memory_order_relaxed); }
    int   getCurrentModel()    const noexcept { return currentModel.load (std::memory_order_relaxed); }

private:
    struct BiquadFilter
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }

        void setHighPass (float freqHz, float sampleRate) noexcept
        {
            const float f = juce::jlimit (15.0f, sampleRate * 0.45f, freqHz);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * f / sampleRate;
            const float cosW0 = std::cos (w0);
            const float sinW0 = std::sin (w0);
            const float alpha = sinW0 / std::sqrt (2.0f);

            const float a0 = 1.0f + alpha;
            b0 =  ((1.0f + cosW0) * 0.5f) / a0;
            b1 = -(1.0f + cosW0) / a0;
            b2 =  ((1.0f + cosW0) * 0.5f) / a0;
            a1 = (-2.0f * cosW0) / a0;
            a2 =  (1.0f - alpha) / a0;
        }

        void setHighShelf (float freqHz, float gainDb, float sampleRate) noexcept
        {
            const float f = juce::jlimit (1000.0f, sampleRate * 0.42f, freqHz);
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * f / sampleRate;
            const float cosW0 = std::cos (w0);
            const float sinW0 = std::sin (w0);
            const float alpha = sinW0 * 0.5f * std::sqrt (2.0f);
            const float twoSqrtAAlpha = 2.0f * std::sqrt (A) * alpha;

            const float a0 = (A + 1.0f) - (A - 1.0f) * cosW0 + twoSqrtAAlpha;
            b0 = (A * ((A + 1.0f) + (A - 1.0f) * cosW0 + twoSqrtAAlpha)) / a0;
            b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosW0)) / a0;
            b2 = (A * ((A + 1.0f) + (A - 1.0f) * cosW0 - twoSqrtAAlpha)) / a0;
            a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosW0)) / a0;
            a2 = ((A + 1.0f) - (A - 1.0f) * cosW0 - twoSqrtAAlpha) / a0;
        }

        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    struct DcBlocker
    {
        float x1 = 0.0f, y1 = 0.0f, r = 0.995f;

        void reset() noexcept { x1 = 0.0f; y1 = 0.0f; }

        void setSampleRate (float sampleRate) noexcept
        {
            r = std::exp (-2.0f * juce::MathConstants<float>::pi * 10.0f / sampleRate);
        }

        inline float process (float x) noexcept
        {
            const float y = x - x1 + r * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };

    struct ModelProfile
    {
        float kneeFactor;     // Lower = firmer Vari-Mu grab, higher = gentler glue
        float tubeDriveScale; // Saturation intensity
        float tubeBias;       // Harmonic asymmetry (2nd harmonic warmth)
        float attScale;       // Circuit attack character
        float relScale;       // Circuit release character
        float airFreqHz;      // Transformer high-shelf center frequency
    };

    static ModelProfile getModelProfile (int modelIdx) noexcept
    {
        switch (modelIdx)
        {
            case 1:  return { 11.5f, 1.35f, 0.08f, 1.20f, 1.15f, 9500.0f }; // Solaris Mu (clean mastering glue)
            case 2:  return {  5.8f, 2.20f, 0.22f, 0.72f, 0.85f, 6500.0f }; // Vintage 176 (punchy vocal/perc grab)
            case 3:  return {  4.8f, 2.55f, 0.28f, 0.90f, 1.40f, 5200.0f }; // Brit 436 (thick vintage bloom)
            default: return {  8.0f, 1.80f, 0.15f, 1.00f, 1.00f, 8000.0f }; // JB-White (balanced studio 670)
        }
    }

    inline float tubeStage (float x, float warmth, const ModelProfile& mp, DcBlocker& dc) noexcept
    {
        const float drive = mp.tubeDriveScale;
        const float bias  = mp.tubeBias;
        const float biasOffset = std::tanh (bias);
        const float sat = dc.process ((std::tanh (x * drive + bias) - biasOffset) / drive);
        return x * (1.0f - warmth) + sat * warmth;
    }

    double currentSampleRate = 44100.0;
    float  lastScFreq  = -1.0f;
    float  lastAirDb   = -999.0f;
    int    lastAirModel = -1;

    BiquadFilter scHpfA, scHpfB;
    BiquadFilter airShelfL, airShelfR;
    DcBlocker    dcL, dcR;

    float fbA = 0.0f, fbB = 0.0f;
    float envA = 0.0f, envB = 0.0f;

    juce::SmoothedValue<float> inputGainSmooth;
    juce::SmoothedValue<float> outputGainSmooth;
    juce::SmoothedValue<float> warmthSmooth;
    juce::SmoothedValue<float> mixSmooth;
    juce::SmoothedValue<float> threshSmooth;
    juce::SmoothedValue<float> biasSmooth;
    juce::SmoothedValue<float> activeSmooth;

    std::atomic<float> currentGrDb     { 0.0f };
    std::atomic<bool>  currentBypassed { false };
    std::atomic<int>   currentModel    { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VariMu670AudioProcessor)
};
