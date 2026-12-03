// =============================================================================
//  JChoir KeyGenTool
//
//  Petite application graphique (JUCE) pour gerer les licences hors ligne :
//    - Signer une licence pour le Machine ID d'un client
//    - Verifier une cle de licence
//    - Générer une nouvelle paire de cles RSA
//
//  La cle publique par defaut correspond a la paire de test fournie dans
//  tools/test_private_key.txt. Remplacez-la par votre propre paire avant la vente.
// =============================================================================
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_cryptography/juce_cryptography.h>
#include <cstring>
#include <memory>

namespace
{
constexpr const char* kPluginName = "JChoir";
constexpr const char* kAppVersion = "1.2.0";

constexpr const char* kDefaultPublicKey =
    "10001,"
    "cec4e86b5c3ee181500b932dfb972b1faa30dcbd5d18a0d9715657b969f6ad2b"
    "451dd494ab0ae4aa787a42f7351a48863e129c6aa3eea0cfef728e4da1a8d55f"
    "f13e515b77f43b9af9d2d227b92293dfddde65e58742e703b749260900e435ac7"
    "a0129615e844fe0411c84e36cd53fca3540a4bd71a59212e384fcba6cad70d9";

//==============================================================================
namespace KGColours
{
    const juce::Colour bg       { 0xff131418 };
    const juce::Colour panel    { 0xff1b1e25 };
    const juce::Colour panelAlt { 0xff232732 };
    const juce::Colour border   { 0xff2e3240 };
    const juce::Colour text     { 0xffe9ebf1 };
    const juce::Colour dim      { 0xff9aa1b2 };
    const juce::Colour accent   { 0xfff0b04a };
    const juce::Colour ok       { 0xff56d18a };
    const juce::Colour error    { 0xffff6b6b };
}

//==============================================================================
juce::String currentMachineID()
{
    auto deviceID = juce::SystemStats::getUniqueDeviceID();

    if (deviceID.isEmpty())
        deviceID = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getLogonName();

    const auto hash = juce::SHA256 (deviceID.toRawUTF8(), (size_t) deviceID.getNumBytesAsUTF8())
                          .toHexString()
                          .toUpperCase();

    return hash.substring (0, 16);
}

juce::String normaliseHex (const juce::String& raw)
{
    juce::String clean;

    for (const auto c : raw)
    {
        if (juce::CharacterFunctions::getHexDigitValue (c) >= 0)
            clean << c;
        else if (! juce::CharacterFunctions::isWhitespace (c) && c != '-' && c != ':')
            return {};
    }

    return clean.toUpperCase();
}

juce::String signLicense (const juce::String& machineID, const juce::String& privateKeyText)
{
    const juce::RSAKey privateKey (privateKeyText.trim());

    if (! privateKey.isValid())
        return {};

    const auto data = juce::String (kPluginName) + "|" + machineID.trim().toUpperCase();
    const juce::MemoryBlock message (data.toRawUTF8(), (size_t) data.getNumBytesAsUTF8());

    juce::BigInteger value;
    value.loadFromMemoryBlock (message);

    if (! privateKey.applyToValue (value))
        return {};

    return value.toString (16).toUpperCase();
}

bool verifyLicense (const juce::String& machineID,
                    const juce::String& licenseKey,
                    const juce::String& publicKeyText)
{
    const auto cleanKey = normaliseHex (licenseKey);
    const juce::RSAKey publicKey (publicKeyText.trim());

    if (cleanKey.isEmpty() || ! publicKey.isValid())
        return false;

    juce::BigInteger signature;
    signature.parseString (cleanKey, 16);

    if (signature.isZero() || signature.isNegative() || ! publicKey.applyToValue (signature))
        return false;

    const auto data = juce::String (kPluginName) + "|" + machineID.trim().toUpperCase();
    const juce::MemoryBlock expected (data.toRawUTF8(), (size_t) data.getNumBytesAsUTF8());
    const auto actual = signature.toMemoryBlock();

    return actual.getSize() == expected.getSize()
           && std::memcmp (actual.getData(), expected.getData(), actual.getSize()) == 0;
}

//==============================================================================
void initCaption (juce::Label& label, const juce::String& text)
{
    label.setText (text, juce::dontSendNotification);
    label.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, KGColours::dim);
    label.setJustificationType (juce::Justification::centredLeft);
}

