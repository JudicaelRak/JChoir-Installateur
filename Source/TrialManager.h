// JChoir - lecture / ecriture des fichiers de l'essai (edition Demo). Jamais appele depuis le fil audio.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Trial.h"

class TrialManager
{
public:
    // lit les enregistrements, calcule l'etat de l'essai puis les reecrit
    void refresh()
    {
        const auto files = recordFiles();
        std::vector<jchoir::TrialRecord> recs;
        bool existed = false;
        for (const auto& f : files)
            if (f.existsAsFile())
            {
                existed = true;
                recs.push_back (jchoir::parseRecord (f.loadFileAsString().trim().toStdString()));
            }

        const auto now = (std::int64_t) (juce::Time::currentTimeMillis() / 1000);
        const auto st = jchoir::evaluateTrial (recs, existed, now);
        if (! st.tampered)
        {
            const juce::String text (jchoir::formatRecord (st.first, st.last).c_str());
            for (const auto& f : files)
            {
                f.getParentDirectory().createDirectory();
                f.replaceWithText (text);
            }
        }
        daysLeftValue.store (st.daysLeft);
        expiredValue.store (st.expired);
    }

    int  daysLeft() const { return daysLeftValue.load(); }
    bool expired() const  { return expiredValue.load(); }

private:
    static std::array<juce::File, 2> recordFiles()
    {
        auto user = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
        auto common = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory);
       #if JUCE_MAC
        user = user.getChildFile ("Application Support");
        common = common.getChildFile ("Application Support");
       #endif
        return { user.getChildFile ("JChoir").getChildFile ("trial.dat"), common.getChildFile ("JChoir").getChildFile ("license-cache.dat") };
    }

    std::atomic<int> daysLeftValue { jchoir::kTrialDays };
    std::atomic<bool> expiredValue { false };
};
