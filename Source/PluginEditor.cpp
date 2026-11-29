// JChoir - par J'Cael Rk
#include "PluginEditor.h"

using namespace jchoir::ui;

namespace
{
constexpr int kBaseW = 1280, kBaseH = 890;
constexpr int kScales[5] = { 75, 100, 125, 150, 175 };

// taille voulue par l'utilisateur ; on ne la reduit que si la fenetre depasserait nettement l'ecran
float fittingScale (int wantedPercent)
{
    float s = juce::jlimit (0.5f, 2.0f, (float) wantedPercent / 100.0f);
    if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto a = d->userArea;
        s = juce::jmin (s, (float) a.getHeight() * 1.05f / (float) kBaseH, (float) a.getWidth() * 1.05f / (float) kBaseW);
    }
    return juce::jlimit (0.5f, 2.0f, s);
}

// plus grande echelle qui tient entierement dans l'ecran principal (menu "Ajuster a l'ecran")
float screenFitScale()
{
    float s = 2.0f;
    if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto a = d->userArea;
        s = juce::jmin (s, (float) a.getHeight() * 0.92f / (float) kBaseH, (float) a.getWidth() * 0.97f / (float) kBaseW);
    }
    return juce::jlimit (0.5f, 2.0f, s);
}

juce::StringArray arr (std::initializer_list<juce::String> l)
{
    juce::StringArray a;
    for (const auto& s : l) a.add (s);
    return a;
}
}

JChoirAudioProcessorEditor::JChoirAudioProcessorEditor (JChoirAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    canvas.onPaint = [this] (juce::Graphics& g) { paintContent (g); };

    setupCombo (keyBox, "key");
    setupCombo (scaleBox, "scale");
    setupCombo (voiceTypeBox, "voice_type");
    setupCombo (styleBox, "choir_type");
    setupCombo (vowelBox, "vowel");

    for (int i = 0; i < 8; ++i) setupStrip (i);

    setupKnob (voices, "voices");      setupKnob (spread, "spread");      setupKnob (detune, "detune");
    setupKnob (humanize, "humanize");  setupKnob (vibrato, "vibrato");    setupKnob (follow, "follow");
    setupKnob (tune, "tune");          setupKnob (gate, "gate");
    setupKnob (air, "air");            setupKnob (consonants, "consonants"); setupKnob (vowelAmt, "vowel_amt");
    setupKnob (bright, "brightness", true);  setupKnob (loCut, "lo_cut");  setupKnob (size, "reverb_size");
    setupKnob (reverb, "reverb");      setupKnob (output, "gain", true);
    setupKnob (timbreAmt, "timbre_amt"); setupKnob (formant, "formant", true);
    setupKnob (width, "width");        setupKnob (rotation, "rotation", true); setupKnob (bassMono, "bass_mono");
    for (auto* k : { &timbreAmt, &formant }) tint (k->slider, col::pink);
    for (auto* k : { &width, &rotation, &bassMono }) tint (k->slider, col::accent2);

    timbreSwitch = std::make_unique<Segmented> (*proc.apvts.getParameter ("timbre"));
    timbreSwitch->setTint (col::pink);
    canvas.addAndMakeVisible (*timbreSwitch);
    targetSwitch = std::make_unique<Segmented> (*proc.apvts.getParameter ("imager_target"));
    targetSwitch->setTint (col::accent2);
    canvas.addAndMakeVisible (*targetSwitch);

    limiterButton.setClickingTogglesState (true);
    tint (limiterButton, col::accent2);
    canvas.addAndMakeVisible (limiterButton);
    limiterAtt = std::make_unique<ButtonAtt> (proc.apvts, "limiter", limiterButton);

    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) proc.applyPreset (idx);
    };
    canvas.addAndMakeVisible (presetBox);
    settingsButton.onClick = [this] { showSettingsMenu(); };
    canvas.addAndMakeVisible (settingsButton);

    if (proc.isDemo())                                                        // edition Demo : bouton "jours restants" + lien d'achat
    {
        trialButton.onClick = [] { juce::URL (JCHOIR_BUY_URL).launchInDefaultBrowser(); };
        canvas.addAndMakeVisible (trialButton);
    }

    tint (detectButton, col::accent2);
    detectButton.onClick = [this]
    {
        using S = jchoir::ui::Str;
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        int key = 0, minor = 0; float conf = 0.0f;
        if (proc.detectKey (key, minor, conf))
            keyInfo.setText (t (S::KeyFound) + " " + names[key] + " " + t (minor ? S::Minor : S::Major) + " (" + juce::String (juce::roundToInt (conf * 100.0f)) + " %)", juce::dontSendNotification);
        else
            keyInfo.setText (t (S::KeyMore), juce::dontSendNotification);
    };
    canvas.addAndMakeVisible (detectButton);
    tint (rerollButton, col::pink);
    rerollButton.onClick = [this] { proc.rerollSeed(); };
    canvas.addAndMakeVisible (rerollButton);

    keyInfo.setFont (font (11.0f));
    keyInfo.setColour (juce::Label::textColourId, col::accent2.withAlpha (0.9f));
    keyInfo.setJustificationType (juce::Justification::topLeft);
    canvas.addAndMakeVisible (keyInfo);
    applyToLabel.setFont (font (10.0f, true));
    canvas.addAndMakeVisible (applyToLabel);

    canvas.addAndMakeVisible (noteDisplay);
    canvas.addAndMakeVisible (meter);
    canvas.addAndMakeVisible (outMeter);
    canvas.addAndMakeVisible (roll);
    canvas.addAndMakeVisible (scope);

    layoutContent();
    refreshTexts();
    keyInfo.setText (t (jchoir::ui::Str::KeyHint), juce::dontSendNotification);

    // fenetre redimensionnable (coin en bas a droite), proportions verrouillees ; la taille memorisee est reduite si elle depasse l'ecran
    setResizable (true, true);
    setResizeLimits (kBaseW / 2, kBaseH / 2, kBaseW * 2, kBaseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) kBaseW / (double) kBaseH);
    const float s = fittingScale (proc.uiScale);
    setSize (juce::roundToInt ((float) kBaseW * s), juce::roundToInt ((float) kBaseH * s));
    initialising = false;

    startTimerHz (30);
}

