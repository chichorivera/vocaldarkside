#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/VocalEQ.h"
#include "dsp/Compressor.h"
#include "dsp/Character.h"
#include "dsp/EchoDelay.h"
#include "dsp/PlateReverb.h"
#include "dsp/ScopeTap.h"
#include "dsp/Doubler.h"
#include "dsp/Console.h"
#include "dsp/TapeMachine.h"
#include "presets/PresetManager.h"

class VocalDarkSideAudioProcessor : public juce::AudioProcessor
{
public:
    VocalDarkSideAudioProcessor();
    ~VocalDarkSideAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    // Los presets de fábrica también se exponen como "programas" del host
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

    float getGainReductionDb() noexcept { return comp.readAndResetGainReduction(); }
    float getOutputPeak() noexcept { return outPeak.exchange (0.0f); }
    float getInputPeak() noexcept { return inPeak.exchange (0.0f); }

    // Niveles RMS (dBFS) para los VU de la consola y de la cinta, y un contador de bloques procesados
    // (la interfaz lo usa para saber si el host está reproduciendo)
    float getConsoleRmsDb() noexcept { return juce::Decibels::gainToDecibels (conRms.exchange (0.0f), -60.0f); }
    float getTapeRmsDb() noexcept    { return juce::Decibels::gainToDecibels (tapeRms.exchange (0.0f), -60.0f); }
    uint32_t getBlockCounter() const noexcept { return blockCounter.load(); }

    // Formas de onda para la interfaz (entrada después de la ganancia de entrada, y salida final)
    mv::ScopeTap inScope, outScope;

private:
    float p (const char* id) const noexcept { return params.at (id)->load (std::memory_order_relaxed); }
    bool on (const char* id) const noexcept { return p (id) > 0.5f; }
    double currentBpm() const;

    std::map<juce::String, std::atomic<float>*> params;

    mv::VocalEQ eq;
    mv::Compressor comp;
    mv::Character character;
    mv::Doubler doubler;
    mv::Console console;
    mv::TapeMachine tape;
    mv::EchoDelay delay;
    mv::PlateReverb reverb;

    juce::AudioBuffer<float> work, delayWet, revIn, revWet;
    juce::SmoothedValue<float> inGainSm, outGainSm, dlyMixSm, revMixSm;
    bool wasDelayOn = false, wasRevOn = false, wasChrOn = false, wasCompOn = false, wasDblOn = false, wasConOn = false, wasTapeOn = false;

    std::atomic<float> outPeak { 0.0f }, inPeak { 0.0f }, conRms { 0.0f }, tapeRms { 0.0f };
    std::atomic<uint32_t> blockCounter { 0 };

    static float blockRms (const float* L, const float* R, int n) noexcept
    {
        double sum = 0.0;
        for (int i = 0; i < n; ++i) sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
        return n > 0 ? (float) std::sqrt (sum / n) : 0.0f;
    }
    static void storeMax (std::atomic<float>& a, float v) noexcept { if (v > a.load()) a.store (v); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalDarkSideAudioProcessor)
};