void initEditor (juce::TextEditor& editor, bool multiLine, bool monospaced = false)
{
    editor.setMultiLine (multiLine);
    editor.setReturnKeyStartsNewLine (multiLine);
    editor.setScrollbarsShown (multiLine);
    editor.setFont (monospaced
                        ? juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                                         13.0f, juce::Font::plain))
                        : juce::Font (juce::FontOptions (14.0f)));
    editor.setColour (juce::TextEditor::backgroundColourId, KGColours::bg);
    editor.setColour (juce::TextEditor::textColourId, KGColours::text);
    editor.setColour (juce::TextEditor::outlineColourId, KGColours::border);
    editor.setColour (juce::TextEditor::focusedOutlineColourId, KGColours::accent);
    editor.setColour (juce::TextEditor::highlightColourId, KGColours::accent.withAlpha (0.28f));
    editor.setColour (juce::CaretComponent::caretColourId, KGColours::accent);
    editor.setIndents (8, 6);
}

void initPrimaryButton (juce::TextButton& button)
{
    button.setColour (juce::TextButton::buttonColourId, KGColours::accent);
    button.setColour (juce::TextButton::textColourOffId, KGColours::bg);
}

void saveTextAsync (std::unique_ptr<juce::FileChooser>& chooser,
                    const juce::String& title,
                    const juce::String& suggestedName,
                    const juce::String& text)
{
    chooser = std::make_unique<juce::FileChooser> (
        title,
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile (suggestedName),
        "*.txt");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                            | juce::FileBrowserComponent::canSelectFiles
                            | juce::FileBrowserComponent::warnAboutOverwriting,
                          [text] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();

                              if (file.getFullPathName().isNotEmpty())
                                  file.replaceWithText (text);
                          });
}

//==============================================================================
class KeyGenLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KeyGenLookAndFeel()
    {
        setColourScheme (getDarkColourScheme());

        setColour (juce::ResizableWindow::backgroundColourId, KGColours::bg);
        setColour (juce::DocumentWindow::textColourId, KGColours::text);

        setColour (juce::TextButton::buttonColourId, KGColours::panelAlt);
        setColour (juce::TextButton::buttonOnColourId, KGColours::accent);
        setColour (juce::TextButton::textColourOffId, KGColours::text);
        setColour (juce::TextButton::textColourOnId, KGColours::bg);

        setColour (juce::Label::textColourId, KGColours::text);
        setColour (juce::TextEditor::highlightColourId, KGColours::accent.withAlpha (0.28f));
        setColour (juce::TextEditor::highlightedTextColourId, KGColours::bg);

        setColour (juce::ScrollBar::thumbColourId, KGColours::border.brighter (0.35f));
        setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);

        setColour (juce::TabbedComponent::backgroundColourId, KGColours::bg);
        setColour (juce::TabbedComponent::outlineColourId, KGColours::border);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jmin (15.0f, (float) buttonHeight * 0.45f),
                                              juce::Font::bold));
    }

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;

        if (shouldDrawButtonAsDown)
            base = base.darker (0.18f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter (0.12f);

        g.setColour (base);
        g.fillRoundedRectangle (bounds, 7.0f);

        g.setColour (base.brighter (0.28f).withAlpha (0.75f));
        g.drawRoundedRectangle (bounds, 7.0f, 1.0f);
    }
};

//==============================================================================
class TabPage : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (10.0f);
        g.setColour (KGColours::panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (KGColours::border);
        g.drawRoundedRectangle (r, 10.0f, 1.0f);
    }
};

