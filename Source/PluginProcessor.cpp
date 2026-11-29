// JChoir - par J'Cael Rk
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using FloatAttr = juce::AudioParameterFloatAttributes;

FloatAttr percentAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
}
FloatAttr dbAttr (int decimals)
{
    return FloatAttr()
        .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals) + " dB"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
}
FloatAttr faderAttr()      // -60 dB = silence complet
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return v <= -59.9f ? juce::String ("-inf") : juce::String (v, 1) + " dB"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.containsIgnoreCase ("inf") ? -60.0f : t.getFloatValue(); });
}
FloatAttr panAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int)
        {
            const int p = juce::roundToInt (std::abs (v) * 100.0f);
            return p == 0 ? juce::String ("C") : (v < 0 ? "L" : "R") + juce::String (p);
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            const auto s = t.trim().toUpperCase();
            if (s.startsWithChar ('C')) return 0.0f;
            const float v = s.substring (1).getFloatValue() / 100.0f;
            return s.startsWithChar ('L') ? -v : v;
        });
}
FloatAttr signedPercentAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { const int p = juce::roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + juce::String (p) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
}
FloatAttr widthAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
}
FloatAttr degreesAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { const int d = juce::roundToInt (v); return (d > 0 ? "+" : "") + juce::String (d) + " deg"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
}
FloatAttr bassMonoAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return v < 20.0f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " Hz"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.containsIgnoreCase ("off") ? 0.0f : t.getFloatValue(); });
}
FloatAttr centsAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " ct"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
}
FloatAttr hzAttr()
{
    return FloatAttr()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " Hz"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
}

// limiteur doux : transparent jusqu'a -1 dBFS, arrondi ensuite (evite l'ecretage dur)
inline float softLimit (float x)
{
    constexpr float T = 0.89f;
    const float a = std::abs (x);
    if (a <= T) return x;
    const float y = T + (1.0f - T) * std::tanh ((a - T) / (1.0f - T));
    return x < 0.0f ? -y : y;
}

inline float faderToGain (float db) { return db <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (db); }

struct VowelFormants { float f[3]; float q[3]; float gainDb[3]; };
const VowelFormants kVowels[5] = {
    { { 730.0f, 1090.0f, 2440.0f }, { 5.0f, 6.0f, 7.0f }, { 9.0f, 6.0f, 3.0f } },   // Ah
    { { 570.0f,  840.0f, 2410.0f }, { 5.0f, 6.0f, 7.0f }, { 9.0f, 6.0f, 3.0f } },   // Oh
    { { 300.0f,  870.0f, 2240.0f }, { 5.0f, 6.0f, 7.0f }, { 9.0f, 6.0f, 3.0f } },   // Oo
    { { 530.0f, 1840.0f, 2480.0f }, { 5.0f, 6.0f, 7.0f }, { 9.0f, 6.0f, 3.0f } },   // Eh
    { { 270.0f, 2290.0f, 3010.0f }, { 5.0f, 6.0f, 7.0f }, { 9.0f, 6.0f, 3.0f } }    // Ee
};

// valeurs par defaut des 7 parties : volume (dB) et panoramique
constexpr float kDefVol[7] = { -6.0f, -5.0f, -5.0f, -4.0f, -4.0f, -5.0f, -6.0f };
constexpr float kDefPan[7] = { 0.0f, 0.0f, -0.45f, -0.35f, 0.35f, 0.45f, 0.0f };

struct PresetValue { const char* id; float value; };
struct Preset { std::vector<PresetValue> values; };

