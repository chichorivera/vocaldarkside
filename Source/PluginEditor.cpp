#include "PluginEditor.h"

using namespace ParamID;

namespace
{
    constexpr int editorW = 1196, editorH = 496;
    constexpr int headerH = 116;
    constexpr int footerH = 18;
    constexpr int scrollBarH = 10;
}

Knob* VocalDarkSideAudioProcessorEditor::knob (Section& s, const char* id, const juce::String& title, int col, int row)
{
    auto k = std::make_unique<Knob> (proc.apvts, id, title, s.accent);
    auto* raw = k.get();
    s.add (raw, col, row);
    owned.push_back (std::move (k));
    return raw;
}

VocalDarkSideAudioProcessorEditor::VocalDarkSideAudioProcessorEditor (VocalDarkSideAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), prism (p.inScope, p.outScope)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (prism);   // primero, para quedar detrás de los controles de la cabecera
    auto& st = proc.apvts;

    auto addToggle = [this, &st] (Section& s, const char* id, const juce::String& text) -> Toggle*
    {
        auto t = std::make_unique<Toggle> (st, id, text, s.accent);
        auto* raw = t.get();
        owned.push_back (std::move (t));
        return raw;
    };

    //------------------------------------------------------------------ Consola
    conSection.setPowerToggle (addToggle (conSection, conOn, {}));
    knob (conSection, conDrive,  "Drive",  0, 0);
    knob (conSection, conChar,   "Valve / TG", 0, 1);
    knob (conSection, conWarmth, "Warmth", 0, 2);

    //------------------------------------------------------------------ EQ
    eqSection.setPowerToggle (addToggle (eqSection, eqOn, {}));
    knob (eqSection, hpfFreq, "HPF", 0, 0);
    eqSection.add (addToggle (eqSection, hpfSteep, "24 dB"), 0, 1);
    knob (eqSection, lowFreq,  "Low Hz", 1, 0);
    knob (eqSection, lowGain,  "Low dB", 1, 1);
    knob (eqSection, lmFreq,   "Lo-Mid Hz", 2, 0);
    knob (eqSection, lmGain,   "Lo-Mid dB", 2, 1);
    knob (eqSection, lmQ,      "Lo-Mid Q",  2, 2);
    knob (eqSection, hmFreq,   "Hi-Mid Hz", 3, 0);
    knob (eqSection, hmGain,   "Hi-Mid dB", 3, 1);
    knob (eqSection, hmQ,      "Hi-Mid Q",  3, 2);
    knob (eqSection, highFreq, "Air Hz", 4, 0);
    knob (eqSection, highGain, "Air dB", 4, 1);

    //------------------------------------------------------------------ Compresor
    compSection.setPowerToggle (addToggle (compSection, compOn, {}));
    knob (compSection, compThresh,  "Thresh",  0, 0);
    knob (compSection, compRatio,   "Ratio",   1, 0);
    knob (compSection, compKnee,    "Knee",    2, 0);
    knob (compSection, compAttack,  "Attack",  0, 1);
    knob (compSection, compRelease, "Release", 1, 1);
    knob (compSection, compMakeup,  "Makeup",  2, 1);
    knob (compSection, compMix,     "Mix",     0, 2);
    compSection.add (&grMeter, 1, 2, 2, 1);

    //------------------------------------------------------------------ Máquina de cinta
    tapeSection.setPowerToggle (addToggle (tapeSection, tapeOn, {}));
    knob (tapeSection, tapeDrive,   "Drive",   0, 0);
    knob (tapeSection, tapeBump,    "Bump",    1, 0);
    knob (tapeSection, tapeWow,     "Wow",     0, 1);
    knob (tapeSection, tapeFlutter, "Flutter", 1, 1);
    {
        auto speed = std::make_unique<ChoiceButtons> (st, tapeSpeed, "SPEED (IPS)", tapeSection.accent);
        tapeSection.add (speed.get(), 0, 2, 2, 1);
        owned.push_back (std::move (speed));
    }

    //------------------------------------------------------------------ Carácter
    chrSection.setPowerToggle (addToggle (chrSection, chrOn, {}));
    knob (chrSection, satDrive, "Sat",     0, 0);
    knob (chrSection, adtMix,   "ADT Mix", 1, 0);
    knob (chrSection, adtTime,  "ADT Time", 0, 1);
    knob (chrSection, adtDepth, "Drift",   1, 1);
    knob (chrSection, adtWidth, "Width",   0, 2);

    //------------------------------------------------------------------ Doubler
    dblSection.setPowerToggle (addToggle (dblSection, dblOn, {}));
    knob (dblSection, dblSep,    juce::String (juce::CharPointer_UTF8 ("SEPARACI\xc3\x93N")), 0, 0);
    knob (dblSection, dblLevel,  "Level",  1, 0);
    knob (dblSection, dblDetune, "Detune", 0, 1);
    knob (dblSection, dblDelay,  "Delay",  1, 1);
    spreadView = std::make_unique<StereoSpreadView> (st, dblOn, dblSep, dblSection.accent);
    dblSection.add (spreadView.get(), 0, 2, 2, 1);

    //------------------------------------------------------------------ Delay
    dlySection.setPowerToggle (addToggle (dlySection, dlyOn, {}));
    delayTimeKnob = knob (dlySection, dlyTime, "Time", 0, 0);

    auto divCell = std::make_unique<DivisionCell> (st, dlyDiv, dlySync, dlySection.accent);
    divisionCell = divCell.get();
    dlySection.add (divisionCell, 1, 0);
    owned.push_back (std::move (divCell));

    knob (dlySection, dlyFeedback, "Feedback", 2, 0);
    knob (dlySection, dlyLowCut,   "Low Cut",  0, 1);
    knob (dlySection, dlyHighCut,  "High Cut", 1, 1);
    knob (dlySection, dlyMod,      "Wow",      2, 1);
    knob (dlySection, dlyMix,      "Mix",      0, 2);
    knob (dlySection, dlyToRev,    "> Plate",  1, 2);
    dlySection.add (addToggle (dlySection, dlyPingPong, "PING PONG"), 2, 2);

    //------------------------------------------------------------------ Reverb
    revSection.setPowerToggle (addToggle (revSection, revOn, {}));
    knob (revSection, revPreDelay, "Pre-Delay", 0, 0);
    knob (revSection, revDecay,    "Decay",     1, 0);
    knob (revSection, revDamping,  "Damping",   2, 0);
    knob (revSection, revLowCut,   "Low Cut",   0, 1);
    knob (revSection, revHighCut,  "High Cut",  1, 1);
    knob (revSection, revWidth,    "Width",     2, 1);
    knob (revSection, revMix,      "Mix",       0, 2);

    for (auto* s : { &conSection, &eqSection, &compSection, &tapeSection, &chrSection, &dblSection, &dlySection, &revSection })
        modulesContent.addAndMakeVisible (s);

    modulesView.setViewedComponent (&modulesContent, false);
    modulesView.setScrollBarsShown (false, true);   // solo horizontal
    modulesView.setScrollBarThickness (scrollBarH);
    modulesView.getHorizontalScrollBar().setColour (juce::ScrollBar::thumbColourId, Theme::textDim.withAlpha (0.55f));
    addAndMakeVisible (modulesView);

    //------------------------------------------------------------------ Cabecera
    inKnob  = std::make_unique<Knob> (st, inGain,  "Input",  Theme::light);
    outKnob = std::make_unique<Knob> (st, outGain, "Output", Theme::light);
    addAndMakeVisible (*inKnob);
    addAndMakeVisible (*outKnob);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    presetBox.setTextWhenNothingSelected ("Sin preset");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) proc.presets.loadByIndex (id - 1);
    };
    prevButton.onClick = [this] { proc.presets.loadPrevious(); };
    nextButton.onClick = [this] { proc.presets.loadNext(); };
    saveButton.onClick = [this] { showSaveDialog(); };
    deleteButton.onClick = [this] { confirmDelete(); };
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevButton, &nextButton, &saveButton, &deleteButton })
        addAndMakeVisible (c);

    notesLabel.setFont (juce::FontOptions (12.5f).withStyle ("Italic"));
    notesLabel.setColour (juce::Label::textColourId, Theme::textDim);
    addAndMakeVisible (notesLabel);

    refreshPresetList();
    setSize (editorW, editorH);
    startTimerHz (30);
}

