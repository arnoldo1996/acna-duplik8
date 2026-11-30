#include "Parameters.h"

namespace duplik8::params
{

using namespace juce;

namespace
{
    const StringArray notes = noteNames;

    void addFloat (AudioProcessorValueTreeState::ParameterLayout& layout,
                   const char* parameterID, const juce::String& name,
                   float minimum, float maximum, float interval,
                   float defaultValue, float skewCentre = 0.0f)
    {
        NormalisableRange<float> range { minimum, maximum, interval };

        if (skewCentre > 0.0f)
            range.setSkewForCentre (skewCentre);

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { parameterID, versionHint }, name, range, defaultValue));
    }

    void addBool (AudioProcessorValueTreeState::ParameterLayout& layout,
                  const char* parameterID, const juce::String& name, bool defaultValue)
    {
        layout.add (std::make_unique<AudioParameterBool> (
            ParameterID { parameterID, versionHint }, name, defaultValue));
    }

    void addChoice (AudioProcessorValueTreeState::ParameterLayout& layout,
                    const char* parameterID, const juce::String& name,
                    const StringArray& choices, int defaultIndex)
    {
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { parameterID, versionHint }, name, choices, defaultIndex));
    }

    void addInt (AudioProcessorValueTreeState::ParameterLayout& layout,
                 const char* parameterID, const juce::String& name,
                 int minimum, int maximum, int defaultValue)
    {
        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { parameterID, versionHint }, name, minimum, maximum, defaultValue));
    }
}

//==============================================================================
juce::String slotParameter (int slotIndex, const char* property)
{
    return "slot" + juce::String (juce::jlimit (0, numSlots - 1, slotIndex) + 1)
         + "." + property;
}

