#pragma once
#include "DarkSideLookAndFeel.h"
#include "../dsp/ScopeTap.h"

// Cabecera animada con el isotipo de VocalDarkSide: la voz entra al prisma como una línea blanca
// y sale como seis haces de colores. Las dos dibujan una onda cuya amplitud sigue el nivel de la
// señal (entrada y salida procesada, cada 17 ms) y se desplaza hacia la derecha, como la luz que
// atraviesa el prisma.
class PrismHeader : public juce::Component, private juce::Timer
{
public:
    PrismHeader (mv::ScopeTap& input, mv::ScopeTap& output) : inTap (input), outTap (output)
    {
        setInterceptsMouseClicks (false, false);
        inHist.assign (inPoints, 0.0f);
        outHist.assign (outPoints, 0.0f);
        startTimerHz (60);
    }

    ~PrismHeader() override { stopTimer(); }

    // Trae los puntos nuevos de la FIFO (la llama el temporizador; también la herramienta de capturas)
    void update()
    {
        const bool gotIn  = pull (inTap, inHist, inLevel, inCount);
        const bool gotOut = pull (outTap, outHist, outLevel, outCount);

        // Si el host deja de procesar (transporte detenido), la onda sigue avanzando hasta quedar plana
        idleFrames = (gotIn || gotOut) ? 0 : idleFrames + 1;
        if (idleFrames > 6)
        {
            static constexpr float silence[5] {};
            shiftIn (inHist, silence, 5);
            shiftIn (outHist, silence, 5);
            inCount += 5;
            outCount += 5;
            inLevel *= 0.9f;
            outLevel *= 0.9f;
        }
    }

    // Ancho ocupado por el isotipo y el nombre; los controles de la cabecera empiezan después
    static constexpr int brandRight = 430;

    void paint (juce::Graphics& g) override
    {
        drawBeams (g);
        drawInputLine (g);
        drawPrism (g);
        drawWordmark (g);
    }

private:
    static constexpr int inPoints = 9, outPoints = 90;

    // Geometría del isotipo (coordenadas de la cabecera)
    static constexpr float apexX = 120.0f, apexY = 12.0f, baseY = 86.0f, halfBase = 42.0f;
    static constexpr float bandStartX = 330.0f, bandTopY = 93.0f, bandGap = 3.4f;

    static juce::Point<float> leftFace (float t)  { return { apexX - halfBase * t, apexY + (baseY - apexY) * t }; }
    static juce::Point<float> rightFace (float t) { return { apexX + halfBase * t, apexY + (baseY - apexY) * t }; }
    static juce::Point<float> entryPoint()        { return leftFace (0.55f); }
    static juce::Point<float> exitPoint (int i)   { return rightFace (0.50f + 0.045f * (float) i); }

    static float shape (float v)   // comprime para que la voz baja también se vea moverse
    {
        const float a = std::pow (juce::jmin (std::abs (v), 1.0f), 0.7f);
        return v < 0.0f ? -a : a;
    }

    // Onda en la posición pos (en puntos; 0 = el más nuevo): una oscilación de medio ciclo por punto
    // cuya amplitud es el pico de ese tramo. La fase va atada a la cuenta total de puntos, así la onda
    // avanza sin parpadear.
    static float waveAt (const std::vector<float>& h, uint64_t count, float pos)
    {
        pos = juce::jlimit (0.0f, (float) h.size() - 1.001f, pos);
        const int i = (int) pos;
        const float f = pos - (float) i;
        const float a = shape (std::abs (h[(size_t) i])), b = shape (std::abs (h[(size_t) i + 1]));
        const float envelope = a + f * (b - a);
        return envelope * std::cos (juce::MathConstants<float>::pi * (pos + (float) (count & 1)));
    }

    static float smoothstep (float e0, float e1, float x)
    {
        const float t = juce::jlimit (0.0f, 1.0f, (x - e0) / (e1 - e0));
        return t * t * (3.0f - 2.0f * t);
    }

    static void shiftIn (std::vector<float>& hist, const float* fresh, int k)   // fresh: del más antiguo al más nuevo
    {
        const int size = (int) hist.size();
        k = juce::jmin (k, size);
        std::move_backward (hist.begin(), hist.end() - k, hist.end());
        for (int j = 0; j < k; ++j)
            hist[(size_t) j] = fresh[k - 1 - j];
    }

    bool pull (mv::ScopeTap& tap, std::vector<float>& hist, float& level, uint64_t& count)
    {
        float fresh[mv::ScopeTap::capacity];
        const int k = tap.pull (fresh, mv::ScopeTap::capacity);
        if (k == 0)
            return false;

        const int keep = juce::jmin (k, (int) hist.size());
        const float* newest = fresh + (k - keep);
        shiftIn (hist, newest, keep);
        count += (uint64_t) k;

        float peak = 0.0f;
        for (int j = 0; j < keep; ++j)
            peak = juce::jmax (peak, std::abs (newest[j]));
        level = juce::jmax (shape (peak), level * 0.92f);
        return true;
    }