//==============================================================================
class SignTab : public TabPage
{
public:
    SignTab()
    {
        initCaption (machineLabel, "MACHINE ID DU CLIENT");
        initEditor (machineEditor, false);
        machineEditor.setTextToShowWhenEmpty ("Collez le Machine ID affiché dans le plugin",
                                              KGColours::dim.withAlpha (0.7f));

        initCaption (privateLabel, "CLÉ PRIVÉE (NE JAMAIS PARTAGER)");
        initEditor (privateEditor, true, true);
        privateEditor.setTextToShowWhenEmpty ("Collez votre clé privée RSA",
                                              KGColours::dim.withAlpha (0.7f));

        initCaption (resultLabel, "CLÉ DE LICENCE GÉNÉRÉE");
        initEditor (resultEditor, true, true);
        resultEditor.setReadOnly (true);

        signButton.setButtonText ("Signer la licence");
        initPrimaryButton (signButton);
        signButton.onClick = [this] { doSign(); };

        copyButton.setButtonText ("Copier");
        copyButton.onClick = [this]
        {
            if (resultEditor.getText().trim().isEmpty())
            {
                setFeedback ("Aucune clé à copier.", false);
                return;
            }

            juce::SystemClipboard::copyTextToClipboard (resultEditor.getText());
            setFeedback ("Clé copiée dans le presse-papiers.", true);
        };

        saveButton.setButtonText ("Enregistrer...");
        saveButton.onClick = [this] { saveResult(); };

        initCaption (hintLabel, "La clé privée ne quitte jamais cet ordinateur.");
        initCaption (feedbackLabel, "Renseignez le Machine ID du client, puis votre clé privée.");
        feedbackLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
        feedbackLabel.setColour (juce::Label::textColourId, KGColours::dim);

        addAndMakeVisible (machineLabel);
        addAndMakeVisible (machineEditor);
        addAndMakeVisible (privateLabel);
        addAndMakeVisible (privateEditor);
        addAndMakeVisible (signButton);
        addAndMakeVisible (resultLabel);
        addAndMakeVisible (resultEditor);
        addAndMakeVisible (copyButton);
        addAndMakeVisible (saveButton);
        addAndMakeVisible (hintLabel);
        addAndMakeVisible (feedbackLabel);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (26, 22);

        machineLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        machineEditor.setBounds (area.removeFromTop (32));

        area.removeFromTop (16);
        privateLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        privateEditor.setBounds (area.removeFromTop (96));

        area.removeFromTop (16);
        signButton.setBounds (area.removeFromTop (38).removeFromLeft (190));

        area.removeFromTop (18);
        resultLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        resultEditor.setBounds (area.removeFromTop (84));

        area.removeFromTop (10);
        auto actions = area.removeFromTop (32);
        copyButton.setBounds (actions.removeFromLeft (120));
        actions.removeFromLeft (10);
        saveButton.setBounds (actions.removeFromLeft (150));

        area.removeFromTop (14);
        hintLabel.setBounds (area.removeFromTop (18));
        feedbackLabel.setBounds (area.removeFromTop (18));
    }

private:
    void setFeedback (const juce::String& message, bool success)
    {
        feedbackLabel.setText (message, juce::dontSendNotification);
        feedbackLabel.setColour (juce::Label::textColourId,
                                 success ? KGColours::ok : KGColours::error);
    }

    void doSign()
    {
        const auto machine = machineEditor.getText().trim().toUpperCase();

        if (machine.isEmpty())
        {
            setFeedback ("Entrez le Machine ID du client.", false);
            return;
        }

        const auto key = signLicense (machine, privateEditor.getText());

        if (key.isEmpty())
        {
            resultEditor.clear();
            setFeedback ("Clé privée invalide ou signature impossible.", false);
            return;
        }

        resultEditor.setText (key, false);
        setFeedback ("Licence créée. Envoyez la clé au client.", true);
    }

    void saveResult()
    {
        if (resultEditor.getText().trim().isEmpty())
        {
            setFeedback ("Aucune clé à enregistrer.", false);
            return;
        }

        auto machine = machineEditor.getText().trim().toUpperCase();

        if (machine.isEmpty())
            machine = "client";

        saveTextAsync (fileChooser,
                       "Enregistrer la licence",
                       "JChoir-Licence-" + machine + ".txt",
                       resultEditor.getText());
    }

    juce::Label machineLabel, privateLabel, resultLabel, hintLabel, feedbackLabel;
    juce::TextEditor machineEditor, privateEditor, resultEditor;
    juce::TextButton signButton, copyButton, saveButton;
    std::unique_ptr<juce::FileChooser> fileChooser;
};

