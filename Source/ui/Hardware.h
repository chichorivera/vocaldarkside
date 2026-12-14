#pragma once
#include "DarkSideLookAndFeel.h"
#include <cmath>

// Piezas "de hardware" de la interfaz: placas frontales, medidores VU de aguja y bobinas de cinta.

// Aspecto de la placa frontal de un módulo
struct Faceplate
{
    enum class Finish { enamel, brushed, anodized };
    enum class KnobStyle { skirt, chicken, cap };

    juce::Colour plate { 0xff1a1a1d };   // color de la placa
    juce::Colour ink { 0xffe8e8e8 };     // serigrafía (textos y escalas)
    Finish finish = Finish::anodized;
    KnobStyle knob = KnobStyle::skirt;
    juce::Colour knobCap { 0xff1c1c1c }; // tapa o cuerpo de la perilla
    juce::Colour pointer { 0xfff4f4f4 }; // raya indicadora de la perilla
};

namespace Hardware
{
    // Textura de la placa (se calcula una vez por tamaño): grano del esmalte, cepillado del aluminio o
    // anodizado, con una luz suave desde arriba
    inline juce::Image makeTexture (int w, int h, Faceplate::Finish finish, juce::Colour plate)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
        juce::Graphics g (img);
        juce::Random rng (w * 7919 + h);
        const bool light = plate.getPerceivedBrightness() > 0.5f;

        if (finish == Faceplate::Finish::brushed)
        {
            for (int x = 0; x < w; ++x)
            {
                const float a = 0.015f + rng.nextFloat() * 0.06f;
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (a));
                g.drawVerticalLine (x, 0.0f, (float) h);
            }
        }
        else
        {
            const int dots = w * h / (finish == Faceplate::Finish::enamel ? 9 : 14);
            for (int i = 0; i < dots; ++i)
            {
                const float a = 0.02f + rng.nextFloat() * (finish == Faceplate::Finish::enamel ? 0.05f : 0.03f);
                g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (a));
                g.fillRect (rng.nextInt (w), rng.nextInt (h), 1, 1);
            }
        }

        // Luz cenital y sombra abajo
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (light ? 0.16f : 0.07f), 0.0f, 0.0f,
                                                 juce::Colours::black.withAlpha (light ? 0.10f : 0.22f), 0.0f, (float) h, false));
        g.fillRect (0, 0, w, h);
        return img;
    }

    inline void drawScrew (juce::Graphics& g, float cx, float cy, float r, float angle)
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (cx - r - 0.5f, cy - r + 0.8f, (r + 0.5f) * 2.0f, (r + 0.5f) * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9d9d9), cx - r, cy - r,
                                                 juce::Colour (0xff6d6d6d), cx + r, cy + r, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        juce::Path slot;
        slot.addRectangle (-r * 0.75f, -0.6f, r * 1.5f, 1.2f);
        g.setColour (juce::Colour (0xff3a3a3a));
        g.fillPath (slot, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    // Isotipo chico (prisma) para la placa de cada módulo
    inline void drawPrismMark (juce::Graphics& g, float x, float y, float size, juce::Colour ink)
    {
        juce::Path p;
        p.addTriangle (x + size * 0.5f, y, x, y + size * 0.88f, x + size, y + size * 0.88f);
        g.setColour (ink);
        g.strokePath (p, juce::PathStrokeType (1.3f, juce::PathStrokeType::mitered));
    }
}

//==============================================================================
// Medidor VU de aguja. Modo nivel (0 VU = -18 dBFS RMS) o modo reducción de ganancia (la aguja descansa
// en 0 y baja hacia la izquierda al comprimir).
class VuMeter : public juce::Component
{
public:
    enum class Mode { level, gainReduction };

    explicit VuMeter (Mode m, juce::String caption) : mode (m), label (std::move (caption)) {}

