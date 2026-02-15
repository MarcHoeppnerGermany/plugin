#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace ase {

// ============================================================================
// Constants
// ============================================================================
constexpr float kDefaultHeadroomDb    = -6.0f;
constexpr float kSoftClipThresholdDb  = -1.0f;
constexpr float kMonoFreqCutoff       = 120.0f;
constexpr float kMaxMixBusGainDb      = 3.0f;
constexpr float kMaxTrackTHD          = 0.10f;   // 10 %
constexpr float kMaxMixBusTHD         = 0.04f;   // 4 %
constexpr int   kShortWindowMs        = 20;
constexpr int   kLongWindowMs         = 1500;

// ============================================================================
// Feature Vector — fed into StyleController / ML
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
// Section State (Mix Bus only)
// ============================================================================
enum class SectionState
{
    Sparse,
    Neutral,
    Dense
};

// ============================================================================
// Style Profile — defines the "character" preset
// ============================================================================
struct StyleProfile
{
    float targetTilt          = 0.0f;
    float lowBumpAmount       = 0.0f;
    float airRollOff          = 0.0f;
    float compRatio           = 1.5f;
    float compAttackMs        = 30.0f;
    float compReleaseMs       = 200.0f;
    int   satModel            = 0;       // 0=tanh, 1=tape, 2=console, 3=tube
    float satEvenOddBalance   = 0.5f;
    float stereoPolicy        = 0.0f;
};

// ============================================================================
// DSP Parameter Vector — output of StyleController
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
    float microChorusDepth    = 0.0f;
    float ambience            = 0.0f;
    float mixBlend            = 1.0f;
};

// ============================================================================
// Morph speed categories
// ============================================================================
enum class MorphSpeed
{
    Fast,     // compressor threshold
    Medium,   // EQ, saturation
    Slow      // stereo, M/S
};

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

} // namespace ase