//==============================================================================
class VerifyTab : public TabPage
{
public:
    VerifyTab()
    {
        initCaption (machineLabel, "MACHINE ID DU CLIENT");
        initEditor (machineEditor, false);
        machineEditor.setTextToShowWhenEmpty ("Collez le Machine ID affiché dans le plugin",
                                              KGColours::dim.withAlpha (0.7f));

        initCaption (licenseLabel, "CLÉ DE LICENCE À VÉRIFIER");
        initEditor (licenseEditor, true, true);
        licenseEditor.setTextToShowWhenEmpty ("Collez la clé d'activation",
                                              KGColours::dim.withAlpha (0.7f));

        initCaption (publicLabel, "CLÉ PUBLIQUE (CELLE DU PLUGIN)");
        initEditor (publicEditor, true, true);
        publicEditor.setText (kDefaultPublicKey, false);

        verifyButton.setButtonText ("Vérifier la licence");
        initPrimaryButton (verifyButton);
        verifyButton.onClick = [this] { doVerify(); };

        initCaption (resultTitle, "EN ATTENTE DE VÉRIFICATION");
        resultTitle.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
        resultTitle.setColour (juce::Label::textColourId, KGColours::dim);

        initCaption (detailLabel, "La vérification se fait entièrement hors ligne.");
        detailLabel.setFont (juce::Font (juce::FontOptions (12.5f)));
        detailLabel.setColour (juce::Label::textColourId, KGColours::dim);

        addAndMakeVisible (machineLabel);
        addAndMakeVisible (machineEditor);
        addAndMakeVisible (licenseLabel);
        addAndMakeVisible (licenseEditor);
        addAndMakeVisible (publicLabel);
        addAndMakeVisible (publicEditor);
        addAndMakeVisible (verifyButton);
        addAndMakeVisible (resultTitle);
        addAndMakeVisible (detailLabel);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (26, 22);

        machineLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        machineEditor.setBounds (area.removeFromTop (32));

        area.removeFromTop (14);
        licenseLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        licenseEditor.setBounds (area.removeFromTop (76));

        area.removeFromTop (14);
        publicLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        publicEditor.setBounds (area.removeFromTop (76));

        area.removeFromTop (16);
        verifyButton.setBounds (area.removeFromTop (38).removeFromLeft (200));

        area.removeFromTop (18);
        resultTitle.setBounds (area.removeFromTop (30));
        area.removeFromTop (6);
        detailLabel.setBounds (area.removeFromTop (20));
    }

private:
    void doVerify()
    {
        const auto machine = machineEditor.getText().trim().toUpperCase();
        const auto licenseKey = licenseEditor.getText().trim();
        auto publicKey = publicEditor.getText().trim();

        if (machine.isEmpty())
        {
            showResult (false, "Machine ID manquant.");
            return;
        }

        if (licenseKey.isEmpty())
        {
            showResult (false, "Clé de licence manquante.");
            return;
        }

        if (publicKey.isEmpty())
            publicKey = kDefaultPublicKey;

        const bool valid = verifyLicense (machine, licenseKey, publicKey);

        showResult (valid,
                    valid ? "Cette clé correspond bien à ce Machine ID."
                          : "Clé incorrecte, incomplète, ou Machine ID différent.");
    }

    void showResult (bool valid, const juce::String& detail)
    {
        resultTitle.setText (valid ? "LICENCE VALIDE" : "LICENCE INVALIDE",
                             juce::dontSendNotification);
        resultTitle.setColour (juce::Label::textColourId,
                               valid ? KGColours::ok : KGColours::error);
        detailLabel.setText (detail, juce::dontSendNotification);
        detailLabel.setColour (juce::Label::textColourId, KGColours::dim);
    }

    juce::Label machineLabel, licenseLabel, publicLabel, resultTitle, detailLabel;
    juce::TextEditor machineEditor, licenseEditor, publicEditor;
    juce::TextButton verifyButton;
};