    // Llamar en cada cuadro de la interfaz con el valor actual (dBFS RMS en modo nivel, dB de reducción
    // en modo GR) y el tiempo transcurrido
    void update (float value, float dtSeconds)
    {
        const float target = mode == Mode::level ? positionForVu (value + 18.0f)
                                                 : positionForVu (-juce::jlimit (0.0f, 20.0f, value));
        // Balística de VU: integra en unos 300 ms
        const float coeff = 1.0f - std::exp (-dtSeconds / 0.065f);
        needle += (target - needle) * coeff;
        lampOn = mode == Mode::level && value + 18.0f > 2.0f ? 12 : juce::jmax (0, lampOn - 1);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (2.0f);
        const float aspect = 1.55f;   // ancho / alto de la ventana del VU
        auto box = bounds.withSizeKeepingCentre (juce::jmin (bounds.getWidth(), bounds.getHeight() * aspect),
                                                 juce::jmin (bounds.getHeight(), bounds.getWidth() / aspect));

        // Marco
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (box.translated (0.0f, 1.5f), 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3a), box.getX(), box.getY(),
                                                 juce::Colour (0xff111111), box.getX(), box.getBottom(), false));
        g.fillRoundedRectangle (box, 4.0f);

        // Cara del instrumento (crema, iluminada desde abajo como un VU con lámpara)
        auto face = box.reduced (4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6e7b8), face.getCentreX(), face.getBottom(),
                                                 juce::Colour (0xffd9c58c), face.getCentreX(), face.getY(), true));
        g.fillRoundedRectangle (face, 2.5f);

        // El pivote queda un poco debajo de la cara: la escala ocupa la mitad de arriba
        const juce::Point<float> pivot { face.getCentreX(), face.getBottom() + face.getHeight() * 0.12f };
        const float radius = face.getHeight() * 0.98f;
        const float a0 = -0.72f, a1 = 0.72f;   // recorrido de la aguja en radianes

        g.saveState();
        g.reduceClipRegion (face.toNearestInt());

        // Escala
        const juce::Colour ink (0xff231f17), red (0xffc0262b);
        juce::Path arc, redArc;
        arc.addCentredArc (pivot.x, pivot.y, radius * 0.78f, radius * 0.78f, 0.0f, a0, a1, true);
        g.setColour (ink);
        g.strokePath (arc, juce::PathStrokeType (1.0f));
        const float redStart = a0 + (a1 - a0) * positionForVu (0.0f);
        redArc.addCentredArc (pivot.x, pivot.y, radius * 0.80f, radius * 0.80f, 0.0f, redStart, a1, true);
        g.setColour (red);
        g.strokePath (redArc, juce::PathStrokeType (3.0f));

        static constexpr float marks[] { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f };
        const float fontSize = juce::jlimit (7.0f, 10.0f, face.getHeight() * 0.13f);
        g.setFont (juce::FontOptions (fontSize, juce::Font::bold));
        for (float m : marks)
        {
            const float a = a0 + (a1 - a0) * positionForVu (m);
            const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
            const bool major = m == -20.0f || m == -10.0f || m == -5.0f || m == 0.0f || (m == 3.0f && mode == Mode::level);
            g.setColour (m > 0.0f ? red : ink);
            g.drawLine (juce::Line<float> (pivot + dir * (radius * 0.78f), pivot + dir * (radius * (major ? 0.86f : 0.83f))), 1.0f);
            if (major)
            {
                const auto t = pivot + dir * (radius * 0.95f);
                const juce::String text = mode == Mode::gainReduction ? juce::String ((int) -m)
                                                                      : (m > 0 ? "+" : "") + juce::String ((int) m);
                if (mode == Mode::level || m <= 0.0f)
                    g.drawText (text, juce::Rectangle<float> (t.x - 12.0f, t.y - 6.0f, 24.0f, 12.0f), juce::Justification::centred);
            }
        }

        g.setColour (ink);
        g.setFont (juce::FontOptions (fontSize * 1.3f, juce::Font::bold));
        g.drawText (mode == Mode::level ? "VU" : "GR", face.withTrimmedTop (face.getHeight() * 0.50f).withHeight (fontSize * 1.6f),
                    juce::Justification::centred);
        g.setFont (juce::FontOptions (fontSize * 0.85f));
        g.setColour (ink.withAlpha (0.75f));
        g.drawText (label, face.withTrimmedTop (face.getHeight() * 0.70f).withHeight (fontSize * 1.3f), juce::Justification::centred);

        // Aguja
        const float a = a0 + (a1 - a0) * juce::jlimit (-0.03f, 1.03f, needle);
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawLine (juce::Line<float> (pivot + dir * (radius * 0.12f) + juce::Point<float> (2.0f, 2.0f),
                                       pivot + dir * (radius * 0.88f) + juce::Point<float> (2.0f, 2.0f)), 1.4f);
        g.setColour (juce::Colour (0xff1a1a1a));
        g.drawLine (juce::Line<float> (pivot + dir * (radius * 0.12f), pivot + dir * (radius * 0.88f)), 1.3f);

        // Tapa del pivote (media luna oscura abajo al centro)
        const float capR = face.getHeight() * 0.22f;
        g.setColour (juce::Colour (0xff1c1c1c));
        g.fillEllipse (pivot.x - capR, pivot.y - capR, capR * 2.0f, capR * 2.0f);
        g.restoreState();

        // Reflejo del vidrio
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), face.getX(), face.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), face.getX(), face.getCentreY(), false));
        g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.45f), 2.5f);

        // Lámpara de pico (solo en modo nivel)
        if (mode == Mode::level)
        {
            const float lr = juce::jmax (2.5f, face.getHeight() * 0.05f);
            const auto lc = juce::Point<float> (face.getRight() - lr * 2.6f, face.getBottom() - face.getHeight() * 0.08f);
            g.setColour (lampOn > 0 ? juce::Colour (0xffff4a3a) : juce::Colour (0xff4a1612));
            g.fillEllipse (lc.x - lr, lc.y - lr, lr * 2.0f, lr * 2.0f);
        }
    }

