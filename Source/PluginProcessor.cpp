#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Definición de parámetros
namespace
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    using Attr = juce::AudioParameterFloatAttributes;

    juce::String hzText (float v, int)
    {
        return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                           : juce::String (v / 1000.0f, v < 10000.0f ? 2 : 1) + " kHz";
    }
    juce::String dbText (float v, int)   { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String msText (float v, int)   { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; }
    juce::String pctText (float v, int)  { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String ratioText (float v, int){ return juce::String (v, v < 10.0f ? 1 : 0) + ":1"; }
    juce::String qText (float v, int)    { return juce::String (v, 2); }
    juce::String centsText (float v, int){ return juce::String (v, 1) + " ct"; }

    juce::NormalisableRange<float> freqRange (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi, 1.0f);
        r.setSkewForCentre (centre);
        return r;
    }

    std::unique_ptr<APF> fParam (const char* id, const char* name, juce::NormalisableRange<float> range, float def,
                                 juce::String (*fmt) (float, int))
    {
        return std::make_unique<APF> (juce::ParameterID { id, 1 }, name, range, def,
                                      Attr().withStringFromValueFunction (fmt));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace ParamID;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto gainRange = juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f);
    auto eqGain = juce::NormalisableRange<float> (-15.0f, 15.0f, 0.1f);
    auto qRange = juce::NormalisableRange<float> (0.3f, 6.0f, 0.01f); qRange.setSkewForCentre (1.2f);
    auto pct = juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f);

    // Global
    layout.add (fParam (inGain,  "Input",  gainRange, 0.0f, dbText));
    layout.add (fParam (outGain, "Output", gainRange, 0.0f, dbText));

    // Consola y máquina de cinta (apagadas por defecto: los proyectos anteriores suenan igual)
    layout.add (std::make_unique<APB> (juce::ParameterID { conOn, 1 }, "Console On", false));
    layout.add (fParam (conDrive,  "Console Drive", pct, 35.0f, pctText));
    layout.add (fParam (conChar,   "Console Character", pct, 30.0f, pctText));
    layout.add (fParam (conWarmth, "Console Warmth", pct, 40.0f, pctText));

    layout.add (std::make_unique<APB> (juce::ParameterID { tapeOn, 1 }, "Tape Machine On", false));
    layout.add (std::make_unique<APC> (juce::ParameterID { tapeSpeed, 1 }, "Tape Speed",
                                       juce::StringArray { "7.5", "15", "30" }, 1));
    layout.add (fParam (tapeDrive,   "Tape Machine Drive", pct, 40.0f, pctText));
    layout.add (fParam (tapeBump,    "Tape Head Bump", pct, 50.0f, pctText));
    layout.add (fParam (tapeWow,     "Tape Wow", pct, 15.0f, pctText));
    layout.add (fParam (tapeFlutter, "Tape Flutter", pct, 10.0f, pctText));

    // EQ
    layout.add (std::make_unique<APB> (juce::ParameterID { eqOn, 1 }, "EQ On", true));
    layout.add (fParam (hpfFreq, "HPF Freq", freqRange (20.0f, 500.0f, 100.0f), 80.0f, hzText));
    layout.add (std::make_unique<APB> (juce::ParameterID { hpfSteep, 1 }, "HPF 24 dB", false));
    layout.add (fParam (lowFreq,  "Low Freq",  freqRange (40.0f, 500.0f, 150.0f), 150.0f, hzText));
    layout.add (fParam (lowGain,  "Low Gain",  eqGain, 0.0f, dbText));
    layout.add (fParam (lmFreq,   "Lo-Mid Freq", freqRange (120.0f, 2500.0f, 500.0f), 400.0f, hzText));
    layout.add (fParam (lmGain,   "Lo-Mid Gain", eqGain, 0.0f, dbText));
    layout.add (fParam (lmQ,      "Lo-Mid Q", qRange, 1.0f, qText));
    layout.add (fParam (hmFreq,   "Hi-Mid Freq", freqRange (600.0f, 9000.0f, 2500.0f), 3000.0f, hzText));
    layout.add (fParam (hmGain,   "Hi-Mid Gain", eqGain, 0.0f, dbText));
    layout.add (fParam (hmQ,      "Hi-Mid Q", qRange, 1.0f, qText));
    layout.add (fParam (highFreq, "High Freq", freqRange (3000.0f, 18000.0f, 9000.0f), 10000.0f, hzText));
    layout.add (fParam (highGain, "High Gain", eqGain, 0.0f, dbText));

    // Compresor
    auto attRange = juce::NormalisableRange<float> (0.1f, 100.0f, 0.1f); attRange.setSkewForCentre (10.0f);
    auto relRange = juce::NormalisableRange<float> (10.0f, 1500.0f, 1.0f); relRange.setSkewForCentre (150.0f);
    auto ratioRange = juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f); ratioRange.setSkewForCentre (4.0f);
    layout.add (std::make_unique<APB> (juce::ParameterID { compOn, 1 }, "Comp On", true));
    layout.add (fParam (compThresh,  "Threshold", juce::NormalisableRange<float> (-50.0f, 0.0f, 0.1f), -18.0f, dbText));
    layout.add (fParam (compRatio,   "Ratio",     ratioRange, 3.0f, ratioText));
    layout.add (fParam (compAttack,  "Attack",    attRange, 10.0f, msText));
    layout.add (fParam (compRelease, "Release",   relRange, 120.0f, msText));
    layout.add (fParam (compKnee,    "Knee",      juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 6.0f, dbText));
    layout.add (fParam (compMakeup,  "Makeup",    juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 3.0f, dbText));
    layout.add (fParam (compMix,     "Comp Mix",  pct, 100.0f, pctText));
    layout.add (std::make_unique<APC> (juce::ParameterID { compType, 1 }, "Comp Style",
                                       juce::StringArray { "Clean", "Opto", "FET" }, 0));

    // Carácter
    layout.add (std::make_unique<APB> (juce::ParameterID { chrOn, 1 }, "Character On", false));
    layout.add (fParam (satDrive, "Tape Drive", pct, 0.0f, pctText));
    layout.add (fParam (adtMix,   "ADT Mix",    pct, 0.0f, pctText));
    layout.add (fParam (adtTime,  "ADT Time",   juce::NormalisableRange<float> (5.0f, 60.0f, 0.1f), 20.0f, msText));
    layout.add (fParam (adtDepth, "ADT Depth",  pct, 30.0f, pctText));
    layout.add (fParam (adtWidth, "ADT Width",  pct, 70.0f, pctText));

    // Doubler (apagado por defecto: los proyectos y presets anteriores suenan igual)
    layout.add (std::make_unique<APB> (juce::ParameterID { dblOn, 1 }, "Doubler On", false));
    layout.add (fParam (dblSep,    "Doubler Separation", pct, 70.0f, pctText));
    layout.add (fParam (dblLevel,  "Doubler Level", juce::NormalisableRange<float> (-24.0f, 3.0f, 0.1f), -3.0f, dbText));
    layout.add (fParam (dblDetune, "Doubler Detune", juce::NormalisableRange<float> (0.0f, 30.0f, 0.1f), 9.0f, centsText));
    layout.add (fParam (dblDelay,  "Doubler Delay", juce::NormalisableRange<float> (5.0f, 60.0f, 0.1f), 18.0f, msText));

    // Delay
    auto timeRange = juce::NormalisableRange<float> (10.0f, 2000.0f, 1.0f); timeRange.setSkewForCentre (350.0f);
    layout.add (std::make_unique<APB> (juce::ParameterID { dlyOn, 1 }, "Delay On", false));
    layout.add (std::make_unique<APB> (juce::ParameterID { dlySync, 1 }, "Delay Sync", true));
    layout.add (fParam (dlyTime, "Delay Time", timeRange, 375.0f, msText));
    layout.add (std::make_unique<APC> (juce::ParameterID { dlyDiv, 1 }, "Delay Division", DelayDivisions::names, 2));
    layout.add (fParam (dlyFeedback, "Feedback", juce::NormalisableRange<float> (0.0f, 95.0f, 1.0f), 25.0f, pctText));
    layout.add (fParam (dlyLowCut,  "Delay Low Cut",  freqRange (20.0f, 2000.0f, 250.0f), 200.0f, hzText));
    layout.add (fParam (dlyHighCut, "Delay High Cut", freqRange (1000.0f, 20000.0f, 5000.0f), 5000.0f, hzText));
    layout.add (fParam (dlyMod, "Wow", pct, 10.0f, pctText));
    layout.add (std::make_unique<APB> (juce::ParameterID { dlyPingPong, 1 }, "Ping-Pong", false));
    layout.add (fParam (dlyMix, "Delay Mix", pct, 20.0f, pctText));
    layout.add (fParam (dlyToRev, "Delay > Reverb", pct, 0.0f, pctText));

    // Reverb
    layout.add (std::make_unique<APB> (juce::ParameterID { revOn, 1 }, "Reverb On", false));
    layout.add (fParam (revPreDelay, "Pre-Delay", juce::NormalisableRange<float> (0.0f, 250.0f, 1.0f), 20.0f, msText));
    layout.add (fParam (revDecay,   "Decay",   pct, 50.0f, pctText));
    layout.add (fParam (revDamping, "Damping", pct, 40.0f, pctText));
    layout.add (fParam (revLowCut,  "Reverb Low Cut",  freqRange (20.0f, 1000.0f, 200.0f), 200.0f, hzText));
    layout.add (fParam (revHighCut, "Reverb High Cut", freqRange (1000.0f, 20000.0f, 6000.0f), 8000.0f, hzText));
    layout.add (fParam (revWidth, "Reverb Width", pct, 100.0f, pctText));
    layout.add (fParam (revMix,   "Reverb Mix",   pct, 20.0f, pctText));

    return layout;
}

