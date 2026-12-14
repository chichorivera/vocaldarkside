#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme
{
    inline const juce::Colour bg        { 0xff0e1015 };
    inline const juce::Colour panel     { 0xff171a22 };
    inline const juce::Colour panelEdge { 0xff262b37 };
    inline const juce::Colour text      { 0xffe8e2d4 };
    inline const juce::Colour textDim   { 0xff8a8f9c };
    inline const juce::Colour track     { 0xff2a2f3b };
    inline const juce::Colour moon      { 0xfff1e6c8 };   // acento principal (crema)

    // Un acento por sección
    inline const juce::Colour eq     { 0xff7fb8e0 };
    inline const juce::Colour comp   { 0xffe0a35c };
    inline const juce::Colour chr    { 0xffd9786b };
    inline const juce::Colour delay  { 0xff9bd17a };
    inline const juce::Colour reverb { 0xffb39be0 };
}

class MoonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MoonLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Theme::bg);
        setColour (juce::Label::textColourId, Theme::text);
        setColour (juce::Slider::textBoxTextColourId, Theme::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::backgroundColourId, Theme::panel.brighter (0.06f));
        setColour (juce::ComboBox::outlineColourId, Theme::panelEdge);
        setColour (juce::ComboBox::textColourId, Theme::text);
        setColour (juce::ComboBox::arrowColourId, Theme::moon);
        setColour (juce::PopupMenu::backgroundColourId, Theme::panel);
        setColour (juce::PopupMenu::textColourId, Theme::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::moon.withAlpha (0.2f));
        setColour (juce::PopupMenu::highlightedTextColourId, Theme::moon);
        setColour (juce::PopupMenu::headerTextColourId, Theme::moon);
        setColour (juce::TextButton::buttonColourId, Theme::panel.brighter (0.06f));
        setColour (juce::TextButton::buttonOnColourId, Theme::moon.withAlpha (0.25f));
        setColour (juce::TextButton::textColourOffId, Theme::text);
        setColour (juce::TextButton::textColourOnId, Theme::moon);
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
        g.setColour (enabled ? Theme::moon : Theme::textDim);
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
        l->setColour (juce::Label::outlineWhenEditingColourId, Theme::moon);
        return l;
    }
};
