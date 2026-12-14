#include "FactoryPresets.h"
#include "../Parameters.h"

// Presets de partida inspirados en voces icónicas de Pink Floyd.
// Son aproximaciones de oído y de prácticas de estudio de la época (placas EMT, eco de cinta,
// doblaje real/ADT), no recreaciones exactas de las mezclas originales.
// Ajusta el Threshold según el nivel de tu micrófono: es lo primero que cambia de una voz a otra.
//
// Índices de división del delay: 0=1/2, 1=1/4D, 2=1/4, 3=1/4T, 4=1/8D, 5=1/8, 6=1/8T, 7=1/16
// Velocidad de cinta: 0 = 7.5 ips, 1 = 15 ips, 2 = 30 ips.
// Consola: los discos de 1971 a 1975 se grabaron en Abbey Road con consolas de transistores (carácter
// alto, "TG"); Animals y The Wall con mesas más neutras; High Hopes (1994) a 30 ips y casi sin wow.

#define U8(x) juce::String (juce::CharPointer_UTF8 (x))

namespace
{
    using namespace ParamID;
    using V = std::vector<std::pair<juce::String, float>>;

    std::vector<FactoryPreset> build()
    {
        std::vector<FactoryPreset> p;

        //======================================================================
        p.push_back ({ "Init", "Init",
            U8("Punto de partida neutro: HPF, compresión suave, sin efectos."),
            V {} });

        //=========================== GILMOUR ==================================
        p.push_back ({ "Gilmour - Comfortably Numb (coro)", "Gilmour",
            U8("Coro doblado y centrado, eco que se funde en la placa."),
            V {
                { hpfFreq, 100 }, { lowFreq, 150 }, { lowGain, -1.0f },
                { lmFreq, 400 }, { lmGain, -0.5f }, { lmQ, 1.2f },
                { hmFreq, 3000 }, { hmGain, -1.0f }, { hmQ, 0.9f },
                { highFreq, 10000 }, { highGain, 1.5f },
                { compThresh, -23 }, { compRatio, 4 }, { compAttack, 8 }, { compRelease, 150 }, { compMakeup, 6.0f }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 15 }, { adtMix, 45 }, { adtTime, 22 }, { adtDepth, 35 }, { adtWidth, 25 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 4 }, { dlyFeedback, 20 }, { dlyLowCut, 300 }, { dlyHighCut, 4000 },
                { dlyMod, 20 }, { dlyMix, 18 }, { dlyToRev, 25 },
                { revOn, 1 }, { revPreDelay, 60 }, { revDecay, 35 }, { revDamping, 35 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 70 }, { revMix, 32 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 40 }, { conWarmth, 45 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 40 }, { tapeBump, 55 }, { tapeWow, 10 }, { tapeFlutter, 8 } } });

