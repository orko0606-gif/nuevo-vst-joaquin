#include "PluginProcessor.h"
#include "PluginEditor.h"

VariMu670AudioProcessor::VariMu670AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      presetManager (apvts)
{
}

VariMu670AudioProcessor::~VariMu670AudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout VariMu670AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "model", 1 }, "Emulacion",
        juce::StringArray { "JB-White", "Solaris Mu", "Vintage 176", "Brit 436" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "limit", 1 }, "Modo Limit", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ms_mode", 1 }, "Mid/Side", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input", 1 }, "Input",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "thresh", 1 }, "Threshold",
        juce::NormalisableRange<float> (-36.0f, 0.0f, 0.5f), -14.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "bias", 1 }, "DC Bias",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sc_hpf", 1 }, "SC HPF",
        juce::NormalisableRange<float> (20.0f, 250.0f, 1.0f, 0.5f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "attack", 1 }, "Attack",
        juce::NormalisableRange<float> (1.0f, 100.0f, 0.5f, 0.5f), 15.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "release", 1 }, "Release",
        juce::NormalisableRange<float> (50.0f, 1500.0f, 1.0f, 0.5f), 250.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "warmth", 1 }, "Tube Drive",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 30.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "air", 1 }, "Trafo Air",
        juce::NormalisableRange<float> (-3.0f, 6.0f, 0.1f), 0.5f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return { params.begin(), params.end() };
}

juce::AudioProcessorParameter* VariMu670AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

const juce::String VariMu670AudioProcessor::getName() const { return JucePlugin_Name; }
bool VariMu670AudioProcessor::acceptsMidi() const { return false; }
bool VariMu670AudioProcessor::producesMidi() const { return false; }
bool VariMu670AudioProcessor::isMidiEffect() const { return false; }
double VariMu670AudioProcessor::getTailLengthSeconds() const { return 0.0; }

int VariMu670AudioProcessor::getNumPrograms() { return 1; }
int VariMu670AudioProcessor::getCurrentProgram() { return 0; }
void VariMu670AudioProcessor::setCurrentProgram (int) {}
const juce::String VariMu670AudioProcessor::getProgramName (int) { return {}; }
void VariMu670AudioProcessor::changeProgramName (int, const juce::String&) {}

void VariMu670AudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    const float sr = static_cast<float> (sampleRate);

    scHpfA.reset();
    scHpfB.reset();
    airShelfL.reset();
    airShelfR.reset();
    dcL.reset();
    dcR.reset();
    dcL.setSampleRate (sr);
    dcR.setSampleRate (sr);

    fbA = fbB = 0.0f;
    envA = envB = 0.0f;
    lastScFreq = -1.0f;
    lastAirDb = -999.0f;
    lastAirModel = -1;

    inputGainSmooth.reset  (sampleRate, 0.02);
    outputGainSmooth.reset (sampleRate, 0.02);
    warmthSmooth.reset     (sampleRate, 0.02);
    mixSmooth.reset        (sampleRate, 0.02);
    threshSmooth.reset     (sampleRate, 0.02);
    biasSmooth.reset       (sampleRate, 0.02);
    activeSmooth.reset     (sampleRate, 0.015);
    activeSmooth.setCurrentAndTargetValue (1.0f);

    currentGrDb.store (0.0f, std::memory_order_relaxed);
    currentBypassed.store (false, std::memory_order_relaxed);
}