JChoirAudioProcessorEditor::~JChoirAudioProcessorEditor()
{
    stopTimer();
    if (scaleSaveCountdown > 0 && pendingScale > 0) proc.uiScale = juce::jlimit (50, 200, pendingScale);
    proc.saveUiSettings();
    setLookAndFeel (nullptr);
}

void JChoirAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) kBaseW;
    canvas.setBounds (0, 0, kBaseW, kBaseH);
    canvas.setTransform (juce::AffineTransform::scale (s));

    // on retient la taille choisie par l'utilisateur, mais pas les tailles passageres (ouverture / fermeture de la fenetre par l'hote)
    if (! initialising && isShowing() && getWidth() >= kBaseW / 2 && s <= 2.05f)
    {
        pendingScale = juce::roundToInt (s * 100.0f);
        scaleSaveCountdown = 12;                       // enregistree quand la taille reste stable ~0,4 s
    }
}

void JChoirAudioProcessorEditor::applyScale (int percent)
{
    const float s = percent >= 200 ? screenFitScale() : fittingScale (percent);
    proc.uiScale = juce::roundToInt (s * 100.0f);
    proc.saveUiSettings();
    setSize (juce::roundToInt ((float) kBaseW * s), juce::roundToInt ((float) kBaseH * s));
}

//==============================================================================
void JChoirAudioProcessorEditor::setDefaultFor (juce::Slider& s, const juce::String& paramId)
{
    if (auto* prm = proc.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void JChoirAudioProcessorEditor::setupKnob (Knob& k, const char* paramId, bool bipolar)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    if (bipolar) setBipolar (k.slider);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (font (11.0f, true));
    canvas.addAndMakeVisible (k.slider);
    canvas.addAndMakeVisible (k.label);
    k.att = std::make_unique<SliderAtt> (proc.apvts, paramId, k.slider);
    setDefaultFor (k.slider, paramId);
}

void JChoirAudioProcessorEditor::setupCombo (Combo& c, const char* paramId)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
        c.box.addItemList (choice->choices, 1);
    c.caption.setFont (font (10.0f, true));
    c.caption.setJustificationType (juce::Justification::centredLeft);
    canvas.addAndMakeVisible (c.box);
    canvas.addAndMakeVisible (c.caption);
    c.att = std::make_unique<ComboAtt> (proc.apvts, paramId, c.box);
}