//==============================================================================
class GenerateTab : public TabPage
{
public:
    GenerateTab()
    {
        initCaption (introLabel,
                     "Génère une paire RSA 1024 bits. Gardez la clé privée secrète.");
        introLabel.setFont (juce::Font (juce::FontOptions (12.5f)));
        introLabel.setColour (juce::Label::textColourId, KGColours::dim);

        generateButton.setButtonText ("Générer une nouvelle paire");
        initPrimaryButton (generateButton);
        generateButton.onClick = [this] { doGenerate(); };

        initCaption (publicLabel, "CLÉ PUBLIQUE (À METTRE DANS Source/LicenseManager.cpp)");
        initEditor (publicEditor, true, true);
        publicEditor.setReadOnly (true);

        copyPublicButton.setButtonText ("Copier");
        copyPublicButton.onClick = [this]
        {
            copyToClipboard (publicEditor.getText(), "Clé publique copiée.");
        };

        initCaption (privateLabel, "CLÉ PRIVÉE (À GARDER SECRÈTE, NE JAMAIS LIVRER)");
        initEditor (privateEditor, true, true);
        privateEditor.setReadOnly (true);

        copyPrivateButton.setButtonText ("Copier");
        copyPrivateButton.onClick = [this]
        {
            copyToClipboard (privateEditor.getText(), "Clé privée copiée.");
        };

        savePrivateButton.setButtonText ("Enregistrer...");
        savePrivateButton.onClick = [this] { savePrivate(); };

        initCaption (feedbackLabel, "Attention : remplacez la clé publique du plugin et recompilez-le.");
        feedbackLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
        feedbackLabel.setColour (juce::Label::textColourId, KGColours::dim);

        addAndMakeVisible (introLabel);
        addAndMakeVisible (generateButton);
        addAndMakeVisible (publicLabel);
        addAndMakeVisible (publicEditor);
        addAndMakeVisible (copyPublicButton);
        addAndMakeVisible (privateLabel);
        addAndMakeVisible (privateEditor);
        addAndMakeVisible (copyPrivateButton);
        addAndMakeVisible (savePrivateButton);
        addAndMakeVisible (feedbackLabel);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (26, 22);

        introLabel.setBounds (area.removeFromTop (18));
        area.removeFromTop (10);
        generateButton.setBounds (area.removeFromTop (38).removeFromLeft (230));

        area.removeFromTop (16);
        publicLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        publicEditor.setBounds (area.removeFromTop (74));

        area.removeFromTop (8);
        copyPublicButton.setBounds (area.removeFromTop (30).removeFromLeft (120));

        area.removeFromTop (14);
        privateLabel.setBounds (area.removeFromTop (16));
        area.removeFromTop (6);
        privateEditor.setBounds (area.removeFromTop (74));

        area.removeFromTop (8);
        auto actions = area.removeFromTop (30);
        copyPrivateButton.setBounds (actions.removeFromLeft (120));
        actions.removeFromLeft (10);
        savePrivateButton.setBounds (actions.removeFromLeft (150));

        area.removeFromTop (14);
        feedbackLabel.setBounds (area.removeFromTop (18));
    }

private:
    void copyToClipboard (const juce::String& text, const juce::String& message)
    {
        if (text.trim().isEmpty())
        {
            setFeedback ("Rien à copier pour le moment.", false);
            return;
        }

        juce::SystemClipboard::copyTextToClipboard (text);
        setFeedback (message, true);
    }

    void setFeedback (const juce::String& message, bool success)
    {
        feedbackLabel.setText (message, juce::dontSendNotification);
        feedbackLabel.setColour (juce::Label::textColourId,
                                 success ? KGColours::ok : KGColours::error);
    }

    void doGenerate()
    {
        juce::RSAKey publicKey, privateKey;
        juce::RSAKey::createKeyPair (publicKey, privateKey, 1024);

        publicEditor.setText (publicKey.toString(), false);
        privateEditor.setText (privateKey.toString(), false);
        setFeedback ("Paire générée. Mettez à jour la clé publique du plugin.", true);
    }

    void savePrivate()
    {
        if (privateEditor.getText().trim().isEmpty())
        {
            setFeedback ("Générez d'abord une paire de clés.", false);
            return;
        }

        saveTextAsync (fileChooser,
                       "Enregistrer la clé privée",
                       "JChoir-PrivateKey.txt",
                       privateEditor.getText());
    }

    juce::Label introLabel, publicLabel, privateLabel, feedbackLabel;
    juce::TextEditor publicEditor, privateEditor;
    juce::TextButton generateButton, copyPublicButton, copyPrivateButton, savePrivateButton;
    std::unique_ptr<juce::FileChooser> fileChooser;
};