juce::String slotChoiceParameter (int slotIndex, const char* property)
{
    return slotParameter (slotIndex, property);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- Global ----------------------------------------------------------
    addFloat (layout, id::input,       "Input Gain",     -24.0f, 24.0f, 0.1f, 0.0f);
    addFloat (layout, id::output,      "Output Gain",    -24.0f, 12.0f, 0.1f, 0.0f);
    addFloat (layout, id::mix,         "Wet / Dry",        0.0f, 100.0f, 0.1f, 100.0f);
    addFloat (layout, id::dryLevel,    "Dry Level",        0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::aLevel,      "Reconstruct Level",0.0f, 100.0f, 0.1f, 100.0f);
    addFloat (layout, id::bLevel,      "Sustain Level",    0.0f, 100.0f, 0.1f, 85.0f);
    addBool  (layout, id::aMute,       "Mute Reconstruct", false);
    addBool  (layout, id::bMute,       "Mute Sustain",     false);

    // ---- Engine A: RECONSTRUCT ------------------------------------------
    addBool  (layout, id::aOn,         "Reconstruct On",   true);
    addFloat (layout, id::aMorph,      "Morph",             0.0f, 100.0f, 0.1f, 100.0f);
    addChoice(layout, id::aEmphasis,   "Emphasis",          emphasisNames, 2);
    addFloat (layout, id::aSplit,      "Odd / Even",        0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::aFormant,    "Formant Shift",   -24.0f, 24.0f, 0.01f, 0.0f);
    addFloat (layout, id::aDensity,    "Density",           0.0f, 100.0f, 0.1f, 70.0f);
    addFloat (layout, id::aComp,       "Spectral Comp",     0.0f, 100.0f, 0.1f, 30.0f);
    addFloat (layout, id::aFundBoost,  "Fundamental",       0.0f, 12.0f, 0.01f, 0.0f);
    addFloat (layout, id::aRoot,       "Root Isolate",      0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::aColor,      "Color",             0.0f, 100.0f, 0.1f, 0.0f);
    addChoice(layout, id::aRange,      "Tracking Range",    rangeNames, 1);
    addFloat (layout, id::aShape,      "Waveshape",         0.0f, 100.0f, 0.1f, 20.0f);
    addChoice(layout, id::aScaleRoot,  "Scale Root",        noteNames, 0);
    addChoice(layout, id::aScale,      "Scale",             scaleNames, 0);

    // ---- Engine B: SUSTAIN ----------------------------------------------
    addBool  (layout, id::bOn,         "Sustain On",        true);
    addFloat (layout, id::bAdditive,   "Additive",          0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::bGranular,   "Granular",          0.0f, 100.0f, 0.1f, 70.0f);
    addFloat (layout, id::bBlend,      "Grain / Resynth",   0.0f, 100.0f, 0.1f, 30.0f);
    addFloat (layout, id::bDuration,   "Sustain Duration",  0.0f, 100.0f, 0.1f, 100.0f);
    addFloat (layout, id::bDecay,      "Decay",             0.5f, 30.0f, 0.01f, 12.0f, 6.0f);
    addFloat (layout, id::bGrainSize,  "Grain Size",       10.0f, 500.0f, 0.1f, 120.0f, 120.0f);
    addFloat (layout, id::bDensity,    "Grain Density",     0.0f, 100.0f, 0.1f, 45.0f);
    addFloat (layout, id::bPosition,   "Grain Position",    0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::bScan,       "Scan Amount",       0.0f, 100.0f, 0.1f, 20.0f);
    addChoice(layout, id::bMotion,     "Motion",            motionNames, 1);
    addFloat (layout, id::bMotionRate, "Motion Rate",       0.02f, 10.0f, 0.001f, 0.3f, 1.0f);
    addFloat (layout, id::bSpread,     "Stereo Spread",     0.0f, 100.0f, 0.1f, 60.0f);
    addFloat (layout, id::bTransient,  "Transient Protect", 0.0f, 100.0f, 0.1f, 50.0f);

    // ---- Capture ---------------------------------------------------------
    addChoice(layout, id::captureMode,    "Capture Mode",  captureModeNames, 0);
    addFloat (layout, id::captureThreshold,"Threshold",    -72.0f, 0.0f, 0.1f, -24.0f);
    addFloat (layout, id::captureLength,  "Capture Length", 0.25f, 8.0f, 0.01f, 2.0f, 2.0f);
    addBool  (layout, id::captureFreeze,  "Freeze Captures", false);
    addChoice(layout, id::captureSelected,"Selected Slot", [] { StringArray a; for (int i = 0; i < numSlots; ++i) a.add (String (i + 1)); return a; }(), 0);
    addBool  (layout, id::captureAutoAdvance, "Auto Advance", true);
    addChoice(layout, id::captureSource,  "Capture Source", captureSourceNames, 0);

    // ---- Orbit -----------------------------------------------------------
    addBool  (layout, id::orbitFreeze,   "Freeze Orbit",   false);
    addFloat (layout, id::orbitAnimate,  "Orbit Animate",   0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::orbitRate,     "Orbit Rate",      0.05f, 8.0f, 0.001f, 0.4f, 1.0f);
    addFloat (layout, id::orbitTilt,     "Orbit Tilt",    -100.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::orbitSpread,   "Orbit Spread",     0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::orbitDetune,   "Orbit Detune",   -50.0f, 50.0f, 0.1f, 0.0f);

    // ---- Capture slots ---------------------------------------------------
    for (int slot = 0; slot < numSlots; ++slot)
    {
        const auto index = String (slot + 1);

        addFloat (layout, id::slotLevelID[slot],    ("Slot " + index + " Level"),   0.0f, 100.0f, 0.1f, 70.0f);
        addFloat (layout, id::slotPanID[slot],      ("Slot " + index + " Pan"),  -100.0f, 100.0f, 0.1f, 0.0f);
        addFloat (layout, id::slotPitchID[slot],    ("Slot " + index + " Pitch"), -24.0f, 24.0f, 0.01f, 0.0f);
        addBool  (layout, id::slotMuteID[slot],     ("Slot " + index + " Mute"), false);
        addBool  (layout, id::slotSoloID[slot],     ("Slot " + index + " Solo"), false);
        addFloat (layout, id::slotPositionID[slot], ("Slot " + index + " Position"), 0.0f, 100.0f, 0.1f, 50.0f);
        addFloat (layout, id::slotSizeID[slot],     ("Slot " + index + " Grain Size"), 0.0f, 100.0f, 0.1f, 50.0f);
        addFloat (layout, id::slotBlendID[slot],    ("Slot " + index + " Blend"), 0.0f, 100.0f, 0.1f, 30.0f);
        addFloat (layout, id::slotDecayID[slot],    ("Slot " + index + " Decay"), 0.0f, 100.0f, 0.1f, 50.0f);
        addChoice(layout, id::slotMotionID[slot],   ("Slot " + index + " Motion"), motionNames, 0);
    }

    // ---- Mutation matrix -------------------------------------------------
    addFloat (layout, id::matrixDepth,     "Matrix Depth",      0.0f, 100.0f, 0.1f, 100.0f);
    addFloat (layout, id::matrixFeedback,  "Matrix Feedback",   0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::matrixFbDelay,   "Feedback Delay",   10.0f, 1000.0f, 0.1f, 160.0f, 120.0f);
    addFloat (layout, id::matrixFbTone,    "Feedback Tone",     0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::matrixSampleLevel,"Sample Level",     0.0f, 100.0f, 0.1f, 70.0f);
    addBool  (layout, id::matrixSampleLoop,"Sample Loop",       true);

    for (int route = 0; route < numMatrixRoutes; ++route)
    {
        addChoice(layout, id::matrixSourceID[route], ("Matrix Route " + String (route + 1) + " Source"), matrixSourceNames, 0);
        addChoice(layout, id::matrixDestID[route],   ("Matrix Route " + String (route + 1) + " Destination"), matrixDestNames, 0);
        addFloat (layout, id::matrixRouteDepthID[route], ("Matrix Route " + String (route + 1) + " Depth"), -100.0f, 100.0f, 0.1f, 0.0f);
    }

    // ---- Modulation ------------------------------------------------------
    for (int lfo = 0; lfo < 4; ++lfo)
    {
        const auto n = String (lfo + 1);
        addFloat (layout, id::lfoRate[lfo],     ("LFO " + n + " Rate"), 0.01f, 20.0f, 0.001f, 0.5f, 1.0f);
        addChoice(layout, id::lfoShape[lfo],    ("LFO " + n + " Shape"), lfoShapeNames, 0);
        addBool  (layout, id::lfoSync[lfo],     ("LFO " + n + " Sync"), false);
        addChoice(layout, id::lfoDivision[lfo], ("LFO " + n + " Division"), divisionNames, 2);
        addFloat (layout, id::lfoPhase[lfo],    ("LFO " + n + " Phase"), 0.0f, 360.0f, 0.1f, 0.0f);
    }

    for (int jitter = 0; jitter < 2; ++jitter)
    {
        const auto n = String (jitter + 1);
        addFloat (layout, id::jitterRate[jitter],   ("Jitter " + n + " Rate"), 0.05f, 20.0f, 0.001f, 2.0f, 2.0f);
        addChoice(layout, id::jitterMode[jitter],   ("Jitter " + n + " Mode"), jitterModeNames, 0);
        addFloat (layout, id::jitterSmooth[jitter], ("Jitter " + n + " Smooth"), 0.0f, 100.0f, 0.1f, 50.0f);
    }

    for (int seq = 0; seq < 2; ++seq)
    {
        const auto n = String (seq + 1);
        addFloat (layout, id::seqRate[seq],        ("Sequencer " + n + " Rate"), 0.05f, 10.0f, 0.001f, 0.5f, 1.0f);
        addInt   (layout, id::seqSteps[seq],       ("Sequencer " + n + " Steps"), 2, 16, 8);
        addFloat (layout, id::seqProbability[seq], ("Sequencer " + n + " Probability"), 0.0f, 100.0f, 0.1f, 100.0f);
        addFloat (layout, id::seqGlide[seq],       ("Sequencer " + n + " Glide"), 0.0f, 100.0f, 0.1f, 20.0f);
        addChoice(layout, id::seqPattern[seq],     ("Sequencer " + n + " Pattern"), seqPatternNames, 0);
    }

    addFloat (layout, id::envAttack,      "Envelope Attack",      1.0f, 500.0f, 0.1f, 20.0f, 50.0f);
    addFloat (layout, id::envRelease,     "Envelope Release",    20.0f, 2000.0f, 0.1f, 220.0f, 220.0f);
    addFloat (layout, id::envSensitivity, "Envelope Sensitivity",  0.0f, 100.0f, 0.1f, 60.0f);

    addFloat (layout, id::macro1, "Macro 1", 0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::macro2, "Macro 2", 0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::macro3, "Macro 3", 0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::macro4, "Macro 4", 0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::xyX, "XY X", 0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::xyY, "XY Y", 0.0f, 100.0f, 0.1f, 50.0f);

    for (int route = 0; route < 8; ++route)
    {
        addChoice(layout, id::modSourceID[route], ("Mod Route " + String (route + 1) + " Source"), modSourceNames, 0);
        addChoice(layout, id::modDestID[route],   ("Mod Route " + String (route + 1) + " Destination"), modDestNames, 0);
        addFloat (layout, id::modDepthID[route],  ("Mod Route " + String (route + 1) + " Depth"), -100.0f, 100.0f, 0.1f, 0.0f);
    }

    // ---- Effects ---------------------------------------------------------
    addBool  (layout, id::fxFilterOn,    "Filter On",     true);
    addChoice(layout, id::fxFilterType,  "Filter Type",   filterTypeNames, 0);
    addFloat (layout, id::fxCutoff,      "Filter Cutoff",  20.0f, 20000.0f, 0.1f, 12000.0f, 1000.0f);
    addFloat (layout, id::fxResonance,   "Filter Resonance", 0.0f, 100.0f, 0.1f, 15.0f);
    addFloat (layout, id::fxFilterDrive, "Filter Drive",   0.0f, 100.0f, 0.1f, 10.0f);

    addBool  (layout, id::fxDriveOn,     "Drive On",      false);
    addChoice(layout, id::fxDriveType,   "Drive Type",    driveTypeNames, 0);
    addFloat (layout, id::fxDrive,       "Drive",          0.0f, 100.0f, 0.1f, 20.0f);

    addFloat (layout, id::fxFeedback,    "FX Feedback",    0.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::fxFbDelay,     "FX Delay",      20.0f, 1000.0f, 0.1f, 280.0f, 200.0f);
    addFloat (layout, id::fxFbDamp,      "FX Damping",     0.0f, 100.0f, 0.1f, 50.0f);

    addBool  (layout, id::fxSpaceOn,     "Space On",      true);
    addFloat (layout, id::fxReverbSize,  "Reverb Size",    0.0f, 100.0f, 0.1f, 45.0f);
    addFloat (layout, id::fxReverbDamp,  "Reverb Damp",    0.0f, 100.0f, 0.1f, 50.0f);
    addFloat (layout, id::fxReverbMod,   "Reverb Mod",     0.0f, 100.0f, 0.1f, 20.0f);
    addBool  (layout, id::fxReverbFreeze,"Reverb Freeze",  false);
    addFloat (layout, id::fxReverbMix,   "Reverb Mix",     0.0f, 100.0f, 0.1f, 22.0f);

    addFloat (layout, id::fxWidth,       "Stereo Width",   0.0f, 200.0f, 0.1f, 100.0f);
    addFloat (layout, id::fxMidSide,     "Mid / Side",   -100.0f, 100.0f, 0.1f, 0.0f);
    addFloat (layout, id::fxDynamics,    "Dynamics",       0.0f, 100.0f, 0.1f, 30.0f);
    addFloat (layout, id::fxTransient,   "Transient",    -100.0f, 100.0f, 0.1f, 0.0f);
    addBool  (layout, id::fxLimiter,     "Limiter",        true);
    addFloat (layout, id::fxMix,         "FX Mix",         0.0f, 100.0f, 0.1f, 100.0f);
    addFloat (layout, id::fxGain,        "FX Gain",       -12.0f, 12.0f, 0.1f, 0.0f);

    return layout;
}