//==============================================================================
VocalDarkSideAudioProcessor::VocalDarkSideAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VocalDarkSideState", createParameterLayout()),
      presets (apvts)
{
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            params[ranged->getParameterID()] = apvts.getRawParameterValue (ranged->getParameterID());

    presets.loadFactory (0);
}

bool VocalDarkSideAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
        return false;

    // mono->mono, mono->estéreo (pista de voz mono en Logic) y estéreo->estéreo
    return in.size() <= out.size();
}

void VocalDarkSideAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int n = std::max (samplesPerBlock, 64);
    work.setSize (2, n);
    delayWet.setSize (2, n);
    revIn.setSize (2, n);
    revWet.setSize (2, n);

    eq.prepare (sampleRate);
    comp.prepare (sampleRate);
    character.prepare (sampleRate, n);
    delay.prepare (sampleRate, n);
    reverb.prepare (sampleRate);
    doubler.prepare (sampleRate);
    console.prepare (sampleRate, n);
    tape.prepare (sampleRate);
    setLatencySamples (tape.latencySamples());   // fija: la cinta siempre retrasa lo mismo
    inScope.prepare (sampleRate);
    outScope.prepare (sampleRate);

    for (auto* s : { &inGainSm, &outGainSm, &dlyMixSm, &revMixSm })
        s->reset (sampleRate, 0.03);

    inGainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p (ParamID::inGain)));
    outGainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p (ParamID::outGain)));
    dlyMixSm.setCurrentAndTargetValue (p (ParamID::dlyMix) / 100.0f);
    revMixSm.setCurrentAndTargetValue (p (ParamID::revMix) / 100.0f);
}