    void drawBeams (juce::Graphics& g)
    {
        const float endX = (float) getWidth() - 14.0f;
        const float amp = 8.0f;

        for (int i = 0; i < 6; ++i)
        {
            const auto start = exitPoint (i);
            const float bandY = bandTopY + bandGap * (float) i;
            const float length = endX - start.x;

            juce::Path beam;
            for (float x = start.x; x <= endX; x += 2.0f)
            {
                const float f = juce::jlimit (0.0f, 1.0f, (x - start.x) / (bandStartX - start.x));
                const float ease = 1.0f - (1.0f - f) * (1.0f - f);
                const float baseLine = start.y + (bandY - start.y) * ease;

                const float pos = (x - start.x) / length * (float) (outPoints - 1);
                const float y = baseLine - amp * smoothstep (0.0f, 110.0f, x - start.x) * waveAt (outHist, outCount, pos);

                if (x == start.x) beam.startNewSubPath (x, y);
                else              beam.lineTo (x, y);
            }

            const auto colour = Theme::spectrum[(size_t) i];
            auto fill = [&] (float alpha)
            {
                juce::ColourGradient grad (colour.withAlpha (alpha), start.x, 0.0f,
                                           colour.withAlpha (0.0f), endX, 0.0f, false);
                grad.addColour (0.7, colour.withAlpha (alpha * 0.8f));
                g.setGradientFill (grad);
            };

            fill (0.08f + 0.25f * outLevel);   // resplandor
            g.strokePath (beam, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            fill (0.80f + 0.20f * outLevel);   // núcleo
            g.strokePath (beam, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    void drawInputLine (juce::Graphics& g)
    {
        const auto end = entryPoint();
        const juce::Point<float> start { 0.0f, 74.0f };
        const float amp = 11.0f;

        juce::Path line;
        for (float x = start.x; x <= end.x; x += 1.5f)
        {
            const float u = (x - start.x) / (end.x - start.x);   // 0 = borde izquierdo, 1 = el prisma
            const float baseLine = start.y + (end.y - start.y) * u;
            const float env = smoothstep (1.0f, 0.75f, u);         // se aplana al llegar al prisma
            const float y = baseLine - amp * env * waveAt (inHist, inCount, u * (float) (inPoints - 1));
            if (x == start.x) line.startNewSubPath (x, y);
            else              line.lineTo (x, y);
        }
        line.lineTo (end);

        g.setColour (Theme::light.withAlpha (0.10f + 0.25f * inLevel));
        g.strokePath (line, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (Theme::light);
        g.strokePath (line, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawPrism (juce::Graphics& g)
    {
        // Luz blanca que atraviesa el prisma y se apaga antes de abrirse en colores
        const auto in = entryPoint();
        const auto out0 = exitPoint (0), out5 = exitPoint (5);
        juce::Path wedge;
        wedge.startNewSubPath (in);
        wedge.lineTo (out0);
        wedge.lineTo (out5);
        wedge.closeSubPath();
        g.setGradientFill (juce::ColourGradient (Theme::light.withAlpha (0.35f + 0.55f * inLevel), in.x, in.y,
                                                 Theme::light.withAlpha (0.0f), (out0.x + out5.x) * 0.5f,
                                                 (out0.y + out5.y) * 0.5f, false));
        g.fillPath (wedge);

        juce::Path prism;
        prism.addTriangle (apexX, apexY, apexX - halfBase, baseY, apexX + halfBase, baseY);
        g.setColour (Theme::light);
        g.strokePath (prism, juce::PathStrokeType (2.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::square));
    }

    void drawWordmark (juce::Graphics& g)
    {
        const juce::String name ("VOCAL DARK SIDE"), tag ("VOCAL STRIP");
        const auto nameFont = Theme::brandFont (25.0f).withExtraKerningFactor (0.02f);
        const auto tagFont = Theme::brandFont (11.0f, false).withExtraKerningFactor (0.30f);

        const float x = 176.0f;
        const float nameW = juce::jmin ((float) brandRight - x - 6.0f,
                                        juce::GlyphArrangement::getStringWidth (nameFont, name));
        g.setColour (Theme::text);
        g.setFont (nameFont);
        g.drawFittedText (name, juce::Rectangle<float> (x, 14.0f, nameW + 4.0f, 30.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.8f);

        // "—  VOCAL STRIP  —" centrado bajo el nombre, como "VST PLUGIN" en el logo
        const float cx = x + nameW * 0.5f;
        const float tagW = juce::GlyphArrangement::getStringWidth (tagFont, tag);
        g.setFont (tagFont);
        g.setColour (Theme::text.withAlpha (0.85f));
        g.drawText (tag, juce::Rectangle<float> (cx - tagW * 0.5f - 4.0f, 45.0f, tagW + 8.0f, 14.0f),
                    juce::Justification::centred);

        g.setColour (Theme::textDim);
        const float lineY = 52.0f, gap = 10.0f, lineW = 26.0f;
        g.fillRect (cx - tagW * 0.5f - gap - lineW, lineY, lineW, 1.2f);
        g.fillRect (cx + tagW * 0.5f + gap, lineY, lineW, 1.2f);
    }

    void timerCallback() override
    {
        update();
        repaint();
    }

    mv::ScopeTap& inTap;
    mv::ScopeTap& outTap;
    std::vector<float> inHist, outHist;
    float inLevel = 0.0f, outLevel = 0.0f;
    uint64_t inCount = 0, outCount = 0;
    int idleFrames = 0;
};
