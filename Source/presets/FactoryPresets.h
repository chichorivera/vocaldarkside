#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

// Preset de fábrica: solo se listan los parámetros que difieren del valor por defecto.
struct FactoryPreset
{
    juce::String name;
    juce::String category;   // "Init", "Gilmour", "Waters"
    juce::String notes;      // descripción breve que se muestra en la interfaz
    std::vector<std::pair<juce::String, float>> values;
};

namespace FactoryPresets
{
    const std::vector<FactoryPreset>& all();
}
