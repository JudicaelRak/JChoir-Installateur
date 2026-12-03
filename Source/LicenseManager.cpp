// JChoir - verification de licence perpetuelle 100 % hors ligne (RSA).
#include "LicenseManager.h"
#include "OfflineStorage.h"
#include <cstring>

namespace
{
// Paire RSA 1024 bits de test. La cle privee correspondante est dans
// tools/test_private_key.txt (a remplacer par votre propre paire avant la vente).
constexpr const char* kPublicKey =
    "10001,"
    "cec4e86b5c3ee181500b932dfb972b1faa30dcbd5d18a0d9715657b969f6ad2b"
    "451dd494ab0ae4aa787a42f7351a48863e129c6aa3eea0cfef728e4da1a8d55f"
    "f13e515b77f43b9af9d2d227b92293dfddde65e58742e703b749260900e435ac7"
    "a0129615e844fe0411c84e36cd53fca3540a4bd71a59212e384fcba6cad70d9";

constexpr const char* kPluginName = "JChoir";
constexpr const char* kLicenseFileName = ".vst_license.dat";
} // namespace

LicenseManager::LicenseManager()
    : machineID (currentMachineID())
{
    refresh();
}

void LicenseManager::refresh()
{
    activated.store (verifyKey (loadStoredKey(), machineID), std::memory_order_release);
}

bool LicenseManager::activate (const juce::String& licenseKey)
{
    const auto cleanKey = normaliseKey (licenseKey);

    if (! verifyKey (cleanKey, machineID))
        return false;

    juce::MemoryBlock data (cleanKey.toRawUTF8(), (size_t) cleanKey.getNumBytesAsUTF8());

    if (! jchoir::offline::writeFile (kLicenseFileName, data))
        return false;

    activated.store (true, std::memory_order_release);
    return true;
}

juce::String LicenseManager::normaliseKey (const juce::String& rawKey)
{
    juce::String clean;

    for (const auto c : rawKey)
    {
        if (juce::CharacterFunctions::getHexDigitValue (c) >= 0)
            clean << c;
        else if (! juce::CharacterFunctions::isWhitespace (c) && c != '-' && c != ':')
            return {};
    }

    return clean.toUpperCase();
}

juce::String LicenseManager::currentMachineID()
{
    auto deviceID = juce::SystemStats::getUniqueDeviceID();

    if (deviceID.isEmpty())
        deviceID = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getLogonName();

    const auto hash = juce::SHA256 (deviceID.toRawUTF8(), (size_t) deviceID.getNumBytesAsUTF8())
                          .toHexString()
                          .toUpperCase();

    return hash.substring (0, 16);
}

juce::String LicenseManager::signedDataFor (const juce::String& machineID)
{
    return juce::String (kPluginName) + "|" + machineID;
}

bool LicenseManager::verifyKey (const juce::String& licenseKey, const juce::String& machineID)
{
    if (licenseKey.isEmpty() || machineID.isEmpty())
        return false;

    juce::BigInteger signature;
    signature.parseString (licenseKey, 16);

    if (signature.isZero() || signature.isNegative())
        return false;

    const juce::RSAKey publicKey (kPublicKey);

    if (! publicKey.isValid() || ! publicKey.applyToValue (signature))
        return false;

    const auto actual = signature.toMemoryBlock();
    const auto expectedText = signedDataFor (machineID);
    const juce::MemoryBlock expected (expectedText.toRawUTF8(), (size_t) expectedText.getNumBytesAsUTF8());

    return actual.getSize() == expected.getSize()
           && std::memcmp (actual.getData(), expected.getData(), actual.getSize()) == 0;
}

juce::String LicenseManager::loadStoredKey()
{
    const auto file = jchoir::offline::existingFile (kLicenseFileName);
    return file.existsAsFile() ? file.loadFileAsString().trim() : juce::String();
}