const std::vector<Preset>& presets()
{
    // ordre = Str::Preset0 ... Preset7 (voir UI/Strings.h)
    static const std::vector<Preset> list {
        { {} },                                                                                   // Init
        { { { "voices", 4 }, { "third_up", 1 }, { "fifth_up", 1 }, { "third_down", 1 }, { "oct_down", 1 },
            { "spread", 0.85f }, { "detune", 10 }, { "humanize", 0.6f }, { "vibrato", 0.55f }, { "choir_type", 0 },
            { "vowel", 0 }, { "vowel_amt", 0.5f }, { "reverb", 0.35f }, { "reverb_size", 0.75f }, { "brightness", 2 } } },   // Gospel Stack
        { { { "voices", 3 }, { "third_up", 1 }, { "oct_up", 1 }, { "spread", 0.8f }, { "detune", 12 }, { "humanize", 0.7f },
            { "vibrato", 0.35f }, { "choir_type", 1 }, { "vowel", 4 }, { "vowel_amt", 0.35f }, { "brightness", 5 },
            { "reverb", 0.3f }, { "reverb_size", 0.6f } } },                                      // Kids Choir
        { { { "voices", 4 }, { "fifth_up", 1 }, { "fifth_down", 1 }, { "oct_down", 1 }, { "spread", 0.9f }, { "detune", 7 },
            { "humanize", 0.3f }, { "vibrato", 0.3f }, { "choir_type", 2 }, { "vowel", 1 }, { "vowel_amt", 0.5f },
            { "reverb", 0.2f }, { "reverb_size", 0.5f }, { "brightness", 3 } } },                 // Shout Section
        { { { "voices", 4 }, { "third_up", 1 }, { "fifth_up", 1 }, { "oct_up", 1 }, { "spread", 1.0f }, { "detune", 12 },
            { "humanize", 0.8f }, { "vibrato", 0.6f }, { "vowel", 2 }, { "vowel_amt", 0.6f }, { "reverb", 0.6f },
            { "reverb_size", 0.9f }, { "lo_cut", 120 } } },                                       // Angel Pad
        { { { "voices", 2 }, { "detune", 6 }, { "humanize", 0.3f }, { "vibrato", 0.3f }, { "tune", 0.4f }, { "reverb", 0.1f } } },   // Tight Double
        { { { "voices", 1 }, { "tune", 1.0f }, { "humanize", 0.0f }, { "vibrato", 0.0f }, { "detune", 0 }, { "follow", 0.0f }, { "reverb", 0.12f } } },  // Tuned Lead
        { { { "voices", 4 }, { "third_up", 1 }, { "fifth_up", 1 }, { "oct_down", 1 }, { "spread", 0.9f }, { "detune", 9 },
            { "humanize", 0.7f }, { "vibrato", 0.6f }, { "choir_type", 0 }, { "vowel", 2 }, { "vowel_amt", 0.4f },
            { "reverb", 0.55f }, { "reverb_size", 0.9f }, { "brightness", 1 }, { "timbre", 3 } } },                // Church Choir
        { { { "voices", 4 }, { "third_up", 1 }, { "fifth_up", 1 }, { "third_down", 1 }, { "oct_down", 1 }, { "spread", 0.9f },
            { "detune", 9 }, { "humanize", 0.7f }, { "vibrato", 0.55f }, { "timbre", 3 }, { "vowel_amt", 0.3f },
            { "reverb", 0.4f }, { "reverb_size", 0.8f } } },                                      // Mixed Choir
        { { { "voices", 1 }, { "timbre", 1 }, { "humanize", 0.1f }, { "vibrato", 0.15f }, { "follow", 1.0f }, { "detune", 0 },
            { "air", 0.1f }, { "reverb", 0.0f }, { "unison_vol", 0 } } }                          // Voice Changer
    };
    return list;
}
} // namespace

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout JChoirAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout] (const juce::String& id, const char* name, NormalisableRange<float> range, float def, FloatAttr attrs)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def, attrs));
    };
    auto lin = [] (float lo, float hi, float skew = 1.0f) { return NormalisableRange<float> (lo, hi, 0.0f, skew); };
    auto faderRange = [] { NormalisableRange<float> r (-60.0f, 6.0f, 0.0f); r.setSkewForCentre (-18.0f); return r; };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
                StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", StringArray { "Major", "Minor" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "voice_type", 1 }, "Voice Type",
                StringArray { "Auto", "Soprano", "Alto", "Tenor", "Bass" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "choir_type", 1 }, "Style", StringArray { "Warm", "Bright", "Power" }, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "timbre", 1 }, "Timbre", StringArray { "Off", "Female", "Male", "Mixed" }, 0));
    addFloat ("timbre_amt", "Timbre Amount", lin (0.0f, 1.0f), 1.0f, percentAttr());
    addFloat ("formant", "Formant", lin (-1.0f, 1.0f), 0.0f, signedPercentAttr());
    addFloat ("width", "Stereo Width", lin (0.0f, 2.0f), 1.0f, widthAttr());
    addFloat ("rotation", "Stereo Rotation", lin (-45.0f, 45.0f), 0.0f, degreesAttr());
    addFloat ("bass_mono", "Bass Mono", lin (0.0f, 300.0f), 0.0f, bassMonoAttr());
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "imager_target", 1 }, "Imager Target", StringArray { "Choir", "All" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "limiter", 1 }, "Safe Limiter", true));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "seed", 1 }, "Singers Seed", 1, 9999, 1));

    addFloat ("orig_vol", "Original Volume", faderRange(), 0.0f, faderAttr());

    const char* layerNames[7] = { "Unison", "Octave Down", "Fifth Down", "Third Down", "Third Up", "Fifth Up", "Octave Up" };
    for (int i = 0; i < 7; ++i)
    {
        const juce::String n (layerNames[i]);
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { kLayerIds[i], 1 }, n, i == 0));
        addFloat (layerVolId (i), (n + " Volume").toRawUTF8(), faderRange(), kDefVol[i], faderAttr());
        addFloat (layerPanId (i), (n + " Pan").toRawUTF8(), lin (-1.0f, 1.0f), kDefPan[i], panAttr());
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { layerSoloId (i), 1 }, n + " Solo", false));
    }

    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "voices", 1 }, "Voices", 1, 4, 3));
    addFloat ("spread",   "Spread",   lin (0.0f, 1.0f),   0.7f, percentAttr());
    addFloat ("detune",   "Detune",   lin (0.0f, 30.0f),  8.0f, centsAttr());
    addFloat ("humanize", "Humanize", lin (0.0f, 1.0f),   0.5f, percentAttr());
    addFloat ("vibrato",  "Vibrato",  lin (0.0f, 1.0f),   0.5f, percentAttr());
    addFloat ("follow",   "Follow",   lin (0.0f, 1.0f),   0.3f, percentAttr());
    addFloat ("tune",     "Tune",     lin (0.0f, 1.0f),   0.0f, percentAttr());
    addFloat ("gate",     "Gate",     lin (-80.0f, -20.0f), -50.0f, dbAttr (0));
    addFloat ("air",      "Air",      lin (0.0f, 1.0f),   0.15f, percentAttr());
    addFloat ("consonants", "Consonants", lin (0.0f, 1.0f), 0.6f, percentAttr());

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "vowel", 1 }, "Vowel", StringArray { "Ah", "Oh", "Oo", "Eh", "Ee" }, 0));
    addFloat ("vowel_amt",   "Vowel Amount", lin (0.0f, 1.0f),     0.4f,   percentAttr());
    addFloat ("brightness",  "Brightness",   lin (-6.0f, 9.0f),    2.0f,   dbAttr (1));
    addFloat ("lo_cut",      "Lo-Cut",       lin (20.0f, 400.0f, 0.4f), 80.0f, hzAttr());
    addFloat ("reverb_size", "Size",         lin (0.0f, 1.0f),     0.6f,   percentAttr());
    addFloat ("reverb",      "Reverb",       lin (0.0f, 1.0f),     0.25f,  percentAttr());
    addFloat ("gain",        "Output",       lin (-24.0f, 12.0f),  0.0f,   dbAttr (1));
    return layout;
}

