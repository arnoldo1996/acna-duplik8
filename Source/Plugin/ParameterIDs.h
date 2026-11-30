#pragma once

#include <juce_core/juce_core.h>

#include <array>

namespace duplik8::params
{

inline constexpr int versionHint = 1;
inline constexpr int numSlots = 8;

//==============================================================================
// Parameter identifiers
//==============================================================================
namespace id
{
inline constexpr auto input        = "global.input";
inline constexpr auto output       = "global.output";
inline constexpr auto mix          = "global.mix";
inline constexpr auto dryLevel     = "global.dry";
inline constexpr auto aLevel       = "global.aLevel";
inline constexpr auto bLevel       = "global.bLevel";
inline constexpr auto aMute        = "global.aMute";
inline constexpr auto bMute        = "global.bMute";

inline constexpr auto aOn          = "a.on";
inline constexpr auto aMorph       = "a.morph";
inline constexpr auto aEmphasis    = "a.emphasis";
inline constexpr auto aSplit       = "a.split";
inline constexpr auto aFormant     = "a.formant";
inline constexpr auto aDensity     = "a.density";
inline constexpr auto aComp        = "a.comp";
inline constexpr auto aFundBoost   = "a.fundBoost";
inline constexpr auto aRoot        = "a.root";
inline constexpr auto aColor       = "a.color";
inline constexpr auto aRange       = "a.range";
inline constexpr auto aShape       = "a.shape";
inline constexpr auto aScaleRoot   = "a.scaleRoot";
inline constexpr auto aScale       = "a.scale";

inline constexpr auto bOn          = "b.on";
inline constexpr auto bAdditive    = "b.additive";
inline constexpr auto bGranular    = "b.granular";
inline constexpr auto bBlend       = "b.blend";
inline constexpr auto bDuration    = "b.duration";
inline constexpr auto bDecay       = "b.decay";
inline constexpr auto bGrainSize   = "b.grainSize";
inline constexpr auto bDensity     = "b.density";
inline constexpr auto bPosition    = "b.position";
inline constexpr auto bScan        = "b.scan";
inline constexpr auto bMotion      = "b.motion";
inline constexpr auto bMotionRate  = "b.motionRate";
inline constexpr auto bSpread      = "b.spread";
inline constexpr auto bTransient   = "b.transient";

inline constexpr auto captureMode      = "capture.mode";
inline constexpr auto captureThreshold = "capture.threshold";
inline constexpr auto captureLength    = "capture.length";
inline constexpr auto captureFreeze    = "capture.freeze";
inline constexpr auto captureSelected  = "capture.selected";
inline constexpr auto captureAutoAdvance = "capture.autoAdvance";
inline constexpr auto captureSource    = "capture.source";

inline constexpr auto orbitFreeze   = "orbit.freeze";
inline constexpr auto orbitAnimate  = "orbit.animate";
inline constexpr auto orbitRate     = "orbit.rate";
inline constexpr auto orbitTilt     = "orbit.tilt";
inline constexpr auto orbitSpread   = "orbit.spread";
inline constexpr auto orbitDetune   = "orbit.detune";

inline constexpr auto matrixDepth   = "matrix.depth";
inline constexpr auto matrixFeedback= "matrix.feedback";
inline constexpr auto matrixFbDelay = "matrix.fbDelay";
inline constexpr auto matrixFbTone  = "matrix.fbTone";
inline constexpr auto matrixSampleLevel = "matrix.sampleLevel";
inline constexpr auto matrixSampleLoop  = "matrix.sampleLoop";

inline constexpr auto fxFilterOn    = "fx.filterOn";
inline constexpr auto fxFilterType  = "fx.filterType";
inline constexpr auto fxCutoff      = "fx.cutoff";
inline constexpr auto fxResonance   = "fx.resonance";
inline constexpr auto fxFilterDrive = "fx.filterDrive";
inline constexpr auto fxDriveOn     = "fx.driveOn";
inline constexpr auto fxDriveType   = "fx.driveType";
inline constexpr auto fxDrive       = "fx.drive";
inline constexpr auto fxFeedback    = "fx.feedback";
inline constexpr auto fxFbDelay     = "fx.fbDelay";
inline constexpr auto fxFbDamp      = "fx.fbDamp";
inline constexpr auto fxSpaceOn     = "fx.spaceOn";
inline constexpr auto fxReverbSize  = "fx.reverbSize";
inline constexpr auto fxReverbDamp  = "fx.reverbDamp";
inline constexpr auto fxReverbMod   = "fx.reverbMod";
inline constexpr auto fxReverbFreeze= "fx.reverbFreeze";
inline constexpr auto fxReverbMix   = "fx.reverbMix";
inline constexpr auto fxWidth       = "fx.width";
inline constexpr auto fxMidSide     = "fx.midSide";
inline constexpr auto fxDynamics    = "fx.dynamics";
inline constexpr auto fxTransient   = "fx.transient";
inline constexpr auto fxLimiter     = "fx.limiter";
inline constexpr auto fxMix         = "fx.mix";
inline constexpr auto fxGain        = "fx.gain";

inline constexpr const char* lfoRate[4]    { "mod.lfo1.rate", "mod.lfo2.rate", "mod.lfo3.rate", "mod.lfo4.rate" };
inline constexpr const char* lfoShape[4]   { "mod.lfo1.shape", "mod.lfo2.shape", "mod.lfo3.shape", "mod.lfo4.shape" };
inline constexpr const char* lfoSync[4]    { "mod.lfo1.sync", "mod.lfo2.sync", "mod.lfo3.sync", "mod.lfo4.sync" };
inline constexpr const char* lfoDivision[4]{ "mod.lfo1.division", "mod.lfo2.division", "mod.lfo3.division", "mod.lfo4.division" };
inline constexpr const char* lfoPhase[4]   { "mod.lfo1.phase", "mod.lfo2.phase", "mod.lfo3.phase", "mod.lfo4.phase" };

inline constexpr const char* jitterRate[2] { "mod.jit1.rate", "mod.jit2.rate" };
inline constexpr const char* jitterMode[2] { "mod.jit1.mode", "mod.jit2.mode" };
inline constexpr const char* jitterSmooth[2] { "mod.jit1.smooth", "mod.jit2.smooth" };

inline constexpr const char* seqRate[2]     { "mod.seq1.rate", "mod.seq2.rate" };
inline constexpr const char* seqSteps[2]    { "mod.seq1.steps", "mod.seq2.steps" };
inline constexpr const char* seqProbability[2] { "mod.seq1.probability", "mod.seq2.probability" };
inline constexpr const char* seqGlide[2]    { "mod.seq1.glide", "mod.seq2.glide" };
inline constexpr const char* seqPattern[2]  { "mod.seq1.pattern", "mod.seq2.pattern" };

inline constexpr auto envAttack     = "mod.env.attack";
inline constexpr auto envRelease    = "mod.env.release";
inline constexpr auto envSensitivity= "mod.env.sensitivity";

inline constexpr auto macro1        = "mod.macro1";
inline constexpr auto macro2        = "mod.macro2";
inline constexpr auto macro3        = "mod.macro3";
inline constexpr auto macro4        = "mod.macro4";
inline constexpr auto xyX           = "mod.xyX";
inline constexpr auto xyY           = "mod.xyY";

inline constexpr const char* modSourceID[8]
{
    "mod.r1.source", "mod.r2.source", "mod.r3.source", "mod.r4.source",
    "mod.r5.source", "mod.r6.source", "mod.r7.source", "mod.r8.source"
};

inline constexpr const char* modDestID[8]
{
    "mod.r1.dest", "mod.r2.dest", "mod.r3.dest", "mod.r4.dest",
    "mod.r5.dest", "mod.r6.dest", "mod.r7.dest", "mod.r8.dest"
};

inline constexpr const char* modDepthID[8]
{
    "mod.r1.depth", "mod.r2.depth", "mod.r3.depth", "mod.r4.depth",
    "mod.r5.depth", "mod.r6.depth", "mod.r7.depth", "mod.r8.depth"
};

inline constexpr const char* matrixSourceID[6]
{
    "matrix.r1.source", "matrix.r2.source", "matrix.r3.source",
    "matrix.r4.source", "matrix.r5.source", "matrix.r6.source"
};

inline constexpr const char* matrixDestID[6]
{
    "matrix.r1.dest", "matrix.r2.dest", "matrix.r3.dest",
    "matrix.r4.dest", "matrix.r5.dest", "matrix.r6.dest"
};

inline constexpr const char* matrixRouteDepthID[6]
{
    "matrix.r1.depth", "matrix.r2.depth", "matrix.r3.depth",
    "matrix.r4.depth", "matrix.r5.depth", "matrix.r6.depth"
};

inline constexpr const char* slotLevelID[8]
{
    "slot1.level", "slot2.level", "slot3.level", "slot4.level",
    "slot5.level", "slot6.level", "slot7.level", "slot8.level"
};

inline constexpr const char* slotPanID[8]
{
    "slot1.pan", "slot2.pan", "slot3.pan", "slot4.pan",
    "slot5.pan", "slot6.pan", "slot7.pan", "slot8.pan"
};

inline constexpr const char* slotPitchID[8]
{
    "slot1.pitch", "slot2.pitch", "slot3.pitch", "slot4.pitch",
    "slot5.pitch", "slot6.pitch", "slot7.pitch", "slot8.pitch"
};

inline constexpr const char* slotMuteID[8]
{
    "slot1.mute", "slot2.mute", "slot3.mute", "slot4.mute",
    "slot5.mute", "slot6.mute", "slot7.mute", "slot8.mute"
};

inline constexpr const char* slotSoloID[8]
{
    "slot1.solo", "slot2.solo", "slot3.solo", "slot4.solo",
    "slot5.solo", "slot6.solo", "slot7.solo", "slot8.solo"
};

inline constexpr const char* slotPositionID[8]
{
    "slot1.position", "slot2.position", "slot3.position", "slot4.position",
    "slot5.position", "slot6.position", "slot7.position", "slot8.position"
};

inline constexpr const char* slotSizeID[8]
{
    "slot1.size", "slot2.size", "slot3.size", "slot4.size",
    "slot5.size", "slot6.size", "slot7.size", "slot8.size"
};

inline constexpr const char* slotBlendID[8]
{
    "slot1.blend", "slot2.blend", "slot3.blend", "slot4.blend",
    "slot5.blend", "slot6.blend", "slot7.blend", "slot8.blend"
};

inline constexpr const char* slotDecayID[8]
{
    "slot1.decay", "slot2.decay", "slot3.decay", "slot4.decay",
    "slot5.decay", "slot6.decay", "slot7.decay", "slot8.decay"
};

inline constexpr const char* slotMotionID[8]
{
    "slot1.motion", "slot2.motion", "slot3.motion", "slot4.motion",
    "slot5.motion", "slot6.motion", "slot7.motion", "slot8.motion"
};

} // namespace id

//==============================================================================
// Choice lists
//==============================================================================
inline const juce::StringArray emphasisNames   { "SMOOTH", "WARM", "NEUTRAL", "BRIGHT", "AGGRESSIVE" };
inline const juce::StringArray rangeNames      { "BASS", "MELODY" };
inline const juce::StringArray scaleNames      { "CHROMATIC", "MAJOR", "MINOR", "DORIAN", "PHRYGIAN",
                                                 "MIXOLYDIAN", "PENTATONIC", "BLUES" };
inline const juce::StringArray noteNames       { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline const juce::StringArray motionNames     { "GLOBAL", "STATIC", "DRIFT", "RANDOM", "SEQUENCED" };
inline const juce::StringArray captureModeNames{ "THRESHOLD", "MANUAL", "MIDI" };
inline const juce::StringArray captureSourceNames { "MAIN", "SIDECHAIN" };
inline const juce::StringArray lfoShapeNames   { "SINE", "TRIANGLE", "SAW", "SQUARE", "S&H", "SMOOTH" };
inline const juce::StringArray divisionNames   { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T" };
inline const juce::StringArray jitterModeNames { "SMOOTH", "STEPPED" };
inline const juce::StringArray seqPatternNames { "RAMP", "SINE", "ALT", "RANDOM", "PULSE" };
inline const juce::StringArray filterTypeNames { "LP", "HP", "BP", "NOTCH" };
inline const juce::StringArray driveTypeNames  { "SATURATE", "FOLD", "CLIP" };

inline constexpr int emphasisCount = 5;
inline constexpr int rangeCount = 2;
inline constexpr int scaleCount = 8;
inline constexpr int motionCount = 5;
inline constexpr int captureModeCount = 3;
inline constexpr int lfoShapeCount = 6;
inline constexpr int divisionCount = 8;
inline constexpr int seqPatternCount = 5;
inline constexpr int filterTypeCount = 4;
inline constexpr int driveTypeCount = 3;

//==============================================================================
// Modulation sources
//==============================================================================
enum class ModSource : int
{
    none = 0,
    lfo1, lfo2, lfo3, lfo4,
    jitter1, jitter2,
    seq1, seq2,
    envelope,
    macro1, macro2, macro3, macro4,
    xyX, xyY,
    slot1, slot2, slot3, slot4, slot5, slot6, slot7, slot8,
    random,
    count
};

inline const juce::StringArray modSourceNames
{
    "OFF",
    "LFO 1", "LFO 2", "LFO 3", "LFO 4",
    "JITTER 1", "JITTER 2",
    "SEQ 1", "SEQ 2",
    "ENVELOPE",
    "MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4",
    "XY X", "XY Y",
    "SLOT 1 ENV", "SLOT 2 ENV", "SLOT 3 ENV", "SLOT 4 ENV",
    "SLOT 5 ENV", "SLOT 6 ENV", "SLOT 7 ENV", "SLOT 8 ENV",
    "RANDOM"
};

inline constexpr int numModSources = static_cast<int> (ModSource::count);

//==============================================================================
// Modulation destinations
//==============================================================================
enum class ModDest : int
{
    none = 0,
    aMorph, aSplit, aFormant, aDensity, aComp, aFundBoost, aColor, aShape,
    bAdditive, bGranular, bBlend, bGrainSize, bDensity, bPosition, bScan, bDecay,
    captureThreshold,
    filterCutoff, filterResonance, drive,
    reverbSize, reverbMix,
    width, matrixDepth, feedback, slotLevel, outputMix, orbitTilt,
    captureLength, slotPan,
    count
};

inline const juce::StringArray modDestNames
{
    "OFF",
    "A MORPH", "A ODD/EVEN", "A SHIFT", "A DENSITY", "A COMP", "A F-BOOST", "A COLOR", "A SHAPE",
    "B ADDITIVE", "B GRANULAR", "B BLEND", "B GRAIN", "B DENSITY", "B POSITION", "B SCAN", "B DECAY",
    "CAPTURE THRESHOLD",
    "FILTER CUTOFF", "FILTER RES", "DRIVE",
    "REVERB SIZE", "REVERB MIX",
    "STEREO WIDTH", "MATRIX DEPTH", "FEEDBACK", "SLOT LEVEL", "OUTPUT MIX", "ORBIT TILT",
    "CAPTURE LENGTH", "SLOT PAN"
};

inline constexpr int numModDests = static_cast<int> (ModDest::count);

//==============================================================================
// Mutation matrix
//==============================================================================
enum class MatrixSource : int
{
    none = 0,
    input, engineA, engineB, aPlusB, sample, feedback,
    count
};

inline const juce::StringArray matrixSourceNames
{
    "OFF", "INPUT", "RECONSTRUCT", "SUSTAIN", "A + B", "SAMPLE", "FEEDBACK"
};

enum class MatrixDest : int
{
    none = 0,
    engineAIn, engineBIn, filter, space, feedback,
    count
};

inline const juce::StringArray matrixDestNames
{
    "OFF", "A IN", "B IN", "FILTER", "SPACE", "FEEDBACK"
};

inline constexpr int numMatrixSources = static_cast<int> (MatrixSource::count);
inline constexpr int numMatrixDests = static_cast<int> (MatrixDest::count);
inline constexpr int numMatrixRoutes = 6;

//==============================================================================
// Scale tables
//==============================================================================
inline constexpr std::array<std::array<bool, 12>, scaleCount> scaleMasks
{{
    {{ true, true, true, true, true, true, true, true, true, true, true, true }}, // chromatic
    {{ true, false, true, false, true, true, false, true, false, true, false, true }}, // major
    {{ true, false, true, true, false, true, false, true, true, false, true, false }}, // minor
    {{ true, false, true, true, false, true, false, true, false, true, true, false }}, // dorian
    {{ true, true, false, true, false, true, false, true, true, false, true, false }}, // phrygian
    {{ true, false, true, false, true, true, false, true, false, true, false, true }}, // mixolydian
    {{ true, false, true, false, true, false, false, true, false, true, false, false }}, // pentatonic
    {{ true, false, false, true, false, true, false, true, true, false, false, true }}  // blues
}};

inline bool scaleContains (int scaleIndex, int pitchClass) noexcept
{
    const auto safeScale = juce::jlimit (0, scaleCount - 1, scaleIndex);
    const auto safePc = ((pitchClass % 12) + 12) % 12;
    return scaleMasks[(size_t) safeScale][(size_t) safePc];
}

juce::String slotParameter (int slotIndex, const char* property);
juce::String slotChoiceParameter (int slotIndex, const char* property);

} // namespace duplik8::params
