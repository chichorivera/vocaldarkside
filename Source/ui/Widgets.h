#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DarkSideLookAndFeel.h"
#include "Hardware.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Perilla con nombre arriba y valor abajo, enlazada a un parámetro
class Knob : public juce::Component
{
public:
    Knob (APVTS& state, const juce::String& paramId, const juce::String& title, juce::Colour accent)
    {
        name.setText (title.toUpperCase(), juce::dontSendNotification);
        name.setJustificationType (juce::Justification::centred);
        name.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        name.setColour (juce::Label::textColourId, Theme::textDim);
        name.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (name);

        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        slider.setMouseDragSensitivity (180);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        slider.setColour (juce::Slider::textBoxTextColourId, Theme::textDim);
        addAndMakeVisible (slider);

        attachment = std::make_unique<APVTS::SliderAttachment> (state, paramId, slider);
        slider.setDoubleClickReturnValue (true, state.getParameter (paramId)->convertFrom0to1 (
                                                    state.getParameter (paramId)->getDefaultValue()));
    }

    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds (r.removeFromTop (14));
        slider.setBounds (r);
    }

    juce::Slider slider;
    juce::Label name;

private:
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

// Interruptor con LED, enlazado a un parámetro booleano
class Toggle : public juce::ToggleButton
{
public:
    Toggle (APVTS& state, const juce::String& paramId, const juce::String& text, juce::Colour accent)
        : juce::ToggleButton (text)
    {
        setColour (juce::ToggleButton::tickColourId, accent);
        attachment = std::make_unique<APVTS::ButtonAttachment> (state, paramId, *this);
    }

private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// Celda del delay: división rítmica + interruptor de sincronía al tempo del host
class DivisionCell : public juce::Component
{
public:
    DivisionCell (APVTS& state, const char* divId, const char* syncId, juce::Colour accent)
        : sync (state, syncId, "SYNC", accent)
    {
        label.setText ("NOTE", juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        label.setColour (juce::Label::textColourId, Theme::textDim);
        addAndMakeVisible (label);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (divId)))
            box.addItemList (choice->choices, 1);
        boxAttachment = std::make_unique<APVTS::ComboBoxAttachment> (state, divId, box);
        addAndMakeVisible (box);
        addAndMakeVisible (sync);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        r.removeFromTop (8);
        box.setBounds (r.removeFromTop (24).reduced (2, 0));
        r.removeFromTop (10);
        sync.setBounds (r.removeFromTop (20).withSizeKeepingCentre (62, 20));
    }

    juce::ComboBox box;

private:
    juce::Label label;
    Toggle sync;
    std::unique_ptr<APVTS::ComboBoxAttachment> boxAttachment;
};

// Módulo de hardware: placa frontal con textura, tornillos, isotipo, nombre serigrafiado, franja del
// color del haz, lámpara de encendido y una grilla para los controles
class Section : public juce::Component
{
public:
    Section (const juce::String& t, juce::Colour c, int columns, int rows)
        : title (t), accent (c), cols (columns), numRows (rows) {}

    void setFace (const Faceplate& f) { face = f; texture = {}; applyFace (*this); repaint(); }
    const Faceplate& getFace() const { return face; }

    void setPowerToggle (juce::Component* t)
    {
        power = t;
        t->getProperties().set ("lamp", true);
        addAndMakeVisible (t);
    }

