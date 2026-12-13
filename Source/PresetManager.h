#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct FactoryPreset
{
    juce::String category;
    juce::String name;
    int   model;     // 0=JB-White, 1=Solaris Mu, 2=Vintage 176, 3=Brit 436
    bool  limitMode; // false=Compress, true=Limit
    bool  msMode;    // false=Stereo Link, true=Mid/Side (Lat/Vert)
    float input;
    float thresh;
    float bias;      // DC Bias / Knee (%)
    float scHpf;
    float attack;
    float release;
    float warmth;
    float air;       // Transformer Air (dB)
    float mix;
    float output;
};

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state)
        : apvts (state)
    {
        initFactoryPresets();
        getPresetDirectory().createDirectory();
    }

    static juce::File getPresetDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("Joaquin Bonilla")
            .getChildFile ("VariMu")
            .getChildFile ("Presets");
    }

    const std::vector<FactoryPreset>& getFactoryPresets() const noexcept { return factoryPresets; }

    juce::StringArray getCategories() const
    {
        return { "Voces", "Pianos y Teclados", "Percusion", "Mix Bus y Master" };
    }

    juce::Array<juce::File> getUserPresetFiles() const
    {
        juce::Array<juce::File> files;
        getPresetDirectory().findChildFiles (files, juce::File::findFiles, false, "*.xml");
        files.sort();
        return files;
    }

    void applyFactoryPreset (int index)
    {
        if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
            return;

        const auto& p = factoryPresets[static_cast<size_t> (index)];
        setParam ("model",   static_cast<float> (p.model));
        setParam ("limit",   p.limitMode ? 1.0f : 0.0f);
        setParam ("ms_mode", p.msMode    ? 1.0f : 0.0f);
        setParam ("input",   p.input);
        setParam ("thresh",  p.thresh);
        setParam ("bias",    p.bias);
        setParam ("sc_hpf",  p.scHpf);
        setParam ("attack",  p.attack);
        setParam ("release", p.release);
        setParam ("warmth",  p.warmth);
        setParam ("air",     p.air);
        setParam ("mix",     p.mix);
        setParam ("output",  p.output);
        setParam ("bypass",  0.0f);

        currentPresetName = p.category + " / " + p.name;
    }

    bool saveUserPreset (const juce::String& presetName)
    {
        const auto cleanName = juce::File::createLegalFileName (presetName.trim());
        if (cleanName.isEmpty())
            return false;

        auto dir = getPresetDirectory();
        dir.createDirectory();
        auto file = dir.getChildFile (cleanName + ".xml");

        auto state = apvts.copyState();
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        if (xml != nullptr && xml->writeTo (file))
        {
            currentPresetName = "Usuario / " + cleanName;
            return true;
        }
        return false;
    }

    bool loadUserPreset (const juce::File& file)
    {
        if (! file.existsAsFile())
            return false;

        std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
        if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = "Usuario / " + file.getFileNameWithoutExtension();
            return true;
        }
        return false;
    }

    juce::String getCurrentPresetName() const { return currentPresetName; }

private:
    void setParam (const juce::String& id, float realValue)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (realValue));
    }

    void initFactoryPresets()
    {
        //                                          mod  lim    ms     in    thr    bias  hpf   att   rel    wrm   air   mix    out
        // --- VOCES ---
        factoryPresets.push_back ({ "Voces", "Voz Principal Calida",   0, false, false, 3.0f, -16.0f, 45.0f, 95.0f,  10.0f, 180.0f, 38.0f, 1.8f, 100.0f, 1.5f });
        factoryPresets.push_back ({ "Voces", "Voz Lider Al Frente",    2, true,  false, 5.0f, -18.0f, 65.0f, 110.0f,  6.0f, 140.0f, 52.0f, 2.5f, 100.0f, 2.0f });
        factoryPresets.push_back ({ "Voces", "Coros Suaves y Pegados", 1, false, true,  2.5f, -15.0f, 35.0f, 120.0f, 14.0f, 240.0f, 28.0f, 1.2f, 100.0f, 1.0f });

        // --- PIANOS Y TECLADOS ---
        factoryPresets.push_back ({ "Pianos y Teclados", "Piano Tumbao / Montuno", 2, false, false, 3.5f, -15.0f, 55.0f, 100.0f, 18.0f, 160.0f, 40.0f, 2.0f,  85.0f, 1.0f });
        factoryPresets.push_back ({ "Pianos y Teclados", "Piano Balada Cremoso",   0, false, false, 2.0f, -14.0f, 30.0f,  60.0f, 24.0f, 320.0f, 32.0f, 1.0f, 100.0f, 0.8f });
        factoryPresets.push_back ({ "Pianos y Teclados", "Metales y Sintetizador", 1, false, true,  3.0f, -16.0f, 50.0f,  90.0f, 12.0f, 220.0f, 35.0f, 1.5f,  90.0f, 1.2f });

        // --- PERCUSION ---
        factoryPresets.push_back ({ "Percusion", "Congas Con Golpe",       2, false, false, 4.5f, -17.0f, 60.0f,  85.0f, 22.0f, 150.0f, 48.0f, 1.5f,  80.0f, 1.5f });
        factoryPresets.push_back ({ "Percusion", "Timbal Con Filo y Brillo",3, true,  false, 5.0f, -18.0f, 70.0f, 140.0f, 15.0f, 120.0f, 55.0f, 3.0f,  75.0f, 1.5f });
        factoryPresets.push_back ({ "Percusion", "Bongo y Campana",        0, false, false, 3.0f, -16.0f, 50.0f, 130.0f, 12.0f, 130.0f, 36.0f, 2.2f,  85.0f, 1.0f });
        factoryPresets.push_back ({ "Percusion", "Bus Percusion Paralelo", 3, true,  false, 8.0f, -24.0f, 80.0f,  95.0f,  8.0f, 190.0f, 65.0f, 1.8f,  45.0f, 1.5f });

        // --- MIX BUS Y MASTER ---
        factoryPresets.push_back ({ "Mix Bus y Master", "Pegamento Mix Bus",       1, false, false, 1.5f, -12.0f, 35.0f,  90.0f, 25.0f, 260.0f, 24.0f, 1.0f, 100.0f, 1.0f });
        factoryPresets.push_back ({ "Mix Bus y Master", "Mastering Aire y Tubo",   1, false, true,  1.0f, -11.0f, 25.0f,  80.0f, 30.0f, 300.0f, 20.0f, 1.8f, 100.0f, 0.8f });
        factoryPresets.push_back ({ "Mix Bus y Master", "Bajo Redondo y Firme",    0, true,  false, 4.0f, -18.0f, 60.0f,  40.0f, 16.0f, 180.0f, 45.0f, 0.0f, 100.0f, 1.8f });
    }

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<FactoryPreset> factoryPresets;
    juce::String currentPresetName { "Joaquin Bonilla / Inicial" };
};