void JChoirAudioProcessorEditor::setupStrip (int i)
{
    auto& s = strips[i];
    const juce::String volId = i == 0 ? juce::String ("orig_vol") : layerVolId (i - 1);
    const auto c = i == 0 ? col::text : layerColour (i - 1);

    s.fader.setSliderStyle (juce::Slider::LinearVertical);
    s.fader.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    tint (s.fader, i == 0 ? col::accent : c);
    canvas.addAndMakeVisible (s.fader);
    s.volAtt = std::make_unique<SliderAtt> (proc.apvts, volId, s.fader);
    setDefaultFor (s.fader, volId);

    s.meter.setTint (i == 0 ? col::accent : c);
    canvas.addAndMakeVisible (s.meter);

    if (i == 0)
    {
        s.name.setJustificationType (juce::Justification::centred);
        s.name.setFont (font (12.0f, true));
        s.name.setColour (juce::Label::textColourId, col::text);
        canvas.addAndMakeVisible (s.name);
        return;
    }

    s.on.setClickingTogglesState (true);
    if (i == 1) s.on.getProperties().set ("fontSize", 9.5f);          // "UNISSON" : texte plus petit pour rester lisible en entier
    tint (s.on, c);
    canvas.addAndMakeVisible (s.on);
    s.onAtt = std::make_unique<ButtonAtt> (proc.apvts, kLayerIds[i - 1], s.on);

    s.solo.setClickingTogglesState (true);
    s.solo.setButtonText ("S");
    tint (s.solo, col::pink);
    canvas.addAndMakeVisible (s.solo);
    s.soloAtt = std::make_unique<ButtonAtt> (proc.apvts, layerSoloId (i - 1), s.solo);

    s.pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.pan.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 14);
    s.pan.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setBipolar (s.pan);
    tint (s.pan, c);
    canvas.addAndMakeVisible (s.pan);
    s.panAtt = std::make_unique<SliderAtt> (proc.apvts, layerPanId (i - 1), s.pan);
    setDefaultFor (s.pan, layerPanId (i - 1));
}

void JChoirAudioProcessorEditor::fillCombo (Combo& c, const juce::StringArray& items)
{
    const int sel = c.box.getSelectedId();
    c.box.clear (juce::dontSendNotification);
    c.box.addItemList (items, 1);
    c.box.setSelectedId (sel, juce::dontSendNotification);
}