        p.push_back ({ "Gilmour - Time", "Gilmour",
            U8("Voz doblada con algo de grano de cinta y placa media."),
            V {
                { hpfFreq, 90 }, { lmFreq, 350 }, { lmGain, -2.0f }, { lmQ, 1.0f },
                { hmFreq, 3500 }, { hmGain, 2.0f }, { hmQ, 1.0f },
                { highFreq, 9000 }, { highGain, 2.5f },
                { compThresh, -22 }, { compRatio, 3 }, { compAttack, 15 }, { compRelease, 200 }, { compMakeup, 5.5f }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 25 }, { adtMix, 50 }, { adtTime, 18 }, { adtDepth, 30 }, { adtWidth, 50 },
                { revOn, 1 }, { revPreDelay, 40 }, { revDecay, 40 }, { revDamping, 45 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 90 }, { revMix, 25 },
                { conOn, 1 }, { conDrive, 40 }, { conChar, 70 }, { conWarmth, 35 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 45 }, { tapeBump, 50 }, { tapeWow, 12 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Gilmour - Money", "Gilmour",
            U8("Seca y con pegada: compresión rápida, slapback corto, ADT."),
            V {
                { hpfFreq, 110 }, { lmFreq, 450 }, { lmGain, -1.5f }, { lmQ, 1.1f },
                { hmFreq, 2200 }, { hmGain, -0.5f }, { hmQ, 1.0f },
                { highFreq, 8000 }, { highGain, 2.0f },
                { compThresh, -24 }, { compRatio, 5 }, { compAttack, 3 }, { compRelease, 80 }, { compKnee, 4 }, { compMakeup, 6 }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 30 }, { adtMix, 40 }, { adtTime, 14 }, { adtDepth, 25 }, { adtWidth, 80 },
                { dlyOn, 1 }, { dlySync, 0 }, { dlyTime, 110 }, { dlyFeedback, 5 }, { dlyLowCut, 200 }, { dlyHighCut, 4500 },
                { dlyMod, 10 }, { dlyMix, 12 },
                { revOn, 1 }, { revPreDelay, 20 }, { revDecay, 40 }, { revDamping, 50 }, { revLowCut, 300 },
                { revHighCut, 6500 }, { revWidth, 80 }, { revMix, 14 },
                { conOn, 1 }, { conDrive, 45 }, { conChar, 75 }, { conWarmth, 30 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 50 }, { tapeBump, 50 }, { tapeWow, 12 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Gilmour - Us and Them", "Gilmour",
            U8("Las repeticiones largas de eco de cinta. Delay a negra sincronizado al tempo."),
            V {
                { hpfFreq, 100 }, { lmFreq, 400 }, { lmGain, -0.5f },
                { hmFreq, 3000 }, { hmGain, 0.5f }, { hmQ, 0.8f },
                { highFreq, 10000 }, { highGain, 2.0f },
                { compThresh, -23 }, { compRatio, 3 }, { compAttack, 12 }, { compRelease, 180 }, { compMakeup, 6.0f }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 12 }, { adtMix, 40 }, { adtTime, 20 }, { adtDepth, 30 }, { adtWidth, 100 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 35 }, { dlyLowCut, 400 }, { dlyHighCut, 3500 },
                { dlyMod, 25 }, { dlyPingPong, 1 }, { dlyMix, 35 }, { dlyToRev, 30 },
                { revOn, 1 }, { revPreDelay, 50 }, { revDecay, 30 }, { revDamping, 40 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 100 }, { revMix, 25 },
                { conOn, 1 }, { conDrive, 30 }, { conChar, 65 }, { conWarmth, 50 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 35 }, { tapeBump, 55 }, { tapeWow, 15 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Gilmour - Wish You Were Here", "Gilmour",
            U8("Íntima y cálida, casi seca, para acústica."),
            V {
                { hpfFreq, 80 }, { lowFreq, 180 }, { lowGain, 1.5f },
                { lmFreq, 600 }, { lmGain, -1.5f }, { lmQ, 1.0f },
                { hmFreq, 3200 }, { hmGain, 1.5f }, { hmQ, 0.9f },
                { highFreq, 11000 }, { highGain, 2.0f },
                { compThresh, -22 }, { compRatio, 3.5f }, { compAttack, 12 }, { compRelease, 160 }, { compMakeup, 5.5f }, { compMix, 85 }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 10 },
                { revOn, 1 }, { revPreDelay, 30 }, { revDecay, 20 }, { revDamping, 55 }, { revLowCut, 250 },
                { revHighCut, 6000 }, { revWidth, 20 }, { revMix, 5 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 60 }, { conWarmth, 45 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 40 }, { tapeBump, 55 }, { tapeWow, 15 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Gilmour - Dogs", "Gilmour",
            U8("Eco con mucha realimentación para las repeticiones al final de frase."),
            V {
                { hpfFreq, 100 }, { lmFreq, 400 }, { lmGain, -3.0f },
                { hmFreq, 2800 }, { hmGain, 5.0f }, { hmQ, 1.0f },
                { highFreq, 9500 }, { highGain, 2.0f },
                { compThresh, -20 }, { compRatio, 4 }, { compAttack, 8 }, { compRelease, 140 }, { compMakeup, 5 }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 20 }, { adtMix, 35 }, { adtTime, 20 }, { adtDepth, 30 }, { adtWidth, 65 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 40 }, { dlyLowCut, 350 }, { dlyHighCut, 3800 },
                { dlyMod, 30 }, { dlyPingPong, 1 }, { dlyMix, 22 }, { dlyToRev, 15 },
                { revOn, 1 }, { revPreDelay, 40 }, { revDecay, 35 }, { revDamping, 40 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 100 }, { revMix, 14 },
                { conOn, 1 }, { conDrive, 45 }, { conChar, 50 }, { conWarmth, 35 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 50 }, { tapeBump, 50 }, { tapeWow, 10 }, { tapeFlutter, 8 } } });

        p.push_back ({ "Gilmour - Echoes", "Gilmour",
            U8("Armonías etéreas: medios cálidos, ADT ancho y eco a negra con puntillo sobre una placa media."),
            V {
                { hpfFreq, 120 }, { lmFreq, 450 }, { lmGain, 2.5f },
                { hmFreq, 3500 }, { hmGain, -3.0f },
                { highFreq, 9000 }, { highGain, 1.0f },
                { compThresh, -20 }, { compRatio, 3 }, { compAttack, 15 }, { compRelease, 220 }, { compMakeup, 4 }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 10 }, { adtMix, 35 }, { adtTime, 25 }, { adtDepth, 45 }, { adtWidth, 85 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 1 }, { dlyFeedback, 22 }, { dlyLowCut, 400 }, { dlyHighCut, 4000 },
                { dlyMod, 30 }, { dlyMix, 15 }, { dlyToRev, 30 },
                { revOn, 1 }, { revPreDelay, 80 }, { revDecay, 35 }, { revDamping, 30 }, { revLowCut, 300 },
                { revHighCut, 8000 }, { revWidth, 75 }, { revMix, 16 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 55 }, { conWarmth, 50 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 40 }, { tapeBump, 55 }, { tapeWow, 18 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Gilmour - High Hopes", "Gilmour",
            U8("Sonido de los 90: más brillo, reverb grande y eco sutil."),
            V {
                { hpfFreq, 110 }, { lmFreq, 350 }, { lmGain, -2.0f },
                { hmFreq, 4000 }, { hmGain, 2.0f }, { hmQ, 0.8f },
                { highFreq, 12000 }, { highGain, 3.5f },
                { compThresh, -22 }, { compRatio, 4 }, { compAttack, 10 }, { compRelease, 160 }, { compMakeup, 5 }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 8 }, { adtMix, 25 }, { adtTime, 16 }, { adtDepth, 25 }, { adtWidth, 80 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 30 }, { dlyLowCut, 300 }, { dlyHighCut, 5000 },
                { dlyMod, 10 }, { dlyMix, 16 }, { dlyToRev, 30 },
                { revOn, 1 }, { revPreDelay, 70 }, { revDecay, 65 }, { revDamping, 35 }, { revLowCut, 250 },
                { revHighCut, 9000 }, { revWidth, 100 }, { revMix, 30 },
                { conOn, 1 }, { conDrive, 25 }, { conChar, 40 }, { conWarmth, 35 },
                { tapeOn, 1 }, { tapeSpeed, 2 }, { tapeDrive, 30 }, { tapeBump, 45 }, { tapeWow, 5 }, { tapeFlutter, 5 } } });

        //=========================== WATERS ===================================
        p.push_back ({ "Waters - Comfortably Numb (estrofas)", "Waters",
            U8("Voz grave y distante del \"médico\": medios presentes, eco y placa."),
            V {
                { hpfFreq, 90 }, { lowFreq, 200 }, { lowGain, 1.0f },
                { lmFreq, 500 }, { lmGain, 0.0f },
                { hmFreq, 2500 }, { hmGain, -2.0f }, { hmQ, 1.0f },
                { highFreq, 12000 }, { highGain, 1.5f },
                { compThresh, -22 }, { compRatio, 4 }, { compAttack, 5 }, { compRelease, 100 }, { compMakeup, 5 }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 10 }, { adtMix, 20 }, { adtTime, 18 }, { adtDepth, 20 }, { adtWidth, 30 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 20 }, { dlyLowCut, 300 }, { dlyHighCut, 3500 },
                { dlyMod, 15 }, { dlyMix, 15 }, { dlyToRev, 40 },
                { revOn, 1 }, { revPreDelay, 40 }, { revDecay, 30 }, { revDamping, 45 }, { revLowCut, 250 },
                { revHighCut, 6500 }, { revWidth, 90 }, { revMix, 25 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 50 }, { conWarmth, 40 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 40 }, { tapeBump, 50 }, { tapeWow, 10 }, { tapeFlutter, 8 } } });

        p.push_back ({ "Waters - Brain Damage", "Waters",
            U8("Voz doblada y cercana con placa media, al estilo Dark Side."),
            V {
                { hpfFreq, 90 }, { lowFreq, 160 }, { lowGain, 1.0f },
                { lmFreq, 450 }, { lmGain, -1.0f },
                { hmFreq, 2800 }, { hmGain, 1.0f },
                { highFreq, 10000 }, { highGain, 2.0f },
                { compThresh, -20 }, { compRatio, 4 }, { compAttack, 10 }, { compRelease, 140 }, { compMakeup, 4 }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 15 }, { adtMix, 55 }, { adtTime, 20 }, { adtDepth, 30 }, { adtWidth, 55 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 5 }, { dlyFeedback, 15 }, { dlyLowCut, 300 }, { dlyHighCut, 4000 },
                { dlyMod, 10 }, { dlyMix, 8 },
                { revOn, 1 }, { revPreDelay, 35 }, { revDecay, 32 }, { revDamping, 45 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 90 }, { revMix, 24 },
                { conOn, 1 }, { conDrive, 40 }, { conChar, 70 }, { conWarmth, 40 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 45 }, { tapeBump, 50 }, { tapeWow, 12 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Waters - Another Brick in the Wall pt.2", "Waters",
            U8("Seca, doblada y al frente, con compresión firme y medios marcados."),
            V {
                { hpfFreq, 120 }, { hpfSteep, 1 },
                { lmFreq, 400 }, { lmGain, -3.0f }, { lmQ, 1.2f },
                { hmFreq, 2000 }, { hmGain, 2.0f }, { hmQ, 1.2f },
                { highFreq, 9000 }, { highGain, 2.0f },
                { compThresh, -23 }, { compRatio, 4.0f }, { compAttack, 4 }, { compRelease, 90 }, { compKnee, 4 }, { compMakeup, 5.5f }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 25 }, { adtMix, 30 }, { adtTime, 12 }, { adtDepth, 20 }, { adtWidth, 80 },
                { revOn, 1 }, { revPreDelay, 15 }, { revDecay, 30 }, { revDamping, 60 }, { revLowCut, 300 },
                { revHighCut, 6000 }, { revWidth, 80 }, { revMix, 10 },
                { conOn, 1 }, { conDrive, 40 }, { conChar, 55 }, { conWarmth, 30 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 45 }, { tapeBump, 45 }, { tapeWow, 8 }, { tapeFlutter, 8 }, { dblOn, 1 }, { dblSep, 100 }, { dblLevel, -3.0f }, { dblDetune, 8 }, { dblDelay, 18 } } });

        p.push_back ({ "Waters - Pigs (Three Different Ones)", "Waters",
            U8("Agresiva y con veneno: mucha compresión, saturación y slapback."),
            V {
                { hpfFreq, 150 }, { hpfSteep, 1 },
                { lmFreq, 350 }, { lmGain, -4.0f }, { lmQ, 1.0f },
                { hmFreq, 1800 }, { hmGain, 5.0f }, { hmQ, 1.4f },
                { highFreq, 8000 }, { highGain, 1.0f },
                { compThresh, -28 }, { compRatio, 8 }, { compAttack, 2 }, { compRelease, 70 }, { compKnee, 3 }, { compMakeup, 9 }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 55 }, { adtMix, 30 }, { adtTime, 12 }, { adtDepth, 20 }, { adtWidth, 100 },
                { dlyOn, 1 }, { dlySync, 0 }, { dlyTime, 90 }, { dlyFeedback, 10 }, { dlyLowCut, 300 }, { dlyHighCut, 4000 },
                { dlyMod, 15 }, { dlyMix, 15 },
                { revOn, 1 }, { revPreDelay, 10 }, { revDecay, 25 }, { revDamping, 55 }, { revLowCut, 300 },
                { revHighCut, 6000 }, { revWidth, 80 }, { revMix, 5 },
                { conOn, 1 }, { conDrive, 60 }, { conChar, 75 }, { conWarmth, 25 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 60 }, { tapeBump, 45 }, { tapeWow, 10 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Waters - Shine On You Crazy Diamond", "Waters",
            U8("Voz grande y lejana: ADT ancho y eco a negra dentro de la placa."),
            V {
                { hpfFreq, 100 }, { lmFreq, 500 }, { lmGain, -1.0f },
                { hmFreq, 3000 }, { hmGain, 0.0f },
                { highFreq, 10000 }, { highGain, 1.0f },
                { compThresh, -22 }, { compRatio, 3.5f }, { compAttack, 10 }, { compRelease, 180 }, { compMakeup, 5.5f }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 12 }, { adtMix, 45 }, { adtTime, 22 }, { adtDepth, 35 }, { adtWidth, 90 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 22 }, { dlyLowCut, 350 }, { dlyHighCut, 4000 },
                { dlyMod, 20 }, { dlyMix, 18 }, { dlyToRev, 30 },
                { revOn, 1 }, { revPreDelay, 60 }, { revDecay, 30 }, { revDamping, 40 }, { revLowCut, 250 },
                { revHighCut, 7500 }, { revWidth, 80 }, { revMix, 20 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 60 }, { conWarmth, 45 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 40 }, { tapeBump, 55 }, { tapeWow, 15 }, { tapeFlutter, 10 } } });

        p.push_back ({ "Waters - Mother", "Waters",
            U8("Suave e íntima, compresión paralela y una sala pequeña."),
            V {
                { hpfFreq, 80 }, { lowFreq, 200 }, { lowGain, 1.0f },
                { lmFreq, 700 }, { lmGain, -1.0f },
                { hmFreq, 3000 }, { hmGain, 1.0f },
                { highFreq, 12000 }, { highGain, 2.5f },
                { compThresh, -24 }, { compRatio, 3 }, { compAttack, 15 }, { compRelease, 200 }, { compMakeup, 6.5f }, { compMix, 80 }, { compType, 1 },
                { chrOn, 1 }, { satDrive, 5 },
                { revOn, 1 }, { revPreDelay, 25 }, { revDecay, 50 }, { revDamping, 50 }, { revLowCut, 250 },
                { revHighCut, 7000 }, { revWidth, 100 }, { revMix, 16 },
                { conOn, 1 }, { conDrive, 25 }, { conChar, 45 }, { conWarmth, 45 },
                { tapeOn, 1 }, { tapeSpeed, 1 }, { tapeDrive, 35 }, { tapeBump, 50 }, { tapeWow, 10 }, { tapeFlutter, 8 } } });

        p.push_back ({ "Waters - The Final Cut", "Waters",
            U8("Del susurro al grito: compresión que sujeta la dinámica y reverb amplia."),
            V {
                { hpfFreq, 90 }, { lowFreq, 180 }, { lowGain, 0.5f },
                { lmFreq, 450 }, { lmGain, -1.5f },
                { hmFreq, 3500 }, { hmGain, 2.0f },
                { highFreq, 12000 }, { highGain, 3.0f },
                { compThresh, -24 }, { compRatio, 4 }, { compAttack, 10 }, { compRelease, 180 }, { compMakeup, 6 }, { compType, 2 },
                { chrOn, 1 }, { satDrive, 8 },
                { dlyOn, 1 }, { dlySync, 1 }, { dlyDiv, 2 }, { dlyFeedback, 20 }, { dlyLowCut, 300 }, { dlyHighCut, 4500 },
                { dlyMod, 10 }, { dlyMix, 10 }, { dlyToRev, 30 },
                { revOn, 1 }, { revPreDelay, 50 }, { revDecay, 35 }, { revDamping, 45 }, { revLowCut, 250 },
                { revHighCut, 7500 }, { revWidth, 100 }, { revMix, 26 },
                { conOn, 1 }, { conDrive, 35 }, { conChar, 50 }, { conWarmth, 35 },
                { tapeOn, 1 }, { tapeSpeed, 2 }, { tapeDrive, 40 }, { tapeBump, 45 }, { tapeWow, 8 }, { tapeFlutter, 6 } } });

        //=========================== DOUBLER ==================================
        // Al final de la lista para no cambiar el número de programa de los presets anteriores
        p.push_back ({ "Doble abierto L/R", "Doubler",
            U8("Dos tomas extra, una en cada extremo, y la voz principal al centro."),
            V {
                { hpfFreq, 100 }, { highGain, 2.0f },
                { compThresh, -20 }, { compRatio, 3.5f }, { compMakeup, 4 },
                { dblOn, 1 }, { dblSep, 100 }, { dblLevel, -4.0f }, { dblDetune, 10 }, { dblDelay, 20 },
                { revOn, 1 }, { revDecay, 55 }, { revMix, 14 } } });

        p.push_back ({ "Doble sutil", "Doubler",
            U8("Engrosa la voz sin abrirla tanto: las tomas extra quedan cerca del centro."),
            V {
                { hpfFreq, 100 },
                { compThresh, -20 }, { compRatio, 3.0f }, { compMakeup, 3.5f },
                { dblOn, 1 }, { dblSep, 40 }, { dblLevel, -8.0f }, { dblDetune, 6 }, { dblDelay, 14 } } });

        return p;
    }
}

const std::vector<FactoryPreset>& FactoryPresets::all()
{
    static const std::vector<FactoryPreset> presets = build();
    return presets;
}
