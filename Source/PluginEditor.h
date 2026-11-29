// JChoir - par J'Cael Rk
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UI/JChoirLookAndFeel.h"
#include "UI/Strings.h"
#include "UI/Widgets.h"

class JChoirAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JChoirAudioProcessorEditor (JChoirAudioProcessor&);
    ~JChoirAudioProcessorEditor() override;

    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    // toute l'interface est dessinee dans une zone de taille fixe, agrandie/reduite d'un bloc (redimensionnement fiable)
    struct Canvas : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    struct Knob  { juce::Slider slider; juce::Label label; std::unique_ptr<SliderAtt> att; };
    struct Combo { juce::ComboBox box; juce::Label caption; std::unique_ptr<ComboAtt> att; };
    struct Strip { juce::Label name; juce::ToggleButton on, solo; juce::Slider fader, pan; jchoir::ui::StripMeter meter;
                   std::unique_ptr<ButtonAtt> onAtt, soloAtt; std::unique_ptr<SliderAtt> volAtt, panAtt; };

    jchoir::ui::Lang lang() const { return (jchoir::ui::Lang) juce::jlimit (0, 2, proc.uiLanguage); }
    juce::String t (jchoir::ui::Str s) const { return jchoir::ui::tr (s, lang()); }

    void timerCallback() override;
    void paintContent (juce::Graphics&);
    void layoutContent();
    void setupKnob (Knob&, const char* paramId, bool bipolar = false);
    void setupCombo (Combo&, const char* paramId);
    void setupStrip (int index);
    void setDefaultFor (juce::Slider&, const juce::String& paramId);
    void fillCombo (Combo&, const juce::StringArray& items);
    void refreshTexts();
    void updateTrialButton();
    void showSettingsMenu();
    void applyScale (int percent);
    void layoutKnobs (juce::Rectangle<int> panel, std::initializer_list<Knob*> knobs);
    void placeKnob (Knob&, int x, int y, int w, int h);

    JChoirAudioProcessor& proc;
    jchoir::ui::LookAndFeel look;           // doit etre detruit apres les composants
    juce::TooltipWindow tooltipWindow { this, 450 };
    Canvas canvas;                          // declare avant les composants qu'il contient

    Combo keyBox, scaleBox, voiceTypeBox, styleBox, vowelBox;
    juce::ComboBox presetBox;
    juce::TextButton settingsButton, detectButton, rerollButton, trialButton;
    int shownDays = -2;
    bool shownExpired = false;
    juce::ToggleButton limiterButton;
    std::unique_ptr<ButtonAtt> limiterAtt;
    juce::Label keyInfo, applyToLabel;
    std::unique_ptr<jchoir::ui::Segmented> timbreSwitch, targetSwitch;
    Strip strips[8];                        // 0 = voix d'origine, 1..7 = les 7 parties du choeur
    Knob voices, spread, detune, humanize, vibrato, follow, tune, gate,
         air, consonants, vowelAmt, bright, loCut, size, reverb, output,
         timbreAmt, formant, width, rotation, bassMono;

    jchoir::ui::NoteDisplay noteDisplay;
    jchoir::ui::LevelMeter meter, outMeter;
    jchoir::ui::ChoirRoll roll;
    jchoir::ui::Vectorscope scope;
    juce::Rectangle<int> harmonyPanel, rollPanel, timbrePanel, mixerPanel, imagerPanel, choirPanel, tonePanel, outputPanel;
    float glow = 0.0f;
    int pendingScale = 0, scaleSaveCountdown = 0;   // taille choisie par l'utilisateur, enregistree quand elle reste stable
    bool initialising = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JChoirAudioProcessorEditor)
};