JChoirAudioProcessor::JChoirAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "JCHOIR_STATE", createLayout())
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pKey = get ("key"); pScale = get ("scale"); pVoiceType = get ("voice_type"); pStyle = get ("choir_type"); pVoices = get ("voices");
    pSpread = get ("spread"); pDetune = get ("detune"); pHumanize = get ("humanize"); pVibrato = get ("vibrato"); pFollow = get ("follow");
    pTune = get ("tune"); pGate = get ("gate"); pAir = get ("air"); pConsonants = get ("consonants"); pVowel = get ("vowel");
    pVowelAmt = get ("vowel_amt"); pBright = get ("brightness"); pLoCut = get ("lo_cut"); pSize = get ("reverb_size");
    pReverb = get ("reverb"); pOrigVol = get ("orig_vol"); pGain = get ("gain");
    pTimbre = get ("timbre"); pTimbreAmt = get ("timbre_amt"); pFormant = get ("formant"); pWidth = get ("width"); pRotation = get ("rotation");
    pBassMono = get ("bass_mono"); pTarget = get ("imager_target"); pLimiter = get ("limiter"); pSeed = get ("seed");
    for (int i = 0; i < 7; ++i) { pLayerOn[i] = get (kLayerIds[i]); pLayerVol[i] = get (layerVolId (i)); pLayerPan[i] = get (layerPanId (i)); pLayerSolo[i] = get (layerSoloId (i)); }
    loadUiSettings();
   #if JCHOIR_DEMO
    refreshTrial();
    trialTick.startTimer (30000);
   #endif
}