//==============================================================================
void JChoirAudioProcessorEditor::refreshTexts()
{
    using S = jchoir::ui::Str;
    const bool tips = proc.uiTooltips;
    auto tip = [&] (juce::SettableTooltipClient& c, S id) { c.setTooltip (tips ? t (id) : juce::String()); };

    settingsButton.setButtonText (t (S::Settings));
    tip (settingsButton, S::TipSettings);
    detectButton.setButtonText (t (S::BtnAutoKey));  tip (detectButton, S::TipAutoKey);
    rerollButton.setButtonText (t (S::BtnReroll));   tip (rerollButton, S::TipReroll);
    limiterButton.setButtonText (t (S::Limiter));    tip (limiterButton, S::TipLimiter);
    applyToLabel.setText (t (S::CapApplyTo), juce::dontSendNotification);
    applyToLabel.setColour (juce::Label::textColourId, col::dim);

    {
        const int sel = presetBox.getSelectedId();
        presetBox.clear (juce::dontSendNotification);
        for (int i = 0; i < JChoirAudioProcessor::presetCount(); ++i)
            presetBox.addItem (t ((S) ((int) S::Preset0 + i)), i + 1);
        presetBox.setSelectedId (sel, juce::dontSendNotification);
        presetBox.setTextWhenNothingSelected (t (S::Presets));
    }
    tip (presetBox, S::TipPreset);
    tip (noteDisplay, S::TipNote);
    tip (meter, S::TipMeter);
    tip (outMeter, S::TipMeter);
    tip (roll, S::TipRoll);
    tip (scope, S::TipScope);

    keyBox.caption.setText (t (S::CapKey), juce::dontSendNotification);
    scaleBox.caption.setText (t (S::CapScale), juce::dontSendNotification);
    voiceTypeBox.caption.setText (t (S::CapVoiceType), juce::dontSendNotification);
    styleBox.caption.setText (t (S::CapStyle), juce::dontSendNotification);
    for (auto* c : { &keyBox, &scaleBox, &voiceTypeBox, &styleBox })
        c->caption.setColour (juce::Label::textColourId, col::dim);

    fillCombo (scaleBox, arr ({ t (S::Major), t (S::Minor) }));
    fillCombo (voiceTypeBox, arr ({ t (S::VtAuto), t (S::VtSoprano), t (S::VtAlto), t (S::VtTenor), t (S::VtBass) }));
    fillCombo (styleBox, arr ({ t (S::StyleWarm), t (S::StyleBright), t (S::StylePower) }));
    tip (keyBox.box, S::TipKey);
    tip (scaleBox.box, S::TipScale);
    tip (voiceTypeBox.box, S::TipVoiceType);
    tip (styleBox.box, S::TipStyle);
    tip (vowelBox.box, S::TipVowel);

    timbreSwitch->setLabels (arr ({ t (S::TimbreOff), t (S::TimbreFemale), t (S::TimbreMale), t (S::TimbreMixed) }));
    targetSwitch->setLabels (arr ({ t (S::TargetChoir), t (S::TargetAll) }));
    tip (*timbreSwitch, S::TipTimbre);
    tip (*targetSwitch, S::TipTarget);

    for (int i = 0; i < 8; ++i)
    {
        auto& s = strips[i];
        const juce::String name = t ((S) ((int) S::StripOriginal + i));
        tip (s.fader, i == 0 ? S::TipOriginal : S::TipVol);
        tip (s.meter, S::TipStripMeter);
        if (i == 0) { s.name.setText (name, juce::dontSendNotification); tip (s.name, S::TipOriginal); continue; }
        s.on.setButtonText (name);
        tip (s.on, S::TipOn);
        tip (s.solo, S::TipSolo);
        tip (s.pan, S::TipPan);
    }

    struct KT { Knob* k; S label, tp; };
    const KT list[] = {
        { &voices, S::KnobVoices, S::TipVoices }, { &spread, S::KnobSpread, S::TipSpread }, { &detune, S::KnobDetune, S::TipDetune },
        { &humanize, S::KnobHumanize, S::TipHumanize }, { &vibrato, S::KnobVibrato, S::TipVibrato }, { &follow, S::KnobFollow, S::TipFollow },
        { &tune, S::KnobTune, S::TipTune }, { &gate, S::KnobGate, S::TipGate }, { &air, S::KnobAir, S::TipAir },
        { &consonants, S::KnobConsonants, S::TipConsonants }, { &vowelAmt, S::KnobVowel, S::TipVowelAmt },
        { &bright, S::KnobBright, S::TipBright }, { &loCut, S::KnobLoCut, S::TipLoCut }, { &size, S::KnobSize, S::TipSize },
        { &reverb, S::KnobReverb, S::TipReverb }, { &output, S::KnobOutput, S::TipOutput },
        { &timbreAmt, S::KnobTimbreAmt, S::TipTimbreAmt }, { &formant, S::KnobFormant, S::TipFormant },
        { &width, S::KnobWidth, S::TipWidth }, { &rotation, S::KnobRotation, S::TipRotation }, { &bassMono, S::KnobBassMono, S::TipBassMono }
    };
    for (const auto& e : list)
    {
        e.k->label.setText (t (e.label), juce::dontSendNotification);
        tip (e.k->slider, e.tp);
        tip (e.k->label, e.tp);
    }
    updateTrialButton();
    canvas.repaint();
}