//==============================================================================
double divisionBeats (int divisionIndex) noexcept
{
    static constexpr double beats[] { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.5, 0.75 };
    return beats[juce::jlimit (0, divisionCount - 1, divisionIndex)];
}

//==============================================================================
juce::String formatParameter (const juce::String& parameterID, float value)
{
    auto oneDecimal = [] (float v) { return juce::String (v, 1); };

    if (parameterID == id::input || parameterID == id::output
        || parameterID == id::captureThreshold || parameterID == id::aFundBoost
        || parameterID == id::fxGain)
    {
        return juce::String (value, value == (int) value ? 0 : 1) + " dB";
    }

    if (parameterID == id::captureLength)
        return juce::String (value, 2) + " s";

    if (parameterID == id::bGrainSize)
        return juce::String ((int) std::round (value)) + " ms";

    if (parameterID == id::fxCutoff)
        return value >= 1000.0f ? juce::String (value / 1000.0f, 2) + " kHz"
                                : juce::String ((int) std::round (value)) + " Hz";

    if (parameterID == id::matrixFbDelay || parameterID == id::fxFbDelay)
        return juce::String ((int) std::round (value)) + " ms";

    if (parameterID == id::envAttack || parameterID == id::envRelease)
        return juce::String ((int) std::round (value)) + " ms";

    if (parameterID == id::aFormant
        || (parameterID.startsWith ("slot") && parameterID.endsWith (".pitch")))
    {
        return (value >= 0.0f ? "+" : "") + juce::String (value, value == (int) value ? 0 : 1) + " st";
    }

    if (parameterID == id::fxWidth)
        return juce::String ((int) std::round (value)) + "%";

    if (parameterID == id::aSplit)
        return value < 49.9f ? juce::String ((int) std::round (100.0f - value)) + " ODD"
             : value > 50.1f ? juce::String ((int) std::round (value)) + " EVEN"
             : "BALANCED";

    if (parameterID == id::bDuration)
        return value >= 99.5f ? "INFINITE" : oneDecimal (value) + "%";

    if (parameterID == id::bMotionRate || parameterID == id::orbitRate
        || parameterID.startsWith ("mod.lfo") && parameterID.endsWith (".rate")
        || parameterID.startsWith ("mod.jit") && parameterID.endsWith (".rate")
        || parameterID.startsWith ("mod.seq") && parameterID.endsWith (".rate"))
    {
        return juce::String (value, 2) + " Hz";
    }

    if (parameterID == id::bDecay)
        return oneDecimal (value) + " s";

    if (parameterID == id::orbitDetune)
        return (value >= 0.0f ? "+" : "") + juce::String ((int) std::round (value)) + " ct";

    if (parameterID == id::fxMidSide || parameterID == id::orbitTilt
        || parameterID == id::fxTransient)
    {
        return (value > 0.0f ? "+" : "") + juce::String ((int) std::round (value));
    }

    if (parameterID.endsWith (".pan"))
        return (value > 0.0f ? "R " : value < 0.0f ? "L " : "") + juce::String ((int) std::round (std::abs (value)));

    return juce::String ((int) std::round (value)) + "%";
}

