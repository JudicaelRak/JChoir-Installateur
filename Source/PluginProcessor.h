// JChoir - par J'Cael Rk
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Edition.h"
#include "TrialManager.h"
#include "DSP/ChoirEngine.h"
#include "DSP/KeyDetect.h"
#include "DSP/StereoImager.h"

// les 7 parties du choeur (meme ordre que dans le moteur)
constexpr const char* kLayerIds[7] = { "unison", "oct_down", "fifth_down", "third_down", "third_up", "fifth_up", "oct_up" };
inline juce::String layerVolId (int i) { return juce::String (kLayerIds[i]) + "_vol"; }
inline juce::String layerPanId (int i) { return juce::String (kLayerIds[i]) + "_pan"; }
inline juce::String layerSoloId (int i) { return juce::String (kLayerIds[i]) + "_solo"; }

class JChoirAudioProcessor : public juce::AudioProcessor
{
public:
    JChoirAudioProcessor();
    ~JChoirAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "JChoir"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static int presetCount();
    void applyPreset (int index);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // reglages d'interface (langue, taille, infobulles) : memorises avec le projet ET pour les prochaines instances
    int  uiLanguage = 0;      // 0 English, 1 Français, 2 Malagasy
    static constexpr int kDefaultUiScale = 75;   // taille standard de l'interface (en %) : changez cette valeur pour un autre defaut
    int  uiScale = kDefaultUiScale;              // pourcentage
    bool uiTooltips = true;
    void saveUiSettings() const;

    // edition : Normale = sans limitation ; Demo = essai de 14 jours (compilation avec -DJCHOIR_EDITION=Demo)
    bool isDemo() const         { return JCHOIR_DEMO != 0; }
    bool trialExpired() const   { return JCHOIR_DEMO != 0 && trial.expired(); }
    int  trialDaysLeft() const  { return trial.daysLeft(); }
    void refreshTrial()         { if (JCHOIR_DEMO != 0) trial.refresh(); }

    // outils pour l'interface
    bool detectKey (int& key, int& minor, float& confidence);   // regle Key et Scale d'apres ce qui a ete chante
    void rerollSeed();                                          // nouveau tirage de chanteurs

    juce::AudioProcessorValueTreeState apvts;
    // donnees d'animation lues par l'interface (jamais ecrites par elle)
    static constexpr int kScope = 256;
    std::atomic<float> detectedMidi { -1.0f };   // accordeur
    std::atomic<float> outLevel { 0.0f };        // vumetre de sortie
    std::atomic<float> inLevel { 0.0f };         // vumetre d'entree (voix d'origine)
    std::array<std::atomic<float>, 7> layerLevel {}, layerMidi {};     // niveau et note de chaque partie du choeur
    std::array<std::atomic<float>, kScope> scopeL {}, scopeR {};       // derniers echantillons de sortie (vectorscope)
    std::atomic<int> scopeWrite { 0 };

private:
    static constexpr int kBlock = 512;

    struct SimpleDelay
    {
        void prepare (int d) { len = juce::jmax (1, d); buf.assign ((size_t) len, 0.0f); pos = 0; }
        float process (float in) { const float out = buf[(size_t) pos]; buf[(size_t) pos] = in; if (++pos >= len) pos = 0; return out; }
        std::vector<float> buf; int len = 1, pos = 0;
    };
    struct ToneState { int vowel = -1, type = -1; float vowelAmt = -1.0f, bright = -100.0f, lo = -1.0f; };

    struct TrialTick : public juce::Timer                       // relit l'etat de l'essai toutes les 30 s (fil principal)
    {
        explicit TrialTick (JChoirAudioProcessor& o) : owner (o) {}
        void timerCallback() override { owner.refreshTrial(); }
        JChoirAudioProcessor& owner;
    };

    void updateParameters();
    void loadUiSettings();
    static juce::File settingsFile();

    TrialManager trial;
    TrialTick trialTick { *this };
    jchoir::ChoirEngine engine;
    jchoir::Biquad vowelL[3], vowelR[3], shelfL, shelfR, hpL, hpR;
    SimpleDelay dryL, dryR;
    jchoir::StereoImager imager;
    juce::Reverb reverb;
    juce::SmoothedValue<float> origSm, gainSm;
    ToneState tone;
    double sr = 44100.0;

    std::array<float, kBlock> mono {}, wetL {}, wetR {}, outL {}, outR {};
    int scopeCounter = 0, scopePos = 0;

    std::atomic<float> *pKey = nullptr, *pScale = nullptr, *pVoiceType = nullptr, *pStyle = nullptr, *pVoices = nullptr,
                       *pSpread = nullptr, *pDetune = nullptr, *pHumanize = nullptr, *pVibrato = nullptr, *pFollow = nullptr,
                       *pTune = nullptr, *pGate = nullptr, *pAir = nullptr, *pConsonants = nullptr, *pVowel = nullptr,
                       *pVowelAmt = nullptr, *pBright = nullptr, *pLoCut = nullptr, *pSize = nullptr, *pReverb = nullptr,
                       *pOrigVol = nullptr, *pGain = nullptr, *pTimbre = nullptr, *pTimbreAmt = nullptr, *pFormant = nullptr,
                       *pWidth = nullptr, *pRotation = nullptr, *pBassMono = nullptr, *pTarget = nullptr, *pLimiter = nullptr, *pSeed = nullptr;
    std::atomic<float> *pLayerOn[7] = {}, *pLayerVol[7] = {}, *pLayerPan[7] = {}, *pLayerSolo[7] = {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JChoirAudioProcessor)
};
