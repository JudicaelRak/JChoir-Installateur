// JChoir - gestion de l'essai gratuit de 14 jours, 100 % hors ligne.
// Les informations sont chiffrees avec juce::BlowFish et stockees dans un fichier
// persistant du dossier commun (il survit a la desinstallation du plugin).
#pragma once
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>

class TrialManager
{
public:
    TrialManager() { refresh(); }

    // Relit (ou cree) le fichier d'essai, verifie le Machine ID et l'horloge.
    // Toujours appele depuis le fil principal, jamais depuis le fil audio.
    void refresh();

    bool isValid() const noexcept       { return validValue.load (std::memory_order_acquire); }
    bool expired() const noexcept       { return ! isValid(); }
    bool tampered() const noexcept      { return tamperedValue.load (std::memory_order_acquire); }
    int  daysLeft() const noexcept      { return daysLeftValue.load (std::memory_order_acquire); }

    juce::String getUserName() const
    {
        const juce::ScopedLock sl (lock);
        return userNameValue;
    }

    juce::String getDeviceID() const
    {
        const juce::ScopedLock sl (lock);
        return deviceIDValue;
    }

    static constexpr int kTrialDays = 14;

private:
    struct StoredRecord
    {
        juce::String deviceID, userName;
        juce::int64 first = 0, last = 0;
    };

    static constexpr juce::int64 kDayMs = 24LL * 60LL * 60LL * 1000LL;
    static constexpr juce::int64 kTrialMs = (juce::int64) kTrialDays * kDayMs;
    static constexpr juce::int64 kClockToleranceMs = kDayMs;   // tolerance pour les changements d'heure / fuseau

    static juce::String currentDeviceID();
    static juce::String currentUserName();
    static juce::String keyFor (const juce::String& deviceID);
    static bool readRecord (const juce::File& file, const juce::String& deviceID, StoredRecord& result);
    static bool writeRecord (const StoredRecord& record);

    mutable juce::CriticalSection lock;
    juce::String userNameValue, deviceIDValue;
    std::atomic<bool> validValue { true };
    std::atomic<bool> tamperedValue { false };
    std::atomic<int> daysLeftValue { kTrialDays };
};