    void add (juce::Component* comp, int col, int row, int colSpan = 1, int rowSpan = 1)
    {
        cells.push_back ({ comp, col, row, colSpan, rowSpan });
        addAndMakeVisible (comp);
        applyFace (*comp);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (face.plate);
        g.fillRoundedRectangle (r, 3.0f);
        if (texture.isNull() || texture.getWidth() != getWidth() || texture.getHeight() != getHeight())
            texture = Hardware::makeTexture (getWidth(), getHeight(), face.finish, face.plate);
        g.drawImageAt (texture, 0, 0);

        // Bisel: luz arriba e izquierda, sombra abajo y derecha
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawLine (1.5f, 1.0f, r.getWidth() - 1.5f, 1.0f, 1.0f);
        g.drawLine (1.0f, 1.5f, 1.0f, r.getHeight() - 1.5f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawLine (1.5f, r.getHeight() - 0.5f, r.getWidth() - 1.5f, r.getHeight() - 0.5f, 1.0f);
        g.drawLine (r.getWidth() - 0.5f, 1.5f, r.getWidth() - 0.5f, r.getHeight() - 1.5f, 1.0f);

        // Tornillos en las cuatro esquinas
        const float sr = 3.6f;
        Hardware::drawScrew (g, 9.0f, 9.0f, sr, 0.6f);
        Hardware::drawScrew (g, r.getWidth() - 9.0f, 9.0f, sr, 2.1f);
        Hardware::drawScrew (g, 9.0f, r.getHeight() - 9.0f, sr, 1.2f);
        Hardware::drawScrew (g, r.getWidth() - 9.0f, r.getHeight() - 9.0f, sr, 0.2f);

        // Isotipo + nombre serigrafiado
        Hardware::drawPrismMark (g, 12.0f, 21.0f, 11.0f, face.ink);
        g.setFont (Theme::brandFont (14.0f).withExtraKerningFactor (0.08f));
        g.setColour (face.plate.getPerceivedBrightness() > 0.5f ? juce::Colours::white.withAlpha (0.35f)
                                                                : juce::Colours::black.withAlpha (0.5f));
        g.drawFittedText (title, 29, 19, getWidth() - 62, 18, juce::Justification::centredLeft, 1, 0.8f);
        g.setColour (face.ink);
        g.drawFittedText (title, 28, 18, getWidth() - 62, 18, juce::Justification::centredLeft, 1, 0.8f);

        // Franja del color del haz
        g.setColour (accent);
        g.fillRect (12.0f, 40.0f, r.getWidth() - 24.0f, 2.0f);
    }

    void resized() override
    {
        if (power != nullptr)
            power->setBounds (getWidth() - 32, 15, 22, 22);

        auto area = getLocalBounds().reduced (8).withTrimmedTop (40).withTrimmedBottom (8);
        const float cw = area.getWidth() / (float) cols;
        const float rh = area.getHeight() / (float) numRows;

        for (auto& c : cells)
            c.comp->setBounds (juce::Rectangle<float> (area.getX() + c.col * cw, area.getY() + c.row * rh,
                                                       cw * c.colSpan, rh * c.rowSpan).toNearestInt().reduced (2));
    }

    juce::Colour accent;

private:
    // Pinta textos, escalas y perillas de los controles con la serigrafía de la placa
    void applyFace (juce::Component& c)
    {
        c.setColour (Theme::inkColourId, face.ink);
        if (auto* l = dynamic_cast<juce::Label*> (&c))
            l->setColour (juce::Label::textColourId, face.ink);
        if (auto* t = dynamic_cast<juce::ToggleButton*> (&c))
        {
            t->setColour (juce::ToggleButton::textColourId, face.ink);
            t->setColour (juce::ToggleButton::tickColourId, accent);
        }
        if (auto* s = dynamic_cast<juce::Slider*> (&c))
        {
            s->getProperties().set ("knobStyle", (int) face.knob);
            s->setColour (juce::Slider::rotarySliderFillColourId,
                          (bool) s->getProperties().getWithDefault ("ownCap", false)
                              ? s->findColour (juce::Slider::rotarySliderFillColourId) : face.knobCap);
            s->setColour (juce::Slider::thumbColourId, face.pointer);
            s->setColour (juce::Slider::rotarySliderOutlineColourId, face.ink);
            s->setColour (juce::Slider::textBoxTextColourId, face.ink.withAlpha (0.8f));
        }
        for (auto* child : c.getChildren())
            applyFace (*child);
    }

    struct Cell { juce::Component* comp; int col, row, colSpan, rowSpan; };
    juce::String title;
    int cols, numRows;
    juce::Component* power = nullptr;
    std::vector<Cell> cells;
    Faceplate face;
    juce::Image texture;
};

// Medidor de reducción de ganancia (horizontal, 0 a -24 dB)
class GainReductionMeter : public juce::Component
{
public:
    void setValue (float grDb)
    {
        // Caída rápida, retorno lento para que se lea bien
        const float v = juce::jlimit (0.0f, 24.0f, -grDb);
        shown = v > shown ? v : shown * 0.85f + v * 0.15f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (4.0f);
        g.setColour (Theme::textDim);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText ("GAIN REDUCTION", r.removeFromTop (14.0f), juce::Justification::centred);

        auto bar = r.removeFromTop (12.0f).reduced (2.0f, 0.0f);
        g.setColour (Theme::track);
        g.fillRoundedRectangle (bar, 3.0f);

        const float frac = shown / 24.0f;
        g.setColour (Theme::comp);
        g.fillRoundedRectangle (bar.withLeft (bar.getRight() - bar.getWidth() * frac), 3.0f);

        // Marcas cada 6 dB
        g.setColour (Theme::bg.withAlpha (0.8f));
        for (int db = 6; db < 24; db += 6)
        {
            const float x = bar.getRight() - bar.getWidth() * (db / 24.0f);
            g.drawVerticalLine ((int) x, bar.getY(), bar.getBottom());
        }

        g.setColour (Theme::text);
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("-" + juce::String (shown, 1) + " dB", r.removeFromTop (18.0f), juce::Justification::centred);
    }

private:
    float shown = 0.0f;
};

// Medidor de nivel vertical simple
class LevelMeter : public juce::Component
{
public:
    void setPeak (float linear)
    {
        const float db = juce::Decibels::gainToDecibels (linear, -60.0f);
        level = db > level ? db : level - 1.2f;
        level = juce::jmax (level, -60.0f);
        if (linear >= 1.0f) clipHold = 40;
        else if (clipHold > 0) --clipHold;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto clip = r.removeFromTop (5.0f);
        g.setColour (clipHold > 0 ? juce::Colour (0xffe05050) : Theme::track);
        g.fillRoundedRectangle (clip, 2.0f);
        r.removeFromTop (2.0f);

        g.setColour (Theme::track);
        g.fillRoundedRectangle (r, 3.0f);
        const float frac = juce::jmap (level, -60.0f, 0.0f, 0.0f, 1.0f);
        auto fill = r.withTop (r.getBottom() - r.getHeight() * frac);
        g.setGradientFill (juce::ColourGradient (Theme::green, 0.0f, r.getBottom(),
                                                 Theme::orange, 0.0f, r.getY(), false));
        g.fillRoundedRectangle (fill, 3.0f);
    }

private:
    float level = -60.0f;
    int clipHold = 0;
};

// Posición estéreo del doubler: la voz original al centro y las dos voces dobladas a cada lado,
// según la separación. Con separación 0 (o el módulo apagado) no aparece ninguna voz extra.
class StereoSpreadView : public juce::Component, public juce::SettableTooltipClient
{
public:
    // Se puede arrastrar: la distancia al centro fija la Separación (doble clic vuelve al valor por defecto)
    StereoSpreadView (APVTS& state, const char* onId, const char* sepId, juce::Colour c)
        : enabled (state.getRawParameterValue (onId)), separation (state.getRawParameterValue (sepId)), accent (c),
          sepParam (*state.getParameter (sepId)),
          attachment (sepParam, [this] (float) { refresh(); })
    {
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
        setTooltip ("Arrastra para abrir o cerrar las voces");
    }

