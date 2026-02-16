#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace ave {

// ============================================================================
// Constants
// ============================================================================
constexpr float kDefaultHeadroomDb    = -6.0f;
constexpr float kSoftClipThresholdDb  = -1.0f;
constexpr float kMonoFreqCutoff       = 120.0f;
constexpr float kMaxVibeBusGainDb     = 3.0f;
constexpr float kMaxVibeTrackTHD      = 0.10f;    // 10 %
constexpr float kMaxVibeBusTHD        = 0.04f;    // ~3–4 %
constexpr float kMaxVibeBusGR         = 3.0f;     // max 2–3 dB gain reduction
constexpr float kMaxVibeBusEqDb       = 3.0f;     // max +/- 3 dB tonal shaping
constexpr float kMaxVibeBusWidth      = 0.05f;    // max +/- 5% stereo width
constexpr int   kShortWindowMs        = 20;
constexpr int   kLongWindowMs         = 1500;

// ============================================================================
// Feature Vector — fed into EmotionalStateEngine / ML
// ============================================================================
struct FeatureVector
{
    // Spectral
    float spectralCentroid   = 0.0f;
    float spectralTilt       = 0.0f;
    float energySub          = 0.0f;   // 20–60 Hz
    float energyLow          = 0.0f;   // 60–200 Hz
    float energyLowMid       = 0.0f;   // 200–600 Hz
    float energyPresence     = 0.0f;   // 2–5 kHz
    float energyAir          = 0.0f;   // 10–16 kHz

    // Dynamics
    float rmsShort           = 0.0f;
    float rmsLong            = 0.0f;
    float crestFactor        = 0.0f;
    float transientDensity   = 0.0f;

    // Stereo
    float stereoCorrelation  = 0.0f;
    float midSideRatio       = 0.0f;

    // Harmonic
    float harmonicityIndex   = 0.0f;
    float highPartialEnergy  = 0.0f;
};

// ============================================================================
// Dramaturgy State — macro emotional arc of the song
// ============================================================================
enum class DramaturgyState
{
    Intimate,     // Sparse, quiet, close — reduce width, soften top, less harmonics
    Expanding,    // Building energy — subtle enrichment beginning
    Dense,        // Full, loud, wide — harmonic glue, slight stereo opening
    Sparse        // Stripped back — gentle, restrained processing
};

// ============================================================================
// Emotional Axes — internal control model for style definition
// ============================================================================
enum class EmotionalAxis
{
    IntimateEpic,       // Intimate ↔ Epic
    RawPolished,        // Raw ↔ Polished
    DarkRadiant,        // Dark ↔ Radiant
    AnalogModern,       // Analog ↔ Modern
    FragileMassive      // Fragile ↔ Massive
};
constexpr int kNumEmotionalAxes = 5;

// ============================================================================
// Emotional Profile — defines the "vibe" character along emotional axes
// ============================================================================
struct EmotionalProfile
{
    // Axis positions: -1.0 = left pole, +1.0 = right pole
    float intimateEpic     = 0.0f;
    float rawPolished      = 0.0f;
    float darkRadiant      = 0.0f;
    float analogModern     = 0.0f;
    float fragileMassive   = 0.0f;

    // Derived DSP mappings (computed from axes)
    float targetTilt          = 0.0f;
    float lowBumpAmount       = 0.0f;
    float airRollOff          = 0.0f;
    float compRatio           = 1.5f;
    float compAttackMs        = 30.0f;
    float compReleaseMs       = 200.0f;
    int   satModel            = 0;       // 0=soft, 1=tape, 2=console, 3=tube
    float satEvenOddBalance   = 0.5f;
    float stereoPolicy        = 0.0f;

    void updateMappings()
    {
        targetTilt    = darkRadiant * 1.5f;
        airRollOff    = (1.0f - darkRadiant) * 0.5f;
        lowBumpAmount = fragileMassive * 1.5f;
        compRatio     = 1.5f + (fragileMassive + 1.0f) * 0.25f;

        if (rawPolished < -0.3f)       satModel = 3;
        else if (rawPolished < 0.3f)   satModel = 1;
        else                           satModel = 0;

        satEvenOddBalance = 0.5f + rawPolished * 0.2f;
        compAttackMs  = 30.0f - analogModern * 10.0f;
        compReleaseMs = 200.0f - analogModern * 50.0f;
        stereoPolicy = intimateEpic * 0.5f;
    }
};

// ============================================================================
// DSP Parameter Vector — output of EmotionalStateEngine
// ============================================================================
struct ParameterVector
{
    // Tone
    float tiltDb              = 0.0f;
    float lowShelfGainDb      = 0.0f;
    float highShelfGainDb     = 0.0f;

    // Compression
    float compThresholdDb     = 0.0f;
    float compRatio           = 1.5f;
    float compAttackMs        = 30.0f;
    float compReleaseMs       = 200.0f;

    // Saturation
    float satDrive            = 0.0f;
    int   satModel            = 0;
    float satEvenOddBalance   = 0.5f;

    // Stereo
    float stereoWidth         = 1.0f;
    float monoFreq            = kMonoFreqCutoff;

    // Track-specific
    float transientAttack     = 0.0f;
    float transientSustain    = 0.0f;
    float upwardCompAmount    = 0.0f;
    float microModDepth       = 0.0f;
    float mixBlend            = 1.0f;

    // Dynamic EQ (Track)
    float dynEqLowGainDb     = 0.0f;
    float dynEqMidGainDb     = 0.0f;
    float dynEqHighGainDb    = 0.0f;
};

// ============================================================================
// Morph speed categories (internal)
// ============================================================================
enum class MorphSpeed
{
    Fast,     // compressor threshold
    Medium,   // EQ, saturation
    Slow      // stereo, M/S
};

/// User-facing morph speed preset
enum class MorphPreset
{
    Slow,     // ~3 seconds
    Normal,   // ~1.5 seconds
    Fast      // ~0.7 seconds
};

inline float morphPresetToSeconds(MorphPreset preset)
{
    switch (preset)
    {
        case MorphPreset::Slow:   return 3.0f;
        case MorphPreset::Normal: return 1.5f;
        case MorphPreset::Fast:   return 0.7f;
    }
    return 1.5f;
}

inline float morphAlpha(MorphSpeed speed, float morphTimeSec, float sampleRate)
{
    float factor = 1.0f;
    switch (speed)
    {
        case MorphSpeed::Fast:   factor = 4.0f; break;
        case MorphSpeed::Medium: factor = 1.0f; break;
        case MorphSpeed::Slow:   factor = 0.25f; break;
    }
    float samples = morphTimeSec * sampleRate / factor;
    return (samples > 0.0f) ? 1.0f / samples : 1.0f;
}

} // namespace ave