VocalDarkSideAudioProcessorEditor::~VocalDarkSideAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void VocalDarkSideAudioProcessorEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& factory = FactoryPresets::all();

    juce::String lastCategory;
    for (int i = 0; i < (int) factory.size(); ++i)
    {
        const auto& f = factory[(size_t) i];
        if (f.category != lastCategory && f.category != "Init")
            presetBox.addSectionHeading (f.category.toUpperCase());
        lastCategory = f.category;
        presetBox.addItem (f.name, i + 1);
    }

    const auto users = proc.presets.getUserPresets();
    if (! users.isEmpty())
    {
        presetBox.addSectionHeading ("USUARIO");
        for (int i = 0; i < users.size(); ++i)
            presetBox.addItem (users[i].getFileNameWithoutExtension(), (int) factory.size() + i + 1);
    }

    shownPreset = {};   // fuerza actualizar la selección en el próximo tick
    timerCallback();
}

void VocalDarkSideAudioProcessorEditor::showSaveDialog()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", proc.presets.isCurrentUserPreset() ? proc.presets.getCurrentName() : juce::String());
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<VocalDarkSideAudioProcessorEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name").trim();
        if (name.isEmpty()) return;
        if (safe->proc.presets.saveUser (name))
            safe->refreshPresetList();
    }), true);
}