//==============================================================================
juce::String modSourceShortName (int sourceIndex)
{
    const auto safe = juce::jlimit (0, numModSources - 1, sourceIndex);
    return modSourceNames[safe];
}

juce::String modDestShortName (int destIndex)
{
    const auto safe = juce::jlimit (0, numModDests - 1, destIndex);
    return modDestNames[safe];
}

//==============================================================================
ModDest modulationDestinationForParameter (const juce::String& parameterID) noexcept
{
    if (parameterID == id::aMorph)      return ModDest::aMorph;
    if (parameterID == id::aSplit)      return ModDest::aSplit;
    if (parameterID == id::aFormant)    return ModDest::aFormant;
    if (parameterID == id::aDensity)    return ModDest::aDensity;
    if (parameterID == id::aComp)       return ModDest::aComp;
    if (parameterID == id::aFundBoost)  return ModDest::aFundBoost;
    if (parameterID == id::aColor)      return ModDest::aColor;
    if (parameterID == id::aShape)      return ModDest::aShape;
    if (parameterID == id::bAdditive)   return ModDest::bAdditive;
    if (parameterID == id::bGranular)   return ModDest::bGranular;
    if (parameterID == id::bBlend)      return ModDest::bBlend;
    if (parameterID == id::bGrainSize)  return ModDest::bGrainSize;
    if (parameterID == id::bDensity)    return ModDest::bDensity;
    if (parameterID == id::bPosition)   return ModDest::bPosition;
    if (parameterID == id::bScan)       return ModDest::bScan;
    if (parameterID == id::bDecay)      return ModDest::bDecay;
    if (parameterID == id::captureThreshold) return ModDest::captureThreshold;
    if (parameterID == id::fxCutoff)    return ModDest::filterCutoff;
    if (parameterID == id::fxResonance) return ModDest::filterResonance;
    if (parameterID == id::fxDrive)     return ModDest::drive;
    if (parameterID == id::fxReverbSize)return ModDest::reverbSize;
    if (parameterID == id::fxReverbMix) return ModDest::reverbMix;
    if (parameterID == id::fxWidth)     return ModDest::width;
    if (parameterID == id::matrixDepth) return ModDest::matrixDepth;
    if (parameterID == id::fxFeedback)  return ModDest::feedback;
    if (parameterID == id::bLevel)      return ModDest::slotLevel;
    if (parameterID == id::mix)         return ModDest::outputMix;
    if (parameterID == id::orbitTilt)   return ModDest::orbitTilt;
    if (parameterID == id::captureLength) return ModDest::captureLength;

    if (parameterID.startsWith ("slot") && parameterID.endsWith (".level"))
        return ModDest::slotLevel;

    if (parameterID.startsWith ("slot") && parameterID.endsWith (".pan"))
        return ModDest::slotPan;

    return ModDest::none;
}

bool isModulatable (const juce::String& parameterID) noexcept
{
    return modulationDestinationForParameter (parameterID) != ModDest::none;
}

} // namespace duplik8::params
