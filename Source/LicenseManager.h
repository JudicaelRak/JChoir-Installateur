// JChoir - verification de licence perpetuelle 100 % hors ligne (RSA).
#pragma once
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>

class LicenseManager
{
public:
    LicenseManager();

    // Recharge et revalide la cle enregistree sur la machine.
    void refresh();

    // Verifie la cle pour le Machine ID courant, puis l'enregistre localement.
    bool activate (const juce::String& licenseKey);

    bool isPluginActivated() const noexcept { return activated.load (std::memory_order_acquire); }

    // Identifiant lisible : 16 premiers caracteres du SHA256 de l'ID materiel.
    juce::String getMachineID() const { return machineID; }

    static juce::String normaliseKey (const juce::String& rawKey);

private:
    static juce::String currentMachineID();
    static juce::String signedDataFor (const juce::String& machineID);
    static bool verifyKey (const juce::String& licenseKey, const juce::String& machineID);
    static juce::String loadStoredKey();

    const juce::String machineID;
    std::atomic<bool> activated { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LicenseManager)
};
