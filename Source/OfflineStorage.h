// JChoir - stockage local des fichiers de licence et d'essai.
// Aucun appel reseau : tout reste sur la machine, dans un dossier discret et partage.
#pragma once
#include <juce_core/juce_core.h>

namespace jchoir::offline
{
inline juce::File dataDirectory (bool common)
{
    auto base = juce::File::getSpecialLocation (common ? juce::File::commonApplicationDataDirectory
                                                       : juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("AudioEngineCache");
}

// Le dossier commun est prioritaire (il survit a la desinstallation du plugin).
// Le dossier utilisateur sert de secours si le dossier commun n'est pas accessible.
inline juce::Array<juce::File> candidateFiles (const juce::String& fileName)
{
    juce::Array<juce::File> files;
    files.add (dataDirectory (true).getChildFile (fileName));
    files.add (dataDirectory (false).getChildFile (fileName));
    return files;
}

inline juce::File existingFile (const juce::String& fileName)
{
    for (const auto& file : candidateFiles (fileName))
        if (file.existsAsFile())
            return file;

    return {};
}

inline bool writeFile (const juce::String& fileName, const juce::MemoryBlock& data)
{
    for (const auto& file : candidateFiles (fileName))
    {
        if (file.getParentDirectory().createDirectory().wasOk()
            && file.replaceWithData (data.getData(), data.getSize()))
            return true;
    }

    return false;
}
} // namespace jchoir::offline
