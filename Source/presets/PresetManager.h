#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "FactoryPresets.h"

// Maneja presets de fábrica (en el código) y de usuario (archivos .vdspreset en XML).
// Lista combinada: primero los de fábrica, luego los del usuario ordenados por nombre.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    static juce::File getUserPresetFolder();
    static constexpr const char* extension = ".vdspreset";

    // Compatibilidad con MoonVox (nombre anterior del plugin)
    static constexpr const char* legacyExtension = ".mvxpreset";
    static constexpr const char* legacyStateType = "MoonVoxState";
    static juce::File getLegacyUserPresetFolder();

    // Devuelve el estado con el tipo actual: acepta "VocalDarkSideState" y el antiguo "MoonVoxState".
    // Si el árbol no es de este plugin, devuelve un ValueTree inválido.
    static juce::ValueTree upgradeState (const juce::ValueTree& tree, const juce::Identifier& currentType);

    int getNumFactory() const { return (int) FactoryPresets::all().size(); }
    juce::Array<juce::File> getUserPresets() const;
    int getTotalCount() const { return getNumFactory() + getUserPresets().size(); }

    // Índice combinado (fábrica + usuario)
    void loadByIndex (int index);
    void loadFactory (int index);
    bool loadUser (const juce::File& file);
    bool saveUser (const juce::String& name);
    bool deleteUser (const juce::String& name);
    void loadNext();
    void loadPrevious();

    juce::String getCurrentName() const { return currentName; }
    void setCurrentName (const juce::String& n) { currentName = n; currentFactory = indexOfFactory (n); }
    int getCurrentFactoryIndex() const { return currentFactory; }
    int getCurrentIndex() const;
    bool isCurrentUserPreset() const;
    juce::String getCurrentNotes() const;

    std::function<void()> onChange;   // se llama tras cargar/guardar/borrar

private:
    void migrateLegacyPresets();
    void resetToDefaults();
    int indexOfFactory (const juce::String& name) const;
    void notify() { if (onChange) onChange(); }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String currentName { "Init" };
    int currentFactory = 0;
};