    void mouseDown (const juce::MouseEvent& e) override { attachment.beginGesture(); setFromX (e.position.x); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromX (e.position.x); }
    void mouseUp (const juce::MouseEvent&) override     { attachment.endGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        attachment.setValueAsCompleteGesture (sepParam.convertFrom0to1 (sepParam.getDefaultValue()));
    }

    void refresh()
    {
        const float on = enabled->load(), sep = separation->load();
        if (on != shownOn || sep != shownSep) { shownOn = on; shownSep = sep; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (6.0f, 4.0f);
        const auto ink = findColour (Theme::inkColourId, true);
        g.setColour (ink);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText ("STEREO", r.removeFromTop (14.0f), juce::Justification::centred);

        auto line = r.removeFromTop (22.0f);
        const float y = line.getCentreY();
        const auto [left, right] = trackRange();
        const float mid = (left + right) * 0.5f;
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText ("L", juce::Rectangle<float> (line.getX(), y - 7.0f, 10.0f, 14.0f), juce::Justification::centred);
        g.drawText ("R", juce::Rectangle<float> (line.getRight() - 10.0f, y - 7.0f, 10.0f, 14.0f), juce::Justification::centred);
        // Ventana tipo display donde se ven las voces
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (left - 8.0f, y - 9.0f, right - left + 16.0f, 18.0f, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.15f));
        g.fillRect (left, y - 0.5f, right - left, 1.0f);

        // Voz original
        g.setColour (Theme::light);
        g.fillEllipse (mid - 4.0f, y - 4.0f, 8.0f, 8.0f);

        // Voces dobladas: aparecen en el primer cuarto del recorrido y se abren hasta los extremos
        const float sep = juce::jlimit (0.0f, 1.0f, shownSep / 100.0f);
        const float amount = shownOn > 0.5f ? juce::jmin (1.0f, sep / 0.25f) : 0.0f;
        const float half = (right - left) * 0.5f;
        for (float side : { -1.0f, 1.0f })
        {
            const float x = mid + side * sep * half;
            if (amount > 0.0f)
            {
                g.setColour (accent.withAlpha (juce::jmax (0.35f, amount)));
                g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
            }
            else if (sep > 0.0f)
            {
                // Apagado o casi sin separación: solo el contorno, para ver dónde quedarán las voces
                g.setColour (accent.withAlpha (0.45f));
                g.drawEllipse (x - 4.5f, y - 4.5f, 9.0f, 9.0f, 1.2f);
            }
        }

        g.setColour (ink);
        g.setFont (juce::FontOptions (12.0f));
        const juce::String label = shownOn <= 0.5f ? juce::String ("apagado")
                                 : amount <= 0.0f ? juce::String ("sin doblar")
                                 : sep >= 0.995f ? juce::String ("L / R")
                                                 : juce::String (juce::roundToInt (sep * 100.0f)) + " %";
        g.drawText (label, r.removeFromTop (18.0f), juce::Justification::centred);
    }

private:
    std::pair<float, float> trackRange() const
    {
        const auto r = getLocalBounds().toFloat().reduced (6.0f, 4.0f);
        return { r.getX() + 20.0f, r.getRight() - 20.0f };
    }