//==============================================================================
juce::File JChoirAudioProcessor::settingsFile()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("JChoir").getChildFile ("settings.xml");
}

void JChoirAudioProcessor::loadUiSettings()
{
    const auto f = settingsFile();
    if (! f.existsAsFile()) return;
    if (auto xml = juce::parseXML (f))
    {
        uiLanguage = juce::jlimit (0, 2, xml->getIntAttribute ("language", 0));
        uiScale = juce::jlimit (50, 200, xml->getIntAttribute ("size", kDefaultUiScale));    // "size" : nouvelle cle, les anciennes valeurs "scale" sont ignorees
        uiTooltips = xml->getBoolAttribute ("tooltips", true);
    }
}

void JChoirAudioProcessor::saveUiSettings() const
{
    const auto f = settingsFile();
    f.getParentDirectory().createDirectory();
    juce::XmlElement xml ("JChoirSettings");
    xml.setAttribute ("language", uiLanguage);
    xml.setAttribute ("size", uiScale);
    xml.setAttribute ("tooltips", uiTooltips);
    xml.writeTo (f);
}

//==============================================================================
bool JChoirAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out == layouts.getMainInputChannelSet();
}

void JChoirAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    jchoir::ChoirEngine::Params p;
    engine.setParams (p);
    engine.prepare (sr);
    const int latency = engine.getLatencySamples();
    setLatencySamples (latency);   // la voix d'origine est retardee de la meme valeur pour rester alignee
    dryL.prepare (latency);
    dryR.prepare (latency);

    for (auto& f : vowelL) f.reset();
    for (auto& f : vowelR) f.reset();
    shelfL.reset(); shelfR.reset(); hpL.reset(); hpR.reset();

    imager.prepare (sr);
    reverb.setSampleRate (sr);
    reverb.reset();

    origSm.reset (sr, 0.03);
    gainSm.reset (sr, 0.03);
    origSm.setCurrentAndTargetValue (faderToGain (pOrigVol->load()));
    gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pGain->load()));

    tone = ToneState {};   // force le recalcul des filtres
    detectedMidi.store (-1.0f);
    outLevel.store (0.0f);
}