//==============================================================================
class MainComponent : public juce::Component
{
public:
    MainComponent()
    {
        title.setText ("JChoir", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
        title.setColour (juce::Label::textColourId, KGColours::text);
        title.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (title);

        subtitle.setText ("Générateur de clés de licence — 100 % hors ligne",
                          juce::dontSendNotification);
        subtitle.setFont (juce::Font (juce::FontOptions (13.0f)));
        subtitle.setColour (juce::Label::textColourId, KGColours::dim);
        subtitle.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (subtitle);

        version.setText (juce::String ("v") + kAppVersion, juce::dontSendNotification);
        version.setFont (juce::Font (juce::FontOptions (12.0f)));
        version.setColour (juce::Label::textColourId, KGColours::dim);
        version.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (version);

        initCaption (machineCaption, "MACHINE ID DE CET ORDINATEUR");
        addAndMakeVisible (machineCaption);

        initEditor (machineEditor, false, true);
        machineEditor.setReadOnly (true);
        machineEditor.setText (currentMachineID(), false);
        addAndMakeVisible (machineEditor);

        copyMachineButton.setButtonText ("Copier");
        copyMachineButton.onClick = [this]
        {
            juce::SystemClipboard::copyTextToClipboard (machineEditor.getText());
            copyMachineButton.setButtonText ("Copie !");

            juce::Component::SafePointer<juce::TextButton> safe (&copyMachineButton);
            juce::Timer::callAfterDelay (1500, [safe]
            {
                if (safe != nullptr)
                    safe->setButtonText ("Copier");
            });
        };
        addAndMakeVisible (copyMachineButton);

        tabbed.setTabBarDepth (38);
        tabbed.setOutline (0);
        tabbed.setColour (juce::TabbedComponent::backgroundColourId, KGColours::bg);
        tabbed.addTab ("Signer une licence", KGColours::bg, &signTab, false);
        tabbed.addTab ("Vérifier", KGColours::bg, &verifyTab, false);
        tabbed.addTab ("Générer une paire", KGColours::bg, &generateTab, false);
        addAndMakeVisible (tabbed);

        setSize (820, 760);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (KGColours::bg);

        auto header = getLocalBounds().removeFromTop (96);

        juce::ColourGradient gradient (KGColours::panelAlt, 0.0f, 0.0f,
                                       KGColours::bg, 0.0f, (float) header.getBottom(),
                                       false);
        g.setGradientFill (gradient);
        g.fillRect (header);

        g.setColour (KGColours::accent);
        g.fillRect (0, header.getBottom() - 2, getWidth(), 2);

        auto logo = juce::Rectangle<float> (24.0f, 21.0f, 54.0f, 54.0f);
        g.setColour (KGColours::accent);
        g.fillRoundedRectangle (logo, 13.0f);
        g.setColour (KGColours::bg);
        g.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
        g.drawText ("J", logo, juce::Justification::centred, false);

        auto machineRow = juce::Rectangle<int> (0, 96, getWidth(), 78);
        g.setColour (KGColours::panel);
        g.fillRect (machineRow);
        g.setColour (KGColours::border);
        g.fillRect (machineRow.getX(), machineRow.getBottom() - 1, machineRow.getWidth(), 1);
    }

    void resized() override
    {
        auto area = getLocalBounds();

        auto header = area.removeFromTop (96);
        title.setBounds (94, 18, 300, 32);
        subtitle.setBounds (95, 50, 460, 20);
        version.setBounds (header.getWidth() - 120, 22, 96, 18);

        auto machineRow = area.removeFromTop (78).reduced (24, 10);
        machineCaption.setBounds (machineRow.removeFromTop (16));
        machineRow.removeFromTop (6);
        copyMachineButton.setBounds (machineRow.removeFromRight (100));
        machineRow.removeFromRight (10);
        machineEditor.setBounds (machineRow.removeFromTop (30));

        tabbed.setBounds (area);
    }

private:
    SignTab signTab;
    VerifyTab verifyTab;
    GenerateTab generateTab;

    juce::Label title, subtitle, version, machineCaption;
    juce::TextEditor machineEditor;
    juce::TextButton copyMachineButton;
    juce::TabbedComponent tabbed { juce::TabbedButtonBar::TabsAtTop };
};

//==============================================================================
class MainWindow : public juce::DocumentWindow
{
public:
    explicit MainWindow (const juce::String& name)
        : DocumentWindow (name, KGColours::bg, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new MainComponent(), true);
        setResizable (true, false);
        setResizeLimits (780, 740, 1300, 1200);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

//==============================================================================
class KeyGenApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "JChoir KeyGenTool"; }
    const juce::String getApplicationVersion() override { return kAppVersion; }
    bool moreThanOneInstanceAllowed() override          { return true; }

    void initialise (const juce::String&) override
    {
        lookAndFeel = std::make_unique<KeyGenLookAndFeel>();
        juce::LookAndFeel::setDefaultLookAndFeel (lookAndFeel.get());

        mainWindow = std::make_unique<MainWindow> ("JChoir — Générateur de licences");
    }

    void shutdown() override
    {
        mainWindow.reset();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
        lookAndFeel.reset();
    }

    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<KeyGenLookAndFeel> lookAndFeel;
    std::unique_ptr<MainWindow> mainWindow;
};
} // namespace

START_JUCE_APPLICATION (KeyGenApplication)