void JChoirAudioProcessorEditor::updateTrialButton()
{
    if (! proc.isDemo()) return;
    using S = jchoir::ui::Str;
    const int d = proc.trialDaysLeft();
    const bool expired = proc.trialExpired();
    shownDays = d;
    shownExpired = expired;
    trialButton.setButtonText (expired ? t (S::DemoExpired) : (d == 1 ? t (S::DemoLeft1) : t (S::DemoLeft).replace ("{}", juce::String (d))));
    trialButton.setTooltip (proc.uiTooltips ? t (S::TipDemo) : juce::String());
    tint (trialButton, expired ? col::pink : col::accent2);
    trialButton.repaint();
}

void JChoirAudioProcessorEditor::showSettingsMenu()
{
    using S = jchoir::ui::Str;
    juce::PopupMenu langMenu, sizeMenu, menu;
    langMenu.addItem (1, "English", true, proc.uiLanguage == 0);
    langMenu.addItem (2, juce::String::fromUTF8 ("Fran\xc3\xa7" "ais"), true, proc.uiLanguage == 1);
    langMenu.addItem (3, "Malagasy", true, proc.uiLanguage == 2);
    menu.addSubMenu (t (S::MenuLanguage), langMenu);

    for (int i = 0; i < 5; ++i)
        sizeMenu.addItem (10 + i, juce::String (kScales[i]) + " %", true, proc.uiScale == kScales[i]);
    sizeMenu.addSeparator();
    sizeMenu.addItem (20, t (S::MenuFitScreen), true, false);
    menu.addSubMenu (t (S::MenuSize), sizeMenu);

    menu.addSeparator();
    menu.addItem (30, t (S::MenuTips), true, proc.uiTooltips);

    juce::Component::SafePointer<JChoirAudioProcessorEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (settingsButton), [safe] (int result)
    {
        if (safe == nullptr || result == 0) return;
        auto& pr = safe->proc;
        if (result >= 1 && result <= 3)        { pr.uiLanguage = result - 1; safe->refreshTexts(); safe->keyInfo.setText (safe->t (jchoir::ui::Str::KeyHint), juce::dontSendNotification); }
        else if (result >= 10 && result <= 14) safe->applyScale (kScales[result - 10]);
        else if (result == 20)                 safe->applyScale (200);                 // la plus grande taille qui tient dans l'ecran
        else if (result == 30)                 { pr.uiTooltips = ! pr.uiTooltips; safe->refreshTexts(); }
        pr.saveUiSettings();
    });
}

//==============================================================================
void JChoirAudioProcessorEditor::timerCallback()
{
    if (proc.isDemo() && (proc.trialDaysLeft() != shownDays || proc.trialExpired() != shownExpired)) updateTrialButton();

    if (scaleSaveCountdown > 0 && --scaleSaveCountdown == 0 && pendingScale > 0)      // taille stable : on l'enregistre
    {
        proc.uiScale = juce::jlimit (50, 200, pendingScale);
        proc.saveUiSettings();
    }

    const float note = proc.detectedMidi.load();
    noteDisplay.setMidi (note);
    const float out = proc.outLevel.load();
    meter.setLevel (out);
    outMeter.setLevel (out);

    const int key = (int) proc.apvts.getRawParameterValue ("key")->load(), minor = (int) proc.apvts.getRawParameterValue ("scale")->load();
    roll.setScale (key, minor);
    std::array<float, 8> m;
    m[0] = note;
    for (size_t i = 0; i < 7; ++i) m[i + 1] = proc.layerMidi[i].load (std::memory_order_relaxed);
    roll.push (m);

    std::array<float, jchoir::ui::Vectorscope::N> sl, sr;
    for (size_t i = 0; i < sl.size(); ++i) { sl[i] = proc.scopeL[i].load (std::memory_order_relaxed); sr[i] = proc.scopeR[i].load (std::memory_order_relaxed); }
    scope.setData (sl, sr, proc.scopeWrite.load (std::memory_order_relaxed));

    strips[0].meter.setLevel (proc.inLevel.load());
    for (int i = 1; i < 8; ++i)
    {
        strips[i].meter.setLevel (proc.layerLevel[(size_t) i - 1].load (std::memory_order_relaxed));
        const float a = proc.apvts.getRawParameterValue (kLayerIds[i - 1])->load() > 0.5f ? 1.0f : 0.4f;      // une partie coupee est grisee
        if (strips[i].fader.getAlpha() != a) { strips[i].fader.setAlpha (a); strips[i].pan.setAlpha (a); strips[i].meter.setAlpha (a); }
    }
    timbreSwitch->tick();
    targetSwitch->tick();

    glow += 0.15f * (juce::jlimit (0.0f, 1.0f, out * 1.5f) - glow);                   // le logo "respire" avec le son
    canvas.repaint (0, 0, kBaseW, 70);
}

