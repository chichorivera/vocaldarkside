#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Identificadores de todos los parámetros del plugin.
// No cambies estos IDs después de publicar presets: los presets se guardan por ID.
namespace ParamID
{
    // Global
    inline constexpr const char* inGain   = "in_gain";
    inline constexpr const char* outGain  = "out_gain";

    // Consola / preamp
    inline constexpr const char* conOn     = "con_on";
    inline constexpr const char* conDrive  = "con_drive";
    inline constexpr const char* conChar   = "con_char";     // 0 = válvula, 100 = transistor
    inline constexpr const char* conWarmth = "con_warmth";

    // Máquina de cinta
    inline constexpr const char* tapeOn      = "tape_on";
    inline constexpr const char* tapeSpeed   = "tape_speed";   // 0 = 7.5 ips, 1 = 15 ips, 2 = 30 ips
    inline constexpr const char* tapeDrive   = "tape_drive";
    inline constexpr const char* tapeBump    = "tape_bump";
    inline constexpr const char* tapeWow     = "tape_wow";
    inline constexpr const char* tapeFlutter = "tape_flutter";

    // EQ
    inline constexpr const char* eqOn     = "eq_on";
    inline constexpr const char* hpfFreq  = "hpf_freq";
    inline constexpr const char* hpfSteep = "hpf_steep";   // false = 12 dB/oct, true = 24 dB/oct
    inline constexpr const char* lowFreq  = "low_freq";
    inline constexpr const char* lowGain  = "low_gain";
    inline constexpr const char* lmFreq   = "lmid_freq";
    inline constexpr const char* lmGain   = "lmid_gain";
    inline constexpr const char* lmQ      = "lmid_q";
    inline constexpr const char* hmFreq   = "hmid_freq";
    inline constexpr const char* hmGain   = "hmid_gain";
    inline constexpr const char* hmQ      = "hmid_q";
    inline constexpr const char* highFreq = "high_freq";
    inline constexpr const char* highGain = "high_gain";

    // Compresor
    inline constexpr const char* compOn      = "comp_on";
    inline constexpr const char* compThresh  = "comp_thresh";
    inline constexpr const char* compRatio   = "comp_ratio";
    inline constexpr const char* compAttack  = "comp_attack";
    inline constexpr const char* compRelease = "comp_release";
    inline constexpr const char* compKnee    = "comp_knee";
    inline constexpr const char* compMakeup  = "comp_makeup";
    inline constexpr const char* compMix     = "comp_mix";
    inline constexpr const char* compType    = "comp_type";    // 0 = Clean, 1 = Opto, 2 = FET

    // Carácter: saturación de cinta + ADT (doblaje artificial)
    inline constexpr const char* chrOn    = "chr_on";
    inline constexpr const char* satDrive = "sat_drive";
    inline constexpr const char* adtMix   = "adt_mix";
    inline constexpr const char* adtTime  = "adt_time";
    inline constexpr const char* adtDepth = "adt_depth";
    inline constexpr const char* adtWidth = "adt_width";

    // Doubler: dos voces desafinadas, de centradas (separación baja) a extremos L/R (máxima)
    inline constexpr const char* dblOn     = "dbl_on";
    inline constexpr const char* dblSep    = "dbl_sep";
    inline constexpr const char* dblLevel  = "dbl_level";
    inline constexpr const char* dblDetune = "dbl_detune";
    inline constexpr const char* dblDelay  = "dbl_delay";

    // Delay
    inline constexpr const char* dlyOn       = "dly_on";
    inline constexpr const char* dlySync     = "dly_sync";
    inline constexpr const char* dlyTime     = "dly_time";
    inline constexpr const char* dlyDiv      = "dly_div";
    inline constexpr const char* dlyFeedback = "dly_fb";
    inline constexpr const char* dlyLowCut   = "dly_lowcut";
    inline constexpr const char* dlyHighCut  = "dly_highcut";
    inline constexpr const char* dlyMod      = "dly_mod";
    inline constexpr const char* dlyPingPong = "dly_pingpong";
    inline constexpr const char* dlyMix      = "dly_mix";
    inline constexpr const char* dlyToRev    = "dly_to_rev";

    // Reverb (plate)
    inline constexpr const char* revOn       = "rev_on";
    inline constexpr const char* revPreDelay = "rev_predelay";
    inline constexpr const char* revDecay    = "rev_decay";
    inline constexpr const char* revDamping  = "rev_damping";
    inline constexpr const char* revLowCut   = "rev_lowcut";
    inline constexpr const char* revHighCut  = "rev_highcut";
    inline constexpr const char* revWidth    = "rev_width";
    inline constexpr const char* revMix      = "rev_mix";
}

namespace DelayDivisions
{
    // Duración en negras (beats) de cada división
    inline const juce::StringArray names { "1/2", "1/4 D", "1/4", "1/4 T", "1/8 D", "1/8", "1/8 T", "1/16" };
    inline constexpr double beats[] { 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
