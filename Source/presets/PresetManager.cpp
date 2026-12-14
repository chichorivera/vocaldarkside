#include "PresetManager.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    getUserPresetFolder().createDirectory();
    migrateLegacyPresets();
}

juce::File PresetManager::getLegacyUserPresetFolder()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
             .getChildFile ("Library/Audio/Presets/JJRC/MoonVox");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
             .getChildFile ("JJRC/MoonVox/Presets");
   #endif
}

juce::ValueTree PresetManager::upgradeState (const juce::ValueTree& tree, const juce::Identifier& currentType)
{
    if (tree.hasType (currentType))
        return tree;

    if (! tree.hasType (legacyStateType))
        return {};

    juce::ValueTree upgraded (currentType);
    upgraded.copyPropertiesAndChildrenFrom (tree, nullptr);
    return upgraded;
}

// Copia los presets de usuario de MoonVox (.mvxpreset) a la carpeta de VocalDarkSide (.vdspreset),
// reescribiéndolos con el tipo de estado nuevo. No borra los originales ni pisa presets que ya existan.
void PresetManager::migrateLegacyPresets()
{
    const auto oldFolder = getLegacyUserPresetFolder();
    if (! oldFolder.isDirectory())
        return;

    const auto newFolder = getUserPresetFolder();
    for (const auto& oldFile : oldFolder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + legacyExtension))
    {
        const auto newFile = newFolder.getChildFile (oldFile.getFileNameWithoutExtension() + extension);
        if (newFile.exists())
            continue;

        auto xml = juce::XmlDocument::parse (oldFile);
        if (xml == nullptr)
            continue;

        auto tree = upgradeState (juce::ValueTree::fromXml (*xml), apvts.state.getType());
        if (! tree.isValid())
            continue;

        if (auto newXml = tree.createXml())
            newXml->writeTo (newFile);
    }
}

juce::File PresetManager::getUserPresetFolder()
{
   #if JUCE_MAC
    // ~/Library/Audio/Presets/JJRC/VocalDarkSide (ubicación estándar en Mac)
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
             .getChildFile ("Library/Audio/Presets/JJRC/VocalDarkSide");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
             .getChildFile ("JJRC/VocalDarkSide/Presets");
   #endif
}

juce::Array<juce::File> PresetManager::getUserPresets() const
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
    });
    return files;
}

void PresetManager::resetToDefaults()
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
}

void PresetManager::loadFactory (int index)
{
    const auto& all = FactoryPresets::all();
    if (! juce::isPositiveAndBelow (index, (int) all.size()))
        return;

    const auto& preset = all[(size_t) index];
    resetToDefaults();

    for (const auto& [id, value] : preset.values)
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
        else
            jassertfalse;   // ID mal escrito en un preset

    currentName = preset.name;
    currentFactory = index;
    notify();
}

bool PresetManager::loadUser (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr)
        return false;

    auto tree = upgradeState (juce::ValueTree::fromXml (*xml), apvts.state.getType());
    if (! tree.isValid())
        return false;

    // Primero valores por defecto (por si el preset es de una versión con menos parámetros)
    resetToDefaults();
    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        auto child = tree.getChild (i);
        const auto id = child.getProperty ("id").toString();
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) child.getProperty ("value")));
    }

    currentName = file.getFileNameWithoutExtension();
    currentFactory = -1;
    notify();
    return true;
}

bool PresetManager::saveUser (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty())
        return false;

    auto state = apvts.copyState();
    state.setProperty ("presetName", name, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr)
        return false;

    auto folder = getUserPresetFolder();
    folder.createDirectory();
    const auto file = folder.getChildFile (name + extension);
    if (! xml->writeTo (file))
        return false;

    currentName = name;
    currentFactory = -1;
    notify();
    return true;
}

bool PresetManager::deleteUser (const juce::String& name)
{
    const auto file = getUserPresetFolder().getChildFile (name + extension);
    if (! file.existsAsFile() || ! file.deleteFile())
        return false;

    loadFactory (0);
    return true;
}

void PresetManager::loadByIndex (int index)
{
    const int nf = getNumFactory();
    if (index < nf)
    {
        loadFactory (index);
        return;
    }

    const auto users = getUserPresets();
    if (juce::isPositiveAndBelow (index - nf, users.size()))
        loadUser (users[index - nf]);
}

int PresetManager::getCurrentIndex() const
{
    if (currentFactory >= 0)
        return currentFactory;

    const auto users = getUserPresets();
    for (int i = 0; i < users.size(); ++i)
        if (users[i].getFileNameWithoutExtension() == currentName)
            return getNumFactory() + i;
    return -1;
}

bool PresetManager::isCurrentUserPreset() const
{
    return currentFactory < 0 && getUserPresetFolder().getChildFile (currentName + extension).existsAsFile();
}

juce::String PresetManager::getCurrentNotes() const
{
    if (currentFactory >= 0)
        return FactoryPresets::all()[(size_t) currentFactory].notes;
    return isCurrentUserPreset() ? juce::String ("Preset de usuario") : juce::String();
}

void PresetManager::loadNext()
{
    const int total = getTotalCount();
    if (total > 0)
        loadByIndex ((getCurrentIndex() + 1 + total) % total);
}

void PresetManager::loadPrevious()
{
    const int total = getTotalCount();
    if (total > 0)
        loadByIndex ((getCurrentIndex() - 1 + total) % total);
}

int PresetManager::indexOfFactory (const juce::String& name) const
{
    const auto& all = FactoryPresets::all();
    for (size_t i = 0; i < all.size(); ++i)
        if (all[i].name == name)
            return (int) i;
    return -1;
}