//==============================================================================
void JChoirAudioProcessorEditor::paintContent (juce::Graphics& g)
{
    using S = jchoir::ui::Str;
    g.setGradientFill (juce::ColourGradient (col::bg1, 0.0f, 0.0f, col::bg0, 0.0f, (float) kBaseH, false));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.10f + 0.12f * glow), 150.0f, -10.0f, col::accent.withAlpha (0.0f), 150.0f, 330.0f, true));
    g.fillRect (0, 0, kBaseW, 360);
    g.setGradientFill (juce::ColourGradient (col::accent2.withAlpha (0.05f + 0.06f * glow), (float) kBaseW - 160.0f, (float) kBaseH, col::accent2.withAlpha (0.0f), (float) kBaseW - 160.0f, (float) kBaseH - 330.0f, true));
    g.fillRect (0, kBaseH - 360, kBaseW, 360);

    juce::AttributedString title;
    title.append ("J", font (32.0f, true), col::accent);
    title.append ("Choir", font (32.0f, true), col::text);
    title.draw (g, juce::Rectangle<float> (28.0f, 8.0f, 220.0f, 40.0f));
    g.setColour (col::dim);
    g.setFont (font (12.0f));
    g.drawText (t (S::Subtitle), 30, 42, 300, 16, juce::Justification::centredLeft);

    paintPanel (g, harmonyPanel, t (S::SectionHarmony), col::accent);
    paintPanel (g, rollPanel, t (S::SectionRoll), col::accent2);
    paintPanel (g, timbrePanel, t (S::SectionTimbre), col::pink);
    paintPanel (g, mixerPanel, t (S::SectionMixer), col::accent);
    paintPanel (g, imagerPanel, t (S::SectionImager), col::accent2);
    paintPanel (g, choirPanel, t (S::SectionChoir), col::accent);
    paintPanel (g, tonePanel, t (S::SectionTone), col::accent2);
    paintPanel (g, outputPanel, t (S::SectionOutput), col::accent);

    const int sw = (mixerPanel.getWidth() - 32) / 8;
    for (int i = 0; i < 8; ++i)                                                          // filet de couleur en tete de chaque tranche
    {
        const int x = mixerPanel.getX() + 16 + i * sw;
        const auto c = i == 0 ? col::text : layerColour (i - 1);
        g.setColour (c.withAlpha (0.8f));
        g.fillRoundedRectangle ((float) x + 10.0f, (float) mixerPanel.getY() + 29.0f, (float) sw - 20.0f, 2.0f, 1.0f);
        if (i > 0) { g.setColour (col::stroke.withAlpha (0.6f)); g.drawLine ((float) x, (float) mixerPanel.getY() + 36.0f, (float) x, (float) mixerPanel.getBottom() - 14.0f, 1.0f); }
    }
}

void JChoirAudioProcessorEditor::placeKnob (Knob& k, int x, int y, int w, int h)
{
    k.label.setBounds (x, y, w, 16);
    k.slider.setBounds (x, y + 16, w, h - 16);
}

void JChoirAudioProcessorEditor::layoutKnobs (juce::Rectangle<int> panel, std::initializer_list<Knob*> list)
{
    auto area = panel.reduced (16, 0).withTrimmedTop (34).withTrimmedBottom (6);
    const int w = area.getWidth() / (int) list.size();
    int x = area.getX();
    for (auto* k : list) { placeKnob (*k, x, area.getY(), w, area.getHeight()); x += w; }
}

