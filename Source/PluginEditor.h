#pragma once
#include "PluginProcessor.h"
#include "ui/DarkSideLookAndFeel.h"
#include "ui/Widgets.h"
#include "ui/PrismHeader.h"

class VocalDarkSideAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalDarkSideAudioProcessorEditor (VocalDarkSideAudioProcessor&);
    ~VocalDarkSideAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetList();
    void showSaveDialog();
    void confirmDelete();

    Knob* knob (Section& s, const char* id, const juce::String& title, int col, int row);

    VocalDarkSideAudioProcessor& proc;
    DarkSideLookAndFeel lnf;

    // Cabecera
    PrismHeader prism;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "GUARDAR" }, deleteButton { "BORRAR" };
    juce::Label notesLabel;
    std::unique_ptr<Knob> inKnob, outKnob;
    LevelMeter inMeter, outMeter;

    // Secciones
    Section conSection { "CONSOLE", Theme::console, 1, 4 };
    Section eqSection  { "EQ", Theme::eq, 5, 3 };
    Section compSection { "COMPRESSOR", Theme::comp, 3, 4 };
    Section tapeSection { "TAPE", Theme::tape, 2, 4 };
    Section chrSection { "SAT / ADT", Theme::chr, 2, 3 };
    Section dblSection { "DOUBLER", Theme::doubler, 2, 3 };
    Section dlySection { "ECHO", Theme::delay, 3, 3 };
    Section revSection { "PLATE", Theme::reverb, 3, 3 };

    std::vector<std::unique_ptr<juce::Component>> owned;
    Knob* delayTimeKnob = nullptr;
    DivisionCell* divisionCell = nullptr;
    VuMeter conVu { VuMeter::Mode::level, "OUTPUT" };
    std::array<Faceplate, 3> compFaces;
    int shownCompStyle = 0;
    VuMeter compVu { VuMeter::Mode::gainReduction, "GAIN REDUCTION" };
    TapeReels reels;
    uint32_t lastBlockCount = 0;
    std::unique_ptr<StereoSpreadView> spreadView;
    juce::TooltipWindow tooltips { this, 700 };

    juce::String shownPreset;

    // Los módulos van en una franja con scroll horizontal: así caben todos los que se agreguen.
    // El contenido se declara antes que el Viewport para que se destruya después.
    RackPanel modulesContent;
    juce::Viewport modulesView;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalDarkSideAudioProcessorEditor)
};
