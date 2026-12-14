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

    // Color de la serigrafía de la placa del módulo; los controles lo heredan de su sección
    inline constexpr int inkColourId = 0x7a1f0001;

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

    // Perillas de hardware. Estilo por propiedad "knobStyle" del slider: 0 = faldón moleteado,
    // 1 = pico de gallo (bakelita), 2 = tapa de color. Colores: rotarySliderFillColourId = tapa o cuerpo,
    // thumbColourId = raya indicadora, rotarySliderOutlineColourId = escala serigrafiada en la placa.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const int style = (int) s.getProperties().getWithDefault ("knobStyle", 0);
        const auto cap = s.findColour (juce::Slider::rotarySliderFillColourId);
        const auto pointerColour = s.findColour (juce::Slider::thumbColourId);
        const auto ink = s.findColour (juce::Slider::rotarySliderOutlineColourId);
        const float alpha = s.isEnabled() ? 1.0f : 0.45f;

        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        // Escala impresa: 11 marcas, la primera, la del medio y la última más largas
        g.setColour (ink.withAlpha (0.75f * alpha));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
            const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
            const bool major = i == 0 || i == 5 || i == 10;
            g.drawLine (juce::Line<float> (c + dir * (radius * (major ? 0.80f : 0.86f)), c + dir * radius), major ? 1.4f : 1.0f);
        }

        const float knobR = radius * 0.72f;

        // Sombra sobre la placa
        g.setColour (juce::Colours::black.withAlpha (0.45f * alpha));
        g.fillEllipse (c.x - knobR * 1.02f, c.y - knobR * 0.94f, knobR * 2.04f, knobR * 2.12f);

        auto shade = [&] (float r, juce::Colour col, float lightAmt)
        {
            g.setGradientFill (juce::ColourGradient (col.brighter (lightAmt).withMultipliedAlpha (alpha), c.x - r * 0.6f, c.y - r * 0.8f,
                                                     col.darker (0.6f).withMultipliedAlpha (alpha), c.x + r * 0.5f, c.y + r, false));
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        };

        if (style == 1)   // pico de gallo
        {
            juce::Path nose;
            nose.startNewSubPath (-knobR * 0.30f, -knobR * 0.35f);
            nose.quadraticTo (0.0f, -knobR * 1.25f, knobR * 0.30f, -knobR * 0.35f);
            nose.closeSubPath();
            const auto t = juce::AffineTransform::rotation (angle).translated (c);
            g.setColour (cap.darker (0.4f).withMultipliedAlpha (alpha));
            g.fillPath (nose, t);
            shade (knobR * 0.62f, cap, 0.45f);
            g.setColour (juce::Colours::black.withAlpha (0.4f * alpha));
            g.drawEllipse (c.x - knobR * 0.62f, c.y - knobR * 0.62f, knobR * 1.24f, knobR * 1.24f, 0.8f);
            juce::Path line;
            line.addRoundedRectangle (-0.9f, -knobR * 1.08f, 1.8f, knobR * 0.75f, 0.9f);
            g.setColour (pointerColour.withMultipliedAlpha (alpha));
            g.fillPath (line, t);
        }
        else if (style == 2)   // tapa de color
        {
            shade (knobR * 0.98f, juce::Colour (0xff1a1a1a), 0.25f);
            shade (knobR * 0.78f, cap, 0.35f);
            g.setColour (juce::Colours::white.withAlpha (0.25f * alpha));
            g.drawEllipse (c.x - knobR * 0.78f, c.y - knobR * 0.78f, knobR * 1.56f, knobR * 1.56f, 0.8f);
            juce::Path line;
            line.addRoundedRectangle (-1.1f, -knobR * 0.78f, 2.2f, knobR * 0.55f, 1.0f);
            g.setColour (pointerColour.withMultipliedAlpha (alpha));
            g.fillPath (line, juce::AffineTransform::rotation (angle).translated (c));
        }
        else   // faldón moleteado con tapa
        {
            shade (knobR, juce::Colour (0xff222222), 0.3f);
            // Moleteado del borde
            g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
            for (int i = 0; i < 40; ++i)
            {
                const float a = (float) i / 40.0f * juce::MathConstants<float>::twoPi + angle;
                const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
                g.drawLine (juce::Line<float> (c + dir * (knobR * 0.86f), c + dir * (knobR * 0.99f)), 0.8f);
            }
            shade (knobR * 0.66f, cap, 0.5f);
            g.setColour (juce::Colours::white.withAlpha (0.18f * alpha));
            g.drawEllipse (c.x - knobR * 0.66f, c.y - knobR * 0.66f, knobR * 1.32f, knobR * 1.32f, 0.8f);
            juce::Path line;
            line.addRoundedRectangle (-1.1f, -knobR * 0.98f, 2.2f, knobR * 0.62f, 1.0f);
            g.setColour (pointerColour.withMultipliedAlpha (alpha));
            g.fillPath (line, juce::AffineTransform::rotation (angle).translated (c));
        }
    }

    // Interruptores. Propiedad "lamp" = lámpara de encendido del módulo (vidrio de color que se enciende);
    // si no, palanca metálica con su texto al lado.
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        const auto accent = b.findColour (juce::ToggleButton::tickColourId);
        const auto ink = b.findColour (juce::ToggleButton::textColourId);
        const bool on = b.getToggleState();
        auto r = b.getLocalBounds().toFloat();

        if ((bool) b.getProperties().getWithDefault ("lamp", false))
        {
            const float d = juce::jmin (r.getWidth(), r.getHeight()) - 2.0f;
            auto lamp = r.withSizeKeepingCentre (d, d);
            // Bisel metálico
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd0d0d0), lamp.getX(), lamp.getY(),
                                                     juce::Colour (0xff4a4a4a), lamp.getRight(), lamp.getBottom(), false));
            g.fillEllipse (lamp);
            auto glass = lamp.reduced (d * 0.17f);
            if (on)
            {
                g.setColour (accent.withAlpha (0.35f));
                g.fillEllipse (glass.expanded (d * 0.35f));
            }
            g.setGradientFill (juce::ColourGradient ((on ? accent.brighter (0.6f) : accent.darker (2.2f)), glass.getCentreX(), glass.getY(),
                                                     (on ? accent : accent.darker (3.0f)), glass.getCentreX(), glass.getBottom(), false));
            g.fillEllipse (glass);
            g.setColour (juce::Colours::white.withAlpha (on ? 0.7f : 0.25f));
            g.fillEllipse (glass.getX() + glass.getWidth() * 0.25f, glass.getY() + glass.getHeight() * 0.15f,
                           glass.getWidth() * 0.3f, glass.getHeight() * 0.22f);
            return;
        }

        // Palanca: tuerca y palanca hacia arriba (encendido) o abajo (apagado)
        const float nutR = juce::jmin (7.0f, r.getHeight() * 0.32f);
        const juce::Point<float> nut { r.getX() + nutR + 2.0f, r.getCentreY() };
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe0e0e0), nut.x - nutR, nut.y - nutR,
                                                 juce::Colour (0xff5a5a5a), nut.x + nutR, nut.y + nutR, false));
        g.fillEllipse (nut.x - nutR, nut.y - nutR, nutR * 2.0f, nutR * 2.0f);
        g.setColour (juce::Colour (0xff2a2a2a));
        g.fillEllipse (nut.x - nutR * 0.45f, nut.y - nutR * 0.45f, nutR * 0.9f, nutR * 0.9f);
        const float lever = nutR * 1.25f;
        const float tipY = nut.y + (on ? -lever : lever);
        g.setColour (juce::Colour (0xffbdbdbd));
        g.drawLine (nut.x, nut.y, nut.x, tipY, 2.6f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, nut.x - 2.0f, tipY - 2.0f,
                                                 juce::Colour (0xff8a8a8a), nut.x + 2.0f, tipY + 2.0f, false));
        g.fillEllipse (nut.x - 2.6f, tipY - 2.6f, 5.2f, 5.2f);
        if (on)
        {
            g.setColour (accent);
            g.fillEllipse (nut.x + nutR + 3.0f, nut.y - 2.0f, 4.0f, 4.0f);
        }

        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (ink.withAlpha (on || highlighted ? 1.0f : 0.75f));
            g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
            g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (nutR * 2.0f + 12.0f).toNearestInt(),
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
        l->setColour (juce::Label::textColourId, s.findColour (juce::Slider::textBoxTextColourId));
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::outlineWhenEditingColourId, Theme::light);
        return l;
    }
};
