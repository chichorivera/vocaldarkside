#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

// Paleta del logo de VocalDarkSide: fondo negro, trazo blanco y los seis colores del haz de luz
namespace Theme
{
    inline const juce::Colour bg        { 0xff000000 };
    inline const juce::Colour panel     { 0xff0b0b0d };
    inline const juce::Colour panelEdge { 0xff222227 };
    inline const juce::Colour text      { 0xfff4f4f4 };
    inline const juce::Colour textDim   { 0xff8c8c94 };
    inline const juce::Colour track     { 0xff222226 };
    inline const juce::Colour light     { 0xffffffff };   // acento principal: el trazo blanco del prisma

    // Espectro del logo, de arriba hacia abajo
    inline const juce::Colour red    { 0xffe32f30 };
    inline const juce::Colour orange { 0xfff47e27 };
    inline const juce::Colour yellow { 0xffffd82f };
    inline const juce::Colour green  { 0xff4ca64e };
    inline const juce::Colour blue   { 0xff3077af };
    inline const juce::Colour violet { 0xff644a93 };
    inline const std::array<juce::Colour, 6> spectrum { red, orange, yellow, green, blue, violet };

    // Un color del espectro por sección, en el orden de la cadena. La consola es la luz blanca que
    // entra al prisma; la máquina de cinta queda entre el naranja y el amarillo.
    inline const juce::Colour console = light;
    inline const juce::Colour tape    = orange.interpolatedWith (yellow, 0.5f);
    inline const juce::Colour eq      = red;
    inline const juce::Colour comp    = orange;
    inline const juce::Colour chr     = yellow;
    inline const juce::Colour doubler = green;
    inline const juce::Colour delay   = blue.brighter (0.25f);
    inline const juce::Colour reverb  = violet.brighter (0.6f);

    // Sans geométrica parecida a la del logo (Avenir Next en Mac, Segoe UI en Windows)
    inline juce::Font brandFont (float height, bool bold = true)
    {
       #if JUCE_MAC
        return juce::FontOptions ("Avenir Next", bold ? "Demi Bold" : "Medium", height);
       #elif JUCE_WINDOWS
        return juce::FontOptions ("Segoe UI", bold ? "Semibold" : "Regular", height);
       #else
        return juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain);
       #endif
    }
}

class DarkSideLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkSideLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Theme::bg);
        setColour (juce::Label::textColourId, Theme::text);
        setColour (juce::Slider::textBoxTextColourId, Theme::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, Theme::panel.brighter (0.06f));
        setColour (juce::ComboBox::outlineColourId, Theme::panelEdge);
        setColour (juce::ComboBox::textColourId, Theme::text);
        setColour (juce::ComboBox::arrowColourId, Theme::light);
        setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
        setColour (juce::PopupMenu::textColourId, Theme::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::light.withAlpha (0.2f));
        setColour (juce::PopupMenu::highlightedTextColourId, Theme::light);
        setColour (juce::PopupMenu::headerTextColourId, Theme::light);
        setColour (juce::TextButton::buttonColourId, Theme::panel.brighter (0.06f));
        setColour (juce::TextButton::buttonOnColourId, Theme::light.withAlpha (0.25f));
        setColour (juce::TextButton::textColourOffId, Theme::text);
        setColour (juce::TextButton::textColourOnId, Theme::light);
        setColour (juce::AlertWindow::backgroundColourId, Theme::panel);
        setColour (juce::AlertWindow::textColourId, Theme::text);
        setColour (juce::TextEditor::backgroundColourId, Theme::bg);
        setColour (juce::TextEditor::textColourId, Theme::text);
        setColour (juce::TextEditor::outlineColourId, Theme::panelEdge);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
        const bool enabled = s.isEnabled();
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float arcR = radius - 2.0f;
        const float lineW = juce::jmax (2.5f, radius * 0.11f);

        // Pista
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (Theme::track);
        g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Valor (los parámetros bipolares nacen del centro)
        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float fromAngle = bipolar ? startAngle + (float) s.valueToProportionOfLength (0.0) * (endAngle - startAngle)
                                        : startAngle;
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                             juce::jmin (fromAngle, angle), juce::jmax (fromAngle, angle), true);
        g.setColour (enabled ? accent : accent.withSaturation (0.0f).withAlpha (0.35f));
        g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Cuerpo de la perilla
        const float bodyR = arcR - lineW - 3.0f;
        g.setGradientFill (juce::ColourGradient (Theme::panel.brighter (0.35f), centre.x, centre.y - bodyR,
                                                 Theme::panel.darker (0.4f), centre.x, centre.y + bodyR, false));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (Theme::panelEdge.brighter (0.2f));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

        // Indicador
        juce::Path pointer;
        pointer.addRoundedRectangle (-1.25f, -bodyR + 2.0f, 2.5f, bodyR * 0.5f, 1.2f);
        g.setColour (enabled ? Theme::light : Theme::textDim);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
    }

    // Botones de encendido y toggles: LED + texto
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        const auto accent = b.findColour (juce::ToggleButton::tickColourId);
        auto r = b.getLocalBounds().toFloat();
        const float led = juce::jmin (r.getHeight() - 6.0f, 11.0f);
        auto ledR = juce::Rectangle<float> (r.getX() + 3.0f, r.getCentreY() - led * 0.5f, led, led);

        if (b.getToggleState())
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (ledR.expanded (3.0f));
            g.setColour (accent);
        }
        else
        {
            g.setColour (highlighted ? Theme::textDim : Theme::track);
        }
        g.fillEllipse (ledR);

        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (b.getToggleState() ? Theme::text : Theme::textDim);
            g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
            g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (led + 8.0f).toNearestInt(),
                              juce::Justification::centredLeft, 2, 1.0f);
        }
    }

    juce::Font getComboBoxFont (juce::ComboBox& box) override
    {
        return juce::FontOptions (box.getWidth() < 100 ? 12.0f : 13.0f);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        // En combos angostos se achica la flecha para que quepa el texto
        const int arrow = box.getWidth() < 100 ? 16 : 30;
        label.setBounds (4, 1, box.getWidth() - arrow - 2, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);

        const float aw = width < 100 ? 8.0f : 10.0f;
        const float ax = (float) width - (width < 100 ? 12.0f : 20.0f);
        juce::Path arrow;
        arrow.startNewSubPath (ax, height * 0.5f - 2.0f);
        arrow.lineTo (ax + aw * 0.5f, height * 0.5f + 2.5f);
        arrow.lineTo (ax + aw, height * 0.5f - 2.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (box.isEnabled() ? 1.0f : 0.4f));
        g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Font getPopupMenuFont() override { return juce::FontOptions (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::FontOptions (12.5f, juce::Font::bold); }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (juce::FontOptions (11.5f));
        l->setColour (juce::Label::textColourId, Theme::textDim);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::outlineWhenEditingColourId, Theme::light);
        return l;
    }
};