double VocalDarkSideAudioProcessor::currentBpm() const
{
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 400.0)
                    return *bpm;
    return 120.0;
}

void VocalDarkSideAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    using namespace ParamID;
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    if (n == 0) return;

    if (work.getNumSamples() < n)   // por si el host manda bloques más grandes de lo anunciado
    {
        work.setSize (2, n, false, false, true);
        delayWet.setSize (2, n, false, false, true);
        revIn.setSize (2, n, false, false, true);
        revWet.setSize (2, n, false, false, true);
    }

    // Copiar la entrada a un buffer estéreo de trabajo
    float* L = work.getWritePointer (0);
    float* R = work.getWritePointer (1);
    if (numIn >= 2)
    {
        juce::FloatVectorOperations::copy (L, buffer.getReadPointer (0), n);
        juce::FloatVectorOperations::copy (R, buffer.getReadPointer (1), n);
    }
    else if (numIn == 1)
    {
        juce::FloatVectorOperations::copy (L, buffer.getReadPointer (0), n);
        juce::FloatVectorOperations::copy (R, buffer.getReadPointer (0), n);
    }
    else
    {
        juce::FloatVectorOperations::clear (L, n);
        juce::FloatVectorOperations::clear (R, n);
    }

    // Ganancia de entrada
    inGainSm.setTargetValue (juce::Decibels::decibelsToGain (p (inGain)));
    float ip = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGainSm.getNextValue();
        L[i] *= g; R[i] *= g;
        ip = std::max (ip, std::max (std::abs (L[i]), std::abs (R[i])));
    }
    inPeak.store (std::max (inPeak.load(), ip));
    inScope.push (L, R, n);

    // 0) Consola / preamp (la voz entrando a la mesa)
    const bool conActive = on (conOn);
    if (conActive)
    {
        if (! wasConOn) console.reset();
        console.set (p (conDrive), p (conChar), p (conWarmth));
        console.process (L, R, n);
    }
    wasConOn = conActive;
    storeMax (conRms, blockRms (L, R, n));   // VU de la consola: lo que sale de la mesa

    // 1) EQ
    if (on (eqOn))
    {
        mv::VocalEQ::Settings s;
        s.hpfFreq = p (hpfFreq); s.hpfSteep = on (hpfSteep);
        s.lowFreq = p (lowFreq); s.lowGain = p (lowGain);
        s.lmFreq = p (lmFreq); s.lmGain = p (lmGain); s.lmQ = p (lmQ);
        s.hmFreq = p (hmFreq); s.hmGain = p (hmGain); s.hmQ = p (hmQ);
        s.highFreq = p (highFreq); s.highGain = p (highGain);
        eq.set (s);
        eq.process (L, R, n);
    }

    // 2) Compresor
    const bool compActive = on (compOn);
    if (compActive)
    {
        if (! wasCompOn) comp.reset();
        comp.set (p (compThresh), p (compRatio), p (compAttack), p (compRelease),
                  p (compKnee), p (compMakeup), p (compMix),
                  (mv::Compressor::Style) juce::jlimit (0, 2, (int) p (compType)));
        comp.process (L, R, n);
    }
    wasCompOn = compActive;

    // 2b) Máquina de cinta (siempre pasa por su retardo fijo, encendida o no)
    const bool tapeActive = on (tapeOn);
    if (tapeActive && ! wasTapeOn) tape.reset();
    tape.set ((int) p (tapeSpeed), p (tapeDrive), p (tapeBump), p (tapeWow), p (tapeFlutter));
    tape.process (L, R, n, tapeActive);
    wasTapeOn = tapeActive;
    storeMax (tapeRms, blockRms (L, R, n));
    blockCounter.fetch_add (1);

    // 3) Carácter: saturación + ADT
    const bool chrActive = on (chrOn);
    if (chrActive)
    {
        if (! wasChrOn) character.reset();
        character.set (p (satDrive), p (adtMix), p (adtTime), p (adtDepth), p (adtWidth));
        character.process (L, R, n);
    }
    wasChrOn = chrActive;

    // 4) Doubler: dos tomas extra, desafinadas y abiertas en estéreo (antes del eco y la placa,
    //    así las repeticiones y la reverb también llevan las voces dobladas)
    const bool dblActive = on (dblOn);
    if (dblActive)
    {
        if (! wasDblOn) doubler.reset();
        doubler.set (p (dblSep), p (dblLevel), p (dblDetune), p (dblDelay));
        doubler.process (L, R, n);
    }
    wasDblOn = dblActive;

    // 5) Delay (envío paralelo)
    const bool dlyActive = on (dlyOn);
    float* dL = delayWet.getWritePointer (0);
    float* dR = delayWet.getWritePointer (1);
    if (dlyActive)
    {
        if (! wasDelayOn) delay.reset();
        float timeMs = p (dlyTime);
        if (on (dlySync))
        {
            const int div = juce::jlimit (0, DelayDivisions::names.size() - 1, (int) p (dlyDiv));
            timeMs = (float) (60000.0 / currentBpm() * DelayDivisions::beats[div]);
        }
        delay.set (timeMs, p (dlyFeedback), p (dlyLowCut), p (dlyHighCut), p (dlyMod), on (dlyPingPong));
        delay.process (L, R, dL, dR, n);
    }
    wasDelayOn = dlyActive;

    // 6) Reverb: entra la voz + (opcional) parte del eco, como un eco mandado a la placa
    const bool revActive = on (revOn);
    float* wL = revWet.getWritePointer (0);
    float* wR = revWet.getWritePointer (1);
    if (revActive)
    {
        if (! wasRevOn) reverb.reset();
        float* iL = revIn.getWritePointer (0);
        float* iR = revIn.getWritePointer (1);
        juce::FloatVectorOperations::copy (iL, L, n);
        juce::FloatVectorOperations::copy (iR, R, n);
        if (dlyActive)
        {
            const float send = p (dlyToRev) / 100.0f * p (dlyMix) / 100.0f;
            if (send > 0.0f)
            {
                juce::FloatVectorOperations::addWithMultiply (iL, dL, send, n);
                juce::FloatVectorOperations::addWithMultiply (iR, dR, send, n);
            }
        }
        reverb.set (p (revPreDelay), p (revDecay), p (revDamping), p (revLowCut), p (revHighCut), p (revWidth));
        reverb.process (iL, iR, wL, wR, n);
    }
    wasRevOn = revActive;

    // 7) Suma final + salida
    dlyMixSm.setTargetValue (p (dlyMix) / 100.0f);
    revMixSm.setTargetValue (p (revMix) / 100.0f);
    outGainSm.setTargetValue (juce::Decibels::decibelsToGain (p (outGain)));

    float op = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float dm = dlyMixSm.getNextValue();
        const float rm = revMixSm.getNextValue();
        const float g = outGainSm.getNextValue();
        float l = L[i], r = R[i];
        if (dlyActive) { l += dm * dL[i]; r += dm * dR[i]; }
        if (revActive) { l += rm * wL[i]; r += rm * wR[i]; }
        L[i] = l * g; R[i] = r * g;
        op = std::max (op, std::max (std::abs (L[i]), std::abs (R[i])));
    }
    outPeak.store (std::max (outPeak.load(), op));
    outScope.push (L, R, n);

    if (numOut >= 2)
    {
        buffer.copyFrom (0, 0, L, n);
        buffer.copyFrom (1, 0, R, n);
        for (int ch = 2; ch < numOut; ++ch) buffer.clear (ch, 0, n);
    }
    else if (numOut == 1)
    {
        float* o = buffer.getWritePointer (0);
        for (int i = 0; i < n; ++i) o[i] = 0.5f * (L[i] + R[i]);
    }
}

//==============================================================================
int VocalDarkSideAudioProcessor::getNumPrograms()                 { return (int) FactoryPresets::all().size(); }
int VocalDarkSideAudioProcessor::getCurrentProgram()              { return juce::jmax (0, presets.getCurrentFactoryIndex()); }
void VocalDarkSideAudioProcessor::setCurrentProgram (int index)   { presets.loadFactory (index); }
const juce::String VocalDarkSideAudioProcessor::getProgramName (int index)
{
    const auto& all = FactoryPresets::all();
    return juce::isPositiveAndBelow (index, (int) all.size()) ? all[(size_t) index].name : juce::String();
}

void VocalDarkSideAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presets.getCurrentName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalDarkSideAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        // Acepta también el estado guardado por MoonVox (proyectos de Logic/MainStage anteriores)
        auto tree = PresetManager::upgradeState (juce::ValueTree::fromXml (*xml), apvts.state.getType());
        if (tree.isValid())
        {
            presets.setCurrentName (tree.getProperty ("presetName", "").toString());
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* VocalDarkSideAudioProcessor::createEditor()
{
    return new VocalDarkSideAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalDarkSideAudioProcessor();
}