private:
    // Posición de 0 a 1 en la escala VU (lineal en tensión, como un VU real)
    static float positionForVu (float vu)
    {
        const float lo = std::pow (10.0f, -20.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f);
        const float v = std::pow (10.0f, juce::jlimit (-40.0f, 6.0f, vu) / 20.0f);
        return (v - lo) / (hi - lo);
    }

    Mode mode;
    juce::String label;
    float needle = 0.0f;
    int lampOn = 0;
};

//==============================================================================
// Dos bobinas que giran mientras la cinta corre; más rápido a mayor velocidad (ips)
class TapeReels : public juce::Component
{
public:
    void update (bool running, float ips, float dtSeconds)
    {
        const float target = running ? ips / 15.0f : 0.0f;
        speed += (target - speed) * juce::jmin (1.0f, dtSeconds * 3.0f);   // arranca y frena con inercia
        angle += speed * dtSeconds * 2.4f;
        if (angle > juce::MathConstants<float>::twoPi) angle -= juce::MathConstants<float>::twoPi;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (4.0f, 2.0f);
        const float reelR = juce::jmin (r.getHeight() * 0.42f, r.getWidth() * 0.23f);
        const juce::Point<float> left { r.getX() + reelR + 2.0f, r.getY() + reelR + 2.0f };
        const juce::Point<float> right { r.getRight() - reelR - 2.0f, left.y };
        const juce::Point<float> head { r.getCentreX(), r.getBottom() - 6.0f };

        // Cinta: de bobina a bobina pasando por el cabezal
        const float tapeR = reelR * 0.72f;
        juce::Path tape;
        tape.startNewSubPath (left.x - tapeR * 0.2f, left.y + tapeR);
        tape.lineTo (head.x - 8.0f, head.y);
        tape.lineTo (head.x + 8.0f, head.y);
        tape.lineTo (right.x + tapeR * 0.2f, right.y + tapeR);
        g.setColour (juce::Colour (0xff3b2a1d));
        g.strokePath (tape, juce::PathStrokeType (2.0f));

        // Cabezal
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcfcfcf), head.x, head.y - 4.0f,
                                                 juce::Colour (0xff6a6a6a), head.x, head.y + 6.0f, false));
        g.fillRoundedRectangle (head.x - 7.0f, head.y - 1.0f, 14.0f, 7.0f, 2.0f);

        drawReel (g, left, reelR, tapeR, angle);
        drawReel (g, right, reelR, reelR * 0.48f, angle * 1.3f);
    }

private:
    static void drawReel (juce::Graphics& g, juce::Point<float> c, float r, float tapeR, float angle)
    {
        // Cinta enrollada
        g.setColour (juce::Colour (0xff2b1e15));
        g.fillEllipse (c.x - tapeR, c.y - tapeR, tapeR * 2.0f, tapeR * 2.0f);

        // Carrete de metal con tres ventanas
        juce::Path flange;
        flange.addEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        for (int i = 0; i < 3; ++i)
        {
            const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
            juce::Path window;
            window.addPieSegment (c.x - r * 0.82f, c.y - r * 0.82f, r * 1.64f, r * 1.64f, a - 0.55f, a + 0.55f, 0.42f);
            flange.addPath (window);
        }
        flange.setUsingNonZeroWinding (false);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillPath (flange, juce::AffineTransform::translation (0.0f, 1.5f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e6e6), c.x - r, c.y - r,
                                                 juce::Colour (0xff7d7d7d), c.x + r, c.y + r, false));
        g.fillPath (flange);
        g.setColour (juce::Colour (0xff4a4a4a));
        g.strokePath (flange, juce::PathStrokeType (0.8f));

        // Eje
        g.setColour (juce::Colour (0xff2a2a2a));
        g.fillEllipse (c.x - r * 0.16f, c.y - r * 0.16f, r * 0.32f, r * 0.32f);
    }

    float speed = 0.0f, angle = 0.0f;
};

//==============================================================================
// Fondo de la franja de módulos: un rack oscuro con rieles arriba y abajo
class RackPanel : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff060607));
        for (float y : { 0.0f, (float) getHeight() - 3.0f })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c30), 0.0f, y,
                                                     juce::Colour (0xff141416), 0.0f, y + 3.0f, false));
            g.fillRect (0.0f, y, (float) getWidth(), 3.0f);
        }
    }
};