void JChoirAudioProcessorEditor::layoutContent()
{
    presetBox.setBounds (850, 16, 270, 28);
    settingsButton.setBounds (1132, 16, 128, 28);
    trialButton.setBounds (262, 18, 236, 28);
    meter.setBounds (850, 52, 410, 6);
    noteDisplay.setBounds (520, 6, 220, 52);

    harmonyPanel = { 20, 72, 300, 214 };   rollPanel = { 332, 72, 556, 214 };   timbrePanel = { 900, 72, 360, 214 };
    mixerPanel   = { 20, 298, 840, 284 };  imagerPanel = { 872, 298, 388, 284 };
    choirPanel   = { 20, 594, 1240, 134 };
    tonePanel    = { 20, 740, 840, 134 };  outputPanel = { 872, 740, 388, 134 };

    // --- harmonie
    auto place = [this] (Combo& c, int x, int y)
    {
        c.caption.setBounds (harmonyPanel.getX() + x, harmonyPanel.getY() + y, 128, 14);
        c.box.setBounds (harmonyPanel.getX() + x, harmonyPanel.getY() + y + 14, 128, 28);
    };
    place (keyBox, 16, 32);   place (scaleBox, 156, 32);
    place (voiceTypeBox, 16, 84);  place (styleBox, 156, 84);
    detectButton.setBounds (harmonyPanel.getX() + 16, harmonyPanel.getY() + 142, 128, 28);
    rerollButton.setBounds (harmonyPanel.getX() + 156, harmonyPanel.getY() + 142, 128, 28);
    keyInfo.setBounds (harmonyPanel.getX() + 16, harmonyPanel.getY() + 178, 268, 30);

    roll.setBounds (rollPanel.getX() + 12, rollPanel.getY() + 34, rollPanel.getWidth() - 24, rollPanel.getHeight() - 46);

    // --- timbre
    timbreSwitch->setBounds (timbrePanel.getX() + 16, timbrePanel.getY() + 38, 328, 34);
    placeKnob (timbreAmt, timbrePanel.getX() + 16, timbrePanel.getY() + 86, 150, 120);
    placeKnob (formant, timbrePanel.getX() + 194, timbrePanel.getY() + 86, 150, 120);

    // --- mixeur
    const int sw = (mixerPanel.getWidth() - 32) / 8;
    for (int i = 0; i < 8; ++i)
    {
        auto& s = strips[i];
        const int sx = mixerPanel.getX() + 16 + i * sw, sy = mixerPanel.getY();
        s.name.setBounds (sx, sy + 36, sw, 20);
        s.on.setBounds (sx + 8, sy + 34, 66, 24);
        s.solo.setBounds (sx + 78, sy + 34, 18, 24);
        s.fader.setBounds (sx + 12, sy + 64, 60, 158);
        s.meter.setBounds (sx + 76, sy + 74, 10, 124);
        s.pan.setBounds (sx + 14, sy + 224, 73, 56);
    }

    // --- imageur stereo
    scope.setBounds (imagerPanel.getX() + 16, imagerPanel.getY() + 36, 160, 176);
    placeKnob (width, imagerPanel.getX() + 196, imagerPanel.getY() + 34, 84, 112);
    placeKnob (rotation, imagerPanel.getX() + 288, imagerPanel.getY() + 34, 84, 112);
    placeKnob (bassMono, imagerPanel.getX() + 196, imagerPanel.getY() + 150, 84, 112);
    applyToLabel.setBounds (imagerPanel.getX() + 16, imagerPanel.getY() + 224, 200, 14);
    targetSwitch->setBounds (imagerPanel.getX() + 16, imagerPanel.getY() + 240, 356, 30);

    // --- choeur / son / sortie
    layoutKnobs (choirPanel, { &voices, &spread, &detune, &humanize, &vibrato, &follow, &tune, &gate });
    layoutKnobs (tonePanel,  { &air, &consonants, &vowelAmt, &bright, &loCut, &size, &reverb });
    vowelBox.box.setBounds (tonePanel.getX() + 250, tonePanel.getY() + 6, 90, 24);
    placeKnob (output, outputPanel.getX() + 20, outputPanel.getY() + 34, 130, 94);
    limiterButton.setBounds (outputPanel.getX() + 176, outputPanel.getY() + 44, 196, 28);
    outMeter.setBounds (outputPanel.getX() + 176, outputPanel.getY() + 96, 196, 8);
}