    void setFromX (float x)
    {
        const auto [left, right] = trackRange();
        const float mid = (left + right) * 0.5f, half = juce::jmax (1.0f, (right - left) * 0.5f);
        const float sep = juce::jlimit (0.0f, 100.0f, std::abs (x - mid) / half * 100.0f);
        attachment.setValueAsPartOfGesture (sep);
    }

    std::atomic<float>* enabled;
    std::atomic<float>* separation;
    juce::Colour accent;
    juce::RangedAudioParameter& sepParam;
    juce::ParameterAttachment attachment;
    float shownOn = -1.0f, shownSep = -1.0f;
};

// Selector de opciones con botones (por ejemplo la velocidad de la cinta), enlazado a un parámetro de
// tipo choice
class ChoiceButtons : public juce::Component
{
public:
    ChoiceButtons (APVTS& state, const char* paramId, const juce::String& title, juce::Colour accent)
    {
        label.setText (title, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        label.setColour (juce::Label::textColourId, Theme::textDim);
        addAndMakeVisible (label);

        auto* param = state.getParameter (paramId);
        const auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param);
        jassert (choice != nullptr);

        for (int i = 0; i < choice->choices.size(); ++i)
        {
            auto* b = buttons.add (new juce::TextButton (choice->choices[i]));
            b->setClickingTogglesState (false);
            b->setColour (juce::TextButton::buttonOnColourId, accent.withAlpha (0.35f));
            b->setColour (juce::TextButton::textColourOnId, Theme::text);
            b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                                  | (i < choice->choices.size() - 1 ? juce::Button::ConnectedOnRight : 0));
            b->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); };
            addAndMakeVisible (b);
        }

        attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v)
        {
            const int sel = juce::roundToInt (v);
            for (int i = 0; i < buttons.size(); ++i)
                buttons[i]->setToggleState (i == sel, juce::dontSendNotification);
        });
        attachment->sendInitialUpdate();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (14));
        r.removeFromTop (8);
        auto row = r.removeFromTop (24).withSizeKeepingCentre (juce::jmin (r.getWidth(), 120), 24);
        const int w = row.getWidth() / juce::jmax (1, buttons.size());
        for (auto* b : buttons)
            b->setBounds (row.removeFromLeft (w));
    }

private:
    juce::Label label;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};
