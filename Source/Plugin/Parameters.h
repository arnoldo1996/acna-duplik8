#pragma once

#include "Core/DspUtils.h"
#include "ParameterIDs.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace duplik8::params
{

inline constexpr int numOrbitBands = 16;

//==============================================================================
struct GlobalParams
{
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
    float mix = 100.0f;
    float dryLevel = 0.0f;
    float aLevel = 100.0f;
    float bLevel = 85.0f;
    bool aMute = false;
    bool bMute = false;
};

//==============================================================================
struct ReconstructParams
{
    bool on = true;
    float morph = 100.0f;
    int emphasis = 2;
    float split = 50.0f;
    float formant = 0.0f;
    float density = 70.0f;
    float comp = 30.0f;
    float fundBoostDb = 0.0f;
    float root = 0.0f;
    float color = 0.0f;
    int range = 1;
    float shape = 20.0f;
    int scaleRoot = 0;
    int scale = 0;
    bool orbitFreeze = false;
    float orbitAnimate = 0.0f;
    float orbitRate = 0.4f;
    float orbitTilt = 0.0f;
    float orbitSpread = 0.0f;
    float orbitDetune = 0.0f;
    std::array<float, numOrbitBands> orbitGain {};
};

//==============================================================================
struct SlotParams
{
    float level = 70.0f;
    float pan = 0.0f;
    float pitch = 0.0f;
    bool mute = false;
    bool solo = false;
    float position = 50.0f;
    float size = 50.0f;
    float blend = 30.0f;
    float decay = 50.0f;
    int motion = 0;
};

//==============================================================================
struct CaptureParams
{
    int mode = 0;
    float thresholdDb = -24.0f;
    float lengthSeconds = 2.0f;
    bool freeze = false;
    int selected = 0;
    bool autoAdvance = true;
    int source = 0;
};

//==============================================================================
struct SustainParams
{
    bool on = true;
    float additive = 50.0f;
    float granular = 70.0f;
    float blend = 30.0f;
    float duration = 100.0f;
    float decay = 12.0f;
    float grainSizeMs = 120.0f;
    float density = 45.0f;
    float position = 50.0f;
    float scan = 20.0f;
    int motion = 1;
    float motionRate = 0.3f;
    float spread = 60.0f;
    float transient = 50.0f;
    std::array<SlotParams, numSlots> slots {};
};

//==============================================================================
struct MatrixRoute
{
    int source = 0;
    int destination = 0;
    float depth = 0.0f;
};

struct MatrixParams
{
    float depth = 100.0f;
    std::array<MatrixRoute, numMatrixRoutes> routes {};
    float feedback = 0.0f;
    float fbDelayMs = 160.0f;
    float fbTone = 50.0f;
    float sampleLevel = 70.0f;
    bool sampleLoop = true;
};

//==============================================================================
struct FxParams
{
    bool filterOn = true;
    int filterType = 0;
    float cutoff = 12000.0f;
    float resonance = 15.0f;
    float filterDrive = 10.0f;

    bool driveOn = false;
    int driveType = 0;
    float drive = 20.0f;

    float feedback = 0.0f;
    float fbDelayMs = 280.0f;
    float fbDamp = 50.0f;

    bool spaceOn = true;
    float reverbSize = 45.0f;
    float reverbDamp = 50.0f;
    float reverbMod = 20.0f;
    bool reverbFreeze = false;
    float reverbMix = 22.0f;

    float width = 100.0f;
    float midSide = 0.0f;
    float dynamics = 30.0f;
    float transient = 0.0f;
    bool limiter = true;
    float mix = 100.0f;
    float gainDb = 0.0f;
};

//==============================================================================
struct LfoParams
{
    float rate = 0.5f;
    int shape = 0;
    bool sync = false;
    int division = 2;
    float phase = 0.0f;
};

struct JitterParams
{
    float rate = 2.0f;
    int mode = 0;
    float smooth = 50.0f;
};

struct SeqParams
{
    float rate = 0.5f;
    int steps = 8;
    float probability = 100.0f;
    float glide = 20.0f;
    int pattern = 0;
};

struct ModRoute
{
    int source = 0;
    int destination = 0;
    float depth = 0.0f;
};

struct ModParams
{
    std::array<LfoParams, 4> lfo {};
    std::array<JitterParams, 2> jitter {};
    std::array<SeqParams, 2> seq {};
    float envAttackMs = 20.0f;
    float envReleaseMs = 220.0f;
    float envSensitivity = 60.0f;
    std::array<ModRoute, 8> routes {};
    std::array<float, 4> macros { 0.0f, 0.0f, 0.0f, 0.0f };
    float xyX = 50.0f;
    float xyY = 50.0f;
};

//==============================================================================
struct ParamSnapshot
{
    GlobalParams global;
    ReconstructParams reconstruct;
    SustainParams sustain;
    CaptureParams capture;
    MatrixParams matrix;
    FxParams fx;
    ModParams mod;
    bool orbitFreeze = false;
};

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

/** Beats per cycle for a sync division choice. */
double divisionBeats (int divisionIndex) noexcept;

/** Value formatting helpers shared by the editor and tests. */
juce::String formatParameter (const juce::String& parameterID, float value);

/** Maps a parameter ID to the modulation destination it represents. */
ModDest modulationDestinationForParameter (const juce::String& parameterID) noexcept;

/** True if a parameter can be a modulation destination. */
bool isModulatable (const juce::String& parameterID) noexcept;

/** A short display name for a modulation source index. */
juce::String modSourceShortName (int sourceIndex);

/** A short display name for a modulation destination index. */
juce::String modDestShortName (int destIndex);

} // namespace duplik8::params