void JChoirAudioProcessor::updateParameters()
{
    jchoir::ChoirEngine::Params p;
    p.key = (int) pKey->load();
    p.scale = (int) pScale->load();
    p.voiceType = juce::jlimit (0, 4, (int) pVoiceType->load());
    p.style = juce::jlimit (0, 2, (int) pStyle->load());
    p.voices = juce::jlimit (1, 4, juce::roundToInt (pVoices->load()));
    bool anySolo = false;
    for (int i = 0; i < 7; ++i) anySolo = anySolo || pLayerSolo[i]->load() > 0.5f;
    for (int i = 0; i < 7; ++i)
    {
        p.layer[(size_t) i].on = pLayerOn[i]->load() > 0.5f && (! anySolo || pLayerSolo[i]->load() > 0.5f);
        p.layer[(size_t) i].gain = faderToGain (pLayerVol[i]->load());
        p.layer[(size_t) i].pan = pLayerPan[i]->load();
    }
    p.spread = pSpread->load();
    p.detuneCents = pDetune->load();
    p.humanize = pHumanize->load();
    p.vibrato = pVibrato->load();
    p.follow = pFollow->load();
    p.tune = pTune->load();
    p.gateDb = pGate->load();
    p.air = pAir->load();
    p.consonants = pConsonants->load();
    p.timbre = juce::jlimit (0, 3, (int) pTimbre->load());
    p.timbreAmount = pTimbreAmt->load();
    p.formantShift = pFormant->load();
    p.seed = (uint32_t) juce::jlimit (1, 9999, juce::roundToInt (pSeed->load()));
    engine.setParams (p);
    imager.setParams (pWidth->load(), pRotation->load(), pBassMono->load());

    // --- couleur du choeur ---
    const int vowel = juce::jlimit (0, 4, (int) pVowel->load());
    const float amt = pVowelAmt->load(), bright = pBright->load(), lo = pLoCut->load();
    const int type = p.style;
    static constexpr float formantScale[3] = { 0.94f, 1.12f, 1.0f };

    if (vowel != tone.vowel || amt != tone.vowelAmt || type != tone.type)
    {
        const auto& v = kVowels[vowel];
        for (int i = 0; i < 3; ++i)
        {
            const double f = (double) v.f[i] * (double) formantScale[type];
            vowelL[i].setPeaking (sr, f, v.q[i], (double) v.gainDb[i] * (double) amt);
            vowelR[i].setPeaking (sr, f, v.q[i], (double) v.gainDb[i] * (double) amt);
        }
        tone.vowel = vowel; tone.vowelAmt = amt; tone.type = type;
    }
    if (bright != tone.bright) { shelfL.setHighShelf (sr, 5500.0, bright); shelfR.setHighShelf (sr, 5500.0, bright); tone.bright = bright; }
    if (lo != tone.lo)         { hpL.setHighPass (sr, lo, 0.707); hpR.setHighPass (sr, lo, 0.707); tone.lo = lo; }

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.65f * pSize->load();
    rp.damping = 0.45f;
    rp.wetLevel = 0.4f * pReverb->load();
    rp.dryLevel = 1.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    origSm.setTargetValue (faderToGain (pOrigVol->load()));
    gainSm.setTargetValue (juce::Decibels::decibelsToGain (pGain->load()));
}

void JChoirAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int total = buffer.getNumSamples();
    if (numCh < 1 || total < 1) return;

    updateParameters();
    const bool stereo = numCh > 1;
    const bool imagerOnChoir = pTarget->load() < 0.5f;
    const bool limiterOn = pLimiter->load() > 0.5f;
    const bool muteChoir = trialExpired();                   // edition Demo apres 14 jours : le choeur est coupe, la voix d'origine continue de passer
    float peak = 0.0f, inPeak = 0.0f;

    for (int start = 0; start < total; start += kBlock)
    {
        const int n = juce::jmin (kBlock, total - start);
        float* l = buffer.getWritePointer (0) + start;
        float* r = stereo ? buffer.getWritePointer (1) + start : nullptr;

        for (int i = 0; i < n; ++i)
        {
            mono[(size_t) i] = r != nullptr ? 0.5f * (l[i] + r[i]) : l[i];
            inPeak = juce::jmax (inPeak, std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f);
        }

        engine.process (mono.data(), wetL.data(), wetR.data(), n);

        for (int i = 0; i < n; ++i)
        {
            float a = wetL[(size_t) i], b = wetR[(size_t) i];
            for (int k = 0; k < 3; ++k) { a = vowelL[k].process (a); b = vowelR[k].process (b); }
            a = hpL.process (shelfL.process (a));
            b = hpR.process (shelfR.process (b));
            wetL[(size_t) i] = a; wetR[(size_t) i] = b;
        }

        reverb.processStereo (wetL.data(), wetR.data(), n);
        if (muteChoir) { std::fill_n (wetL.data(), n, 0.0f); std::fill_n (wetR.data(), n, 0.0f); }
        if (stereo && imagerOnChoir) imager.process (wetL.data(), wetR.data(), n);          // l'imageur ne traite que le choeur

        for (int i = 0; i < n; ++i)                                                            // voix d'origine (retardee, alignee) + choeur
        {
            const float orig = origSm.getNextValue();
            const float dl = dryL.process (l[i]);
            const float dr = r != nullptr ? dryR.process (r[i]) : dl;
            outL[(size_t) i] = dl * orig + wetL[(size_t) i];
            outR[(size_t) i] = dr * orig + wetR[(size_t) i];
        }
        if (stereo && ! imagerOnChoir) imager.process (outL.data(), outR.data(), n);        // l'imageur traite tout

        for (int i = 0; i < n; ++i)
        {
            const float g = gainSm.getNextValue();
            float oL = outL[(size_t) i] * g, oR = outR[(size_t) i] * g;
            if (limiterOn) { oL = softLimit (oL); oR = softLimit (oR); }
            if (r != nullptr) { l[i] = oL; r[i] = oR; }
            else              { l[i] = 0.5f * (oL + oR); }
            peak = juce::jmax (peak, std::abs (oL), std::abs (oR));

            if ((++scopeCounter & 3) == 0)                                                     // echantillons pour le vectorscope
            {
                scopeL[(size_t) scopePos].store (oL, std::memory_order_relaxed);
                scopeR[(size_t) scopePos].store (oR, std::memory_order_relaxed);
                if (++scopePos >= kScope) scopePos = 0;
            }
        }
    }

    scopeWrite.store (scopePos, std::memory_order_relaxed);
    outLevel.store (juce::jmax (peak, outLevel.load() * 0.85f));
    inLevel.store (juce::jmax (inPeak, inLevel.load() * 0.85f));
    detectedMidi.store (engine.getDetectedMidi());
    for (int i = 0; i < 7; ++i) { layerLevel[(size_t) i].store (engine.getLayerLevel (i), std::memory_order_relaxed); layerMidi[(size_t) i].store (engine.getLayerMidi (i), std::memory_order_relaxed); }
}

