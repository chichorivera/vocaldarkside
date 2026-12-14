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

    std::atomic<float> outPeak { 0.0f }, inPeak { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalDarkSideAudioProcessor)
};