void VocalDarkSideAudioProcessorEditor::confirmDelete()
{
    if (! proc.presets.isCurrentUserPreset())
        return;

    const auto name = proc.presets.getCurrentName();
    juce::Component::SafePointer<VocalDarkSideAudioProcessorEditor> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::WarningIcon)
                                      .withTitle ("Borrar preset")
                                      .withMessage (juce::String (juce::CharPointer_UTF8 ("\xc2\xbf" "Borrar el preset \"")) + name + "\"?")
                                      .withButton ("Borrar")
                                      .withButton ("Cancelar")
                                      .withAssociatedComponent (this),
                                  [safe, name] (int result)
                                  {
                                      if (result == 1 && safe != nullptr && safe->proc.presets.deleteUser (name))
                                          safe->refreshPresetList();
                                  });
}

void VocalDarkSideAudioProcessorEditor::timerCallback()
{
    grMeter.setValue (proc.getGainReductionDb());
    spreadView->refresh();
    inMeter.setPeak (proc.getInputPeak());
    outMeter.setPeak (proc.getOutputPeak());

    // Con SYNC activo manda la división; sin SYNC, el tiempo en ms
    const bool sync = proc.apvts.getRawParameterValue (dlySync)->load() > 0.5f;
    if (delayTimeKnob != nullptr && delayTimeKnob->slider.isEnabled() == sync)
    {
        delayTimeKnob->slider.setEnabled (! sync);
        delayTimeKnob->setAlpha (sync ? 0.45f : 1.0f);
        divisionCell->box.setEnabled (sync);
        divisionCell->box.setAlpha (sync ? 1.0f : 0.45f);
    }

    // Si el host o los botones cambiaron el preset, reflejarlo
    const auto current = proc.presets.getCurrentName();
    if (current != shownPreset)
    {
        shownPreset = current;
        const int idx = proc.presets.getCurrentIndex();
        if (idx >= 0) presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
        else          presetBox.setText (current, juce::dontSendNotification);
        notesLabel.setText (proc.presets.getCurrentNotes(), juce::dontSendNotification);
        deleteButton.setEnabled (proc.presets.isCurrentUserPreset());
    }
}

//==============================================================================
void VocalDarkSideAudioProcessorEditor::paint (juce::Graphics& g)
{
    // El isotipo, los haces y el nombre los dibuja PrismHeader
    g.fillAll (Theme::bg);

    g.setColour (Theme::textDim.withAlpha (0.6f));
    g.setFont (juce::FontOptions (10.5f));
    g.drawText ("VocalDarkSide " JucePlugin_VersionString "  -  jjrc.dev", getLocalBounds().removeFromBottom (18).reduced (16, 0),
                juce::Justification::centredRight);
}

void VocalDarkSideAudioProcessorEditor::resized()
{
    // Cabecera: navegador de presets al centro, entrada/salida a la derecha
    prism.setBounds (0, 0, getWidth(), headerH);

    auto header = juce::Rectangle<int> (PrismHeader::brandRight + 6, 16, 470, 30);
    prevButton.setBounds (header.removeFromLeft (30));
    header.removeFromLeft (6);
    deleteButton.setBounds (header.removeFromRight (74));
    header.removeFromRight (6);
    saveButton.setBounds (header.removeFromRight (80));
    header.removeFromRight (6);
    nextButton.setBounds (header.removeFromRight (30));
    header.removeFromRight (6);
    presetBox.setBounds (header);
    notesLabel.setBounds (PrismHeader::brandRight + 6, 50, 540, 22);

    const int right = getWidth() - 16;
    outMeter.setBounds (right - 10, 12, 10, 64);
    outKnob->setBounds (right - 82, 2, 70, 80);
    inMeter.setBounds (right - 98, 12, 10, 64);
    inKnob->setBounds (right - 170, 2, 70, 80);

    // Módulos, en orden de la cadena, dentro de la franja con scroll horizontal.
    // Para agregar un módulo: declarar su Section, sumarlo a la lista del constructor y aquí.
    modulesView.setBounds (0, headerH, getWidth(), getHeight() - headerH - footerH);
    const int h = modulesView.getHeight() - 4 - scrollBarH - 4;
    int x = 14;
    auto place = [&] (Section& s, int w) { s.setBounds (x, 4, w, h); x += w + 10; };
    place (conSection, 128);
    place (eqSection, 336);
    place (compSection, 208);
    place (tapeSection, 144);
    place (chrSection, 144);
    place (dblSection, 144);
    place (dlySection, 232);
    place (revSection, 208);
    modulesContent.setSize (juce::jmax (x - 10 + 14, modulesView.getWidth()), modulesView.getHeight() - scrollBarH);
}
