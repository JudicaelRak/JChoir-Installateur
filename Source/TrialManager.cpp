// JChoir - gestion de l'essai gratuit de 14 jours, 100 % hors ligne.
#include "TrialManager.h"
#include "OfflineStorage.h"

namespace
{
constexpr const char* kTrialFileName = ".vst_env_config.dat";
constexpr const char* kTrialTag = "JChoirTrial";
constexpr juce::int64 kWriteIntervalMs = 60LL * 60LL * 1000LL;   // on n'ecrit pas sur le disque toutes les 30 s
} // namespace

void TrialManager::refresh()
{
    const juce::ScopedLock sl (lock);

    const auto now = juce::Time::getCurrentTime().toMilliseconds();
    const auto deviceID = currentDeviceID();
    const auto userName = currentUserName();
    const auto file = jchoir::offline::existingFile (kTrialFileName);

    StoredRecord record;
    bool valid = false;
    bool tampered = false;
    int days = 0;

    if (! file.existsAsFile())
    {
        // Premier lancement : on enregistre la machine, l'utilisateur et la date.
        record = { deviceID, userName, now, now };
        valid = true;
        days = kTrialDays;
        writeRecord (record);
    }
    else if (! readRecord (file, deviceID, record))
    {
        tampered = true;                    // fichier absent, corrompu ou chiffre pour une autre machine
    }
    else if (record.deviceID != deviceID)
    {
        tampered = true;                    // copie du fichier sur une autre machine
    }
    else if (now + kClockToleranceMs < record.first || now + kClockToleranceMs < record.last)
    {
        tampered = true;                    // horloge systeme reculee
    }
    else
    {
        const auto previousLast = record.last;
        record.last = juce::jmax (record.last, now);
        record.userName = userName;

        const auto elapsed = record.last - record.first;

        if (elapsed >= kTrialMs)
        {
            valid = false;
            days = 0;
        }
        else
        {
            valid = true;
            days = (int) ((kTrialMs - elapsed + kDayMs - 1) / kDayMs);
        }

        // On met a jour la date "vue" au plus une fois par heure pour menager le disque.
        if (record.last - previousLast >= kWriteIntervalMs)
            writeRecord (record);
    }

    userNameValue = userName;
    deviceIDValue = deviceID;
    validValue.store (valid, std::memory_order_release);
    tamperedValue.store (tampered, std::memory_order_release);
    daysLeftValue.store (valid ? days : 0, std::memory_order_release);
}

juce::String TrialManager::currentDeviceID()
{
    auto id = juce::SystemStats::getUniqueDeviceID();

    if (id.isEmpty())
        id = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getLogonName();

    return id;
}

juce::String TrialManager::currentUserName()
{
    auto name = juce::SystemStats::getFullUserName();

    if (name.isEmpty())
        name = juce::SystemStats::getLogonName();

    return name.isEmpty() ? juce::String ("Utilisateur") : name;
}

juce::String TrialManager::keyFor (const juce::String& deviceID)
{
    const auto hash = juce::SHA256 (deviceID.toRawUTF8(), (size_t) deviceID.getNumBytesAsUTF8())
                          .toHexString();
    return "JChoirTrial-v1|" + hash.substring (0, 48);
}

bool TrialManager::readRecord (const juce::File& file, const juce::String& deviceID, StoredRecord& result)
{
    juce::MemoryBlock data;

    if (! file.loadFileAsData (data) || data.getSize() < 8)
        return false;

    const auto key = keyFor (deviceID);
    juce::BlowFish blowFish (key.toRawUTF8(), (int) key.getNumBytesAsUTF8());

    const int decrypted = blowFish.decrypt (data.getData(), data.getSize());

    if (decrypted <= 0)
        return false;

    const auto text = juce::String::fromUTF8 (static_cast<const char*> (data.getData()), decrypted);
    const auto xml = juce::parseXML (text);

    if (xml == nullptr || ! xml->hasTagName (kTrialTag))
        return false;

    result.deviceID = xml->getStringAttribute ("device");
    result.userName = xml->getStringAttribute ("user");
    result.first = xml->getStringAttribute ("first").getLargeIntValue();
    result.last = xml->getStringAttribute ("last").getLargeIntValue();

    return result.first > 0 && result.last >= result.first;
}

bool TrialManager::writeRecord (const StoredRecord& record)
{
    juce::XmlElement xml (kTrialTag);
    xml.setAttribute ("device", record.deviceID);
    xml.setAttribute ("user", record.userName);
    xml.setAttribute ("first", juce::String (record.first));
    xml.setAttribute ("last", juce::String (record.last));

    const auto text = xml.toString();

    juce::MemoryBlock data (text.toRawUTF8(), (size_t) text.getNumBytesAsUTF8());

    const auto key = keyFor (record.deviceID);
    juce::BlowFish blowFish (key.toRawUTF8(), (int) key.getNumBytesAsUTF8());

    // Cette surcharge ajoute le remplissage PKCS#7 et agrandit le bloc correctement.
    blowFish.encrypt (data);

    return jchoir::offline::writeFile (kTrialFileName, data);
}