bool JChoirAudioProcessor::detectKey (int& key, int& minor, float& confidence)
{
    const auto r = jchoir::detectKey (engine.getKeyHistogram());
    if (r.total < 4.0f) return false;                       // pas assez de chant pour decider
    key = r.key; minor = r.minor; confidence = r.confidence;
    if (auto* k = apvts.getParameter ("key"))   k->setValueNotifyingHost (k->convertTo0to1 ((float) r.key));
    if (auto* sc = apvts.getParameter ("scale")) sc->setValueNotifyingHost (sc->convertTo0to1 ((float) r.minor));
    return true;
}

void JChoirAudioProcessor::rerollSeed()
{
    if (auto* sd = apvts.getParameter ("seed"))
        sd->setValueNotifyingHost (sd->convertTo0to1 ((float) (juce::Random::getSystemRandom().nextInt (9999) + 1)));
}

int JChoirAudioProcessor::presetCount() { return (int) presets().size(); }

void JChoirAudioProcessor::applyPreset (int index)
{
    const auto& list = presets();
    if (index < 0 || index >= (int) list.size()) return;

    // on garde la tonalite, la gamme, le type de voix et les niveaux d'origine / de sortie choisis par l'utilisateur
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            const auto id = rp->paramID;
            if (id == "key" || id == "scale" || id == "voice_type" || id == "gain" || id == "orig_vol" || id == "seed"
                || id == "width" || id == "rotation" || id == "bass_mono" || id == "imager_target" || id == "limiter") continue;
            rp->setValueNotifyingHost (rp->getDefaultValue());
        }

    for (const auto& pv : list[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pv.id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (pv.value));
}

void JChoirAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("ui_language", uiLanguage, nullptr);
    state.setProperty ("ui_size", uiScale, nullptr);
    state.setProperty ("ui_tooltips", uiTooltips, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void JChoirAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            uiLanguage = juce::jlimit (0, 2, (int) apvts.state.getProperty ("ui_language", uiLanguage));
            uiScale = juce::jlimit (50, 200, (int) apvts.state.getProperty ("ui_size", uiScale));
            uiTooltips = (bool) apvts.state.getProperty ("ui_tooltips", uiTooltips);
        }
}

juce::AudioProcessorEditor* JChoirAudioProcessor::createEditor() { return new JChoirAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JChoirAudioProcessor(); }