void VariMu670AudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VariMu670AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void VariMu670AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const float sr = static_cast<float> (currentSampleRate);

    const int   modelIdx = static_cast<int> (std::round (apvts.getRawParameterValue ("model")->load()));
    const bool  limitOn  = apvts.getRawParameterValue ("limit")->load() > 0.5f;
    const bool  msOn     = (apvts.getRawParameterValue ("ms_mode")->load() > 0.5f) && (numChannels > 1);
    const bool  bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    const float inDb     = apvts.getRawParameterValue ("input")->load();
    const float threshDb = apvts.getRawParameterValue ("thresh")->load();
    const float biasPct  = apvts.getRawParameterValue ("bias")->load() * 0.01f;
    const float scFreq   = apvts.getRawParameterValue ("sc_hpf")->load();
    const float attMs    = apvts.getRawParameterValue ("attack")->load();
    const float relMs    = apvts.getRawParameterValue ("release")->load();
    const float warmth   = apvts.getRawParameterValue ("warmth")->load() * 0.01f;
    const float airDb    = apvts.getRawParameterValue ("air")->load();
    const float mix      = apvts.getRawParameterValue ("mix")->load() * 0.01f;
    const float outDb    = apvts.getRawParameterValue ("output")->load();

    currentBypassed.store (bypassed, std::memory_order_relaxed);
    currentModel.store    (modelIdx, std::memory_order_relaxed);

    const auto mp = getModelProfile (modelIdx);

    inputGainSmooth.setTargetValue  (juce::Decibels::decibelsToGain (inDb));
    outputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (outDb));
    warmthSmooth.setTargetValue     (warmth);
    mixSmooth.setTargetValue        (mix);
    threshSmooth.setTargetValue     (threshDb);
    biasSmooth.setTargetValue       (biasPct);
    activeSmooth.setTargetValue     (bypassed ? 0.0f : 1.0f);

    if (std::abs (scFreq - lastScFreq) > 0.01f)
    {
        scHpfA.setHighPass (scFreq, sr);
        scHpfB.setHighPass (scFreq, sr);
        lastScFreq = scFreq;
    }

    if (std::abs (airDb - lastAirDb) > 0.01f || modelIdx != lastAirModel)
    {
        airShelfL.setHighShelf (mp.airFreqHz, airDb, sr);
        airShelfR.setHighShelf (mp.airFreqHz, airDb, sr);
        lastAirDb = airDb;
        lastAirModel = modelIdx;
    }

    const float effAttSec = std::max (0.0008f, (attMs * 0.001f) * mp.attScale * (limitOn ? 0.65f : 1.0f));
    const float effRelSec = std::max (0.005f,  (relMs * 0.001f) * mp.relScale);
    const float attCoeff  = std::exp (-1.0f / (effAttSec * sr));
    const float relCoeff  = std::exp (-1.0f / (effRelSec * sr));

    float* left  = buffer.getWritePointer (0);
    float* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    float blockMinGrDb = 0.0f;

    auto computeVariMuGr = [&] (float envVal, float thr, float bias01) noexcept -> float
    {
        const float envDb = 20.0f * std::log10 (std::max (envVal, 1.0e-5f));
        const float over  = std::max (0.0f, envDb - thr);
        // DC Bias adjusts Vari-Mu tube knee softness; Limit mode steepens the ratio
        const float knee  = std::max (1.5f, mp.kneeFactor * (1.45f - 0.85f * bias01) * (limitOn ? 0.45f : 1.0f));
        const float slope = limitOn ? 1.12f : 0.92f;
        return -slope * (over * over) / (over + knee);
    };

    for (int i = 0; i < numSamples; ++i)
    {
        const float inG  = inputGainSmooth.getNextValue();
        const float outG = outputGainSmooth.getNextValue();
        const float wrm  = warmthSmooth.getNextValue();
        const float mx   = mixSmooth.getNextValue();
        const float thr  = threshSmooth.getNextValue();
        const float bs   = biasSmooth.getNextValue();
        const float act  = activeSmooth.getNextValue();

        const float dryL = left[i];
        const float dryR = right ? right[i] : dryL;

        const float xL = dryL * inG;
        const float xR = dryR * inG;

        float compL = 0.0f, compR = 0.0f;
        float sampleGrDb = 0.0f;

        if (! msOn)
        {
            // Classic Stereo Linked Feedback Vari-Mu
            const float scL = std::abs (scHpfA.process (fbA));
            const float scR = right ? std::abs (scHpfB.process (fbB)) : scL;
            const float det = std::max (scL, scR);

            envA = (det > envA) ? (attCoeff * envA + (1.0f - attCoeff) * det)
                                : (relCoeff * envA + (1.0f - relCoeff) * det);
            envB = envA;

            sampleGrDb = computeVariMuGr (envA, thr, bs);
            const float gain = juce::Decibels::decibelsToGain (sampleGrDb);

            fbA = xL * gain;
            fbB = xR * gain;
            compL = fbA;
            compR = fbB;
        }
        else
        {
            // Mid/Side (Lat/Vert) independent Vari-Mu compression
            constexpr float invSqrt2 = 0.70710678f;
            const float midIn  = (xL + xR) * invSqrt2;
            const float sideIn = (xL - xR) * invSqrt2;

            const float scM = std::abs (scHpfA.process (fbA));
            const float scS = std::abs (scHpfB.process (fbB));

            envA = (scM > envA) ? (attCoeff * envA + (1.0f - attCoeff) * scM)
                                : (relCoeff * envA + (1.0f - relCoeff) * scM);
            envB = (scS > envB) ? (attCoeff * envB + (1.0f - attCoeff) * scS)
                                : (relCoeff * envB + (1.0f - relCoeff) * scS);

            const float grM = computeVariMuGr (envA, thr, bs);
            const float grS = computeVariMuGr (envB, thr, bs);
            sampleGrDb = std::min (grM, grS);

            fbA = midIn  * juce::Decibels::decibelsToGain (grM);
            fbB = sideIn * juce::Decibels::decibelsToGain (grS);

            compL = (fbA + fbB) * invSqrt2;
            compR = (fbA - fbB) * invSqrt2;
        }

        if (! bypassed && sampleGrDb < blockMinGrDb)
            blockMinGrDb = sampleGrDb;

        // Tube saturation + Transformer Air shelf
        const float wetL = airShelfL.process (tubeStage (compL, wrm, mp, dcL));
        const float wetR = right ? airShelfR.process (tubeStage (compR, wrm, mp, dcR)) : wetL;

        // Parallel blend & output stage
        const float procL = (dryL * (1.0f - mx) + wetL * mx) * outG;
        const float procR = (dryR * (1.0f - mx) + wetR * mx) * outG;

        // Smooth click-free bypass crossfade
        left[i] = dryL * (1.0f - act) + procL * act;
        if (right)
            right[i] = dryR * (1.0f - act) + procR * act;
    }

    currentGrDb.store (bypassed ? 0.0f : blockMinGrDb, std::memory_order_relaxed);
}

bool VariMu670AudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* VariMu670AudioProcessor::createEditor()
{
    return new VariMu670AudioProcessorEditor (*this);
}

void VariMu670AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VariMu670AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VariMu670AudioProcessor();
}
