#include "PluginProcessor.h"

#include "PluginEditor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>

namespace duplik8
{

namespace
{
    struct FactoryPreset
    {
        juce::String name;
        juce::String description;
        std::vector<std::pair<juce::String, float>> values;
    };

    const std::array<FactoryPreset, 8>& factoryPresets()
    {
        static const std::array<FactoryPreset, 8> presets
        {{
            { "INIT SPECTRUM",
              "A neutral starting point: full reconstruct, gentle sustain, clean filter and space.",
              { { params::id::aMorph, 100.0f }, { params::id::aDensity, 70.0f },
                { params::id::aComp, 30.0f }, { params::id::aShape, 20.0f },
                { params::id::bAdditive, 50.0f }, { params::id::bGranular, 70.0f },
                { params::id::bBlend, 30.0f }, { params::id::bDuration, 100.0f },
                { params::id::bLevel, 85.0f }, { params::id::matrixDepth, 100.0f },
                { params::id::fxFilterOn, 1.0f }, { params::id::fxCutoff, 12000.0f },
                { params::id::fxSpaceOn, 1.0f }, { params::id::fxReverbMix, 22.0f },
                { params::id::mix, 100.0f }, { params::id::captureLength, 2.0f } } },

            { "BASS RECONSTRUCTION",
              "Bass-range tracking, retuned fundamentals and a compressed harmonic stack.",
              { { params::id::aRange, 0.0f }, { params::id::aMorph, 100.0f },
                { params::id::aEmphasis, 1.0f }, { params::id::aSplit, 55.0f },
                { params::id::aFormant, -2.0f }, { params::id::aDensity, 80.0f },
                { params::id::aComp, 55.0f }, { params::id::aFundBoost, 6.0f },
                { params::id::aColor, 100.0f }, { params::id::aScale, 0.0f },
                { params::id::aShape, 30.0f }, { params::id::bAdditive, 30.0f },
                { params::id::bGranular, 45.0f }, { params::id::bBlend, 45.0f },
                { params::id::bDuration, 100.0f }, { params::id::bGrainSize, 90.0f },
                { params::id::bDensity, 40.0f }, { params::id::bScan, 10.0f },
                { params::id::bMotion, 1.0f }, { params::id::bSpread, 25.0f },
                { params::id::bTransient, 65.0f }, { params::id::bLevel, 55.0f },
                { params::id::fxCutoff, 7000.0f }, { params::id::fxReverbMix, 10.0f },
                { params::id::fxWidth, 80.0f }, { params::id::captureLength, 2.0f } } },

            { "INFINITE CATHEDRAL",
              "Long captures, additive tide at full sustain and a wide frozen space.",
              { { params::id::aMorph, 100.0f }, { params::id::aEmphasis, 0.0f },
                { params::id::aDensity, 60.0f }, { params::id::aComp, 40.0f },
                { params::id::bAdditive, 80.0f }, { params::id::bGranular, 60.0f },
                { params::id::bBlend, 65.0f }, { params::id::bDuration, 100.0f },
                { params::id::bDecay, 20.0f }, { params::id::bGrainSize, 260.0f },
                { params::id::bDensity, 35.0f }, { params::id::bScan, 40.0f },
                { params::id::bMotion, 2.0f }, { params::id::bMotionRate, 0.12f },
                { params::id::bSpread, 90.0f }, { params::id::bTransient, 30.0f },
                { params::id::aLevel, 90.0f }, { params::id::bLevel, 90.0f },
                { params::id::fxReverbSize, 82.0f }, { params::id::fxReverbDamp, 40.0f },
                { params::id::fxReverbMod, 40.0f }, { params::id::fxReverbMix, 48.0f },
                { params::id::fxWidth, 135.0f }, { params::id::captureLength, 4.0f } } },

            { "GLASS MUTATION",
              "Reconstruct feeds sustain: bright shifted partials with animated orbit movement.",
              { { params::id::aEmphasis, 3.0f }, { params::id::aSplit, 78.0f },
                { params::id::aFormant, 7.0f }, { params::id::aDensity, 90.0f },
                { params::id::aComp, 15.0f }, { params::id::aColor, 35.0f },
                { params::id::aScale, 2.0f }, { params::id::aShape, 45.0f },
                { params::id::orbitAnimate, 35.0f }, { params::id::orbitTilt, 18.0f },
                { params::id::bAdditive, 65.0f }, { params::id::bGranular, 55.0f },
                { params::id::bBlend, 55.0f }, { params::id::bGrainSize, 60.0f },
                { params::id::bSpread, 80.0f }, { params::id::matrixDepth, 100.0f },
                { params::id::matrixSourceID[0], 2.0f }, { params::id::matrixDestID[0], 2.0f },
                { params::id::matrixRouteDepthID[0], 55.0f },
                { params::id::fxReverbMix, 30.0f }, { params::id::fxWidth, 145.0f } } },

            { "GRANULAR TIDE",
              "A random, wide grain cloud with the additive layer low and the filter closing.",
              { { params::id::aMorph, 70.0f }, { params::id::aLevel, 65.0f },
                { params::id::bAdditive, 18.0f }, { params::id::bGranular, 100.0f },
                { params::id::bBlend, 8.0f }, { params::id::bDuration, 100.0f },
                { params::id::bGrainSize, 90.0f }, { params::id::bDensity, 72.0f },
                { params::id::bPosition, 50.0f }, { params::id::bScan, 70.0f },
                { params::id::bMotion, 3.0f }, { params::id::bMotionRate, 1.2f },
                { params::id::bSpread, 95.0f }, { params::id::bTransient, 70.0f },
                { params::id::bLevel, 100.0f }, { params::id::fxFilterType, 0.0f },
                { params::id::fxCutoff, 6000.0f }, { params::id::fxResonance, 22.0f },
                { params::id::fxReverbMix, 35.0f }, { params::id::fxWidth, 150.0f } } },

            { "ODD HARMONICS",
              "Odd-only partials, aggressive emphasis and a driven edge.",
              { { params::id::aSplit, 0.0f }, { params::id::aEmphasis, 4.0f },
                { params::id::aDensity, 85.0f }, { params::id::aComp, 18.0f },
                { params::id::aShape, 60.0f }, { params::id::aRoot, 15.0f },
                { params::id::aFormant, 3.0f }, { params::id::aFundBoost, 3.0f },
                { params::id::fxDriveOn, 1.0f }, { params::id::fxDrive, 25.0f },
                { params::id::fxDriveType, 0.0f }, { params::id::fxWidth, 140.0f },
                { params::id::fxReverbMix, 15.0f } } },

            { "FROZEN ORBIT",
              "The harmonic structure holds while sustain feeds itself through the matrix.",
              { { params::id::orbitFreeze, 1.0f }, { params::id::aMorph, 100.0f },
                { params::id::aDensity, 100.0f }, { params::id::aSplit, 30.0f },
                { params::id::aComp, 45.0f }, { params::id::aShape, 25.0f },
                { params::id::bAdditive, 80.0f }, { params::id::bGranular, 40.0f },
                { params::id::bBlend, 78.0f }, { params::id::bDuration, 100.0f },
                { params::id::fxReverbFreeze, 1.0f }, { params::id::fxReverbSize, 70.0f },
                { params::id::fxReverbMix, 38.0f }, { params::id::matrixFeedback, 42.0f },
                { params::id::matrixFbDelay, 220.0f }, { params::id::matrixDepth, 100.0f },
                { params::id::matrixSourceID[0], 3.0f }, { params::id::matrixDestID[0], 2.0f },
                { params::id::matrixRouteDepthID[0], 35.0f },
                { params::id::fxWidth, 120.0f } } },

            { "DEAD SIGNAL",
              "Grain shards, foldback drive and an unstable feedback loop, held by the limiter.",
              { { params::id::aMorph, 60.0f }, { params::id::aEmphasis, 4.0f },
                { params::id::aSplit, 20.0f }, { params::id::bAdditive, 0.0f },
                { params::id::bGranular, 100.0f }, { params::id::bBlend, 0.0f },
                { params::id::bGrainSize, 40.0f }, { params::id::bDensity, 80.0f },
                { params::id::bTransient, 100.0f }, { params::id::bSpread, 40.0f },
                { params::id::fxDriveOn, 1.0f }, { params::id::fxDriveType, 1.0f },
                { params::id::fxDrive, 65.0f }, { params::id::fxFeedback, 55.0f },
                { params::id::fxFbDelay, 190.0f }, { params::id::fxFbDamp, 45.0f },
                { params::id::fxCutoff, 2500.0f }, { params::id::fxResonance, 30.0f },
                { params::id::fxFilterDrive, 40.0f }, { params::id::fxWidth, 55.0f },
                { params::id::fxLimiter, 1.0f }, { params::id::mix, 100.0f } } }
        }};

        return presets;
    }
}

//==============================================================================
Duplik8AudioProcessor::Duplik8AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, &undoManager, "PARAMETERS", params::createLayout())
{
    for (auto& gain : orbitGains)
        gain.store (1.0f, std::memory_order_relaxed);

    emptyBuffer.setSize (0, 0);

    abStates[0] = parameters.copyState();
    addOrbitToState (abStates[0]);
    addMorphToState (abStates[0]);
    abValid[0] = true;
    activeAB = 0;
}

Duplik8AudioProcessor::~Duplik8AudioProcessor() = default;

//==============================================================================
void Duplik8AudioProcessor::prepareBuffers (int blockSize)
{
    maximumBlock = juce::jmax (256, blockSize);

    dryBuffer.setSize (2, maximumBlock, false, true, false);
    sidechainBuffer.setSize (2, maximumBlock, false, true, false);
    aInputBuffer.setSize (2, maximumBlock, false, true, false);
    bInputBuffer.setSize (2, maximumBlock, false, true, false);
    additiveBuffer.setSize (2, maximumBlock, false, true, false);
    aBuffer.setSize (2, maximumBlock, false, true, false);
    bBuffer.setSize (2, maximumBlock, false, true, false);
    finalBuffer.setSize (2, maximumBlock, false, true, false);
    monoBuffer.setSize (1, maximumBlock, false, true, false);

    dryBuffer.clear();
    sidechainBuffer.clear();
    aInputBuffer.clear();
    bInputBuffer.clear();
    additiveBuffer.clear();
    aBuffer.clear();
    bBuffer.clear();
    finalBuffer.clear();
    monoBuffer.clear();
}

void Duplik8AudioProcessor::ensureCapacity (int numSamples)
{
    if (numSamples <= maximumBlock)
        return;

    prepareBuffers (numSamples);

    reconstruct.prepare (currentSampleRate, maximumBlock);
    sustain.prepare (currentSampleRate, maximumBlock);
    matrix.prepare (currentSampleRate, maximumBlock);
    effects.prepare (currentSampleRate, maximumBlock);
}

void Duplik8AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = juce::jmax (8000.0, sampleRate);
    currentBlockSize = samplesPerBlock;

    prepareBuffers (juce::jmax (samplesPerBlock, 8192));

    pitchTracker.prepare (currentSampleRate);
    analyzer.prepare (currentSampleRate);
    captures.prepare (currentSampleRate);
    reconstruct.prepare (currentSampleRate, maximumBlock);
    sustain.prepare (currentSampleRate, maximumBlock);
    matrix.prepare (currentSampleRate, maximumBlock);
    modulation.prepare (currentSampleRate);
    effects.prepare (currentSampleRate, maximumBlock);

    pitchCounter = 0;
    sidechainActive = false;
    inputPeak.store (0.0f);
    outputPeak.store (0.0f);
    cpuLoad.store (0.0f);
}

void Duplik8AudioProcessor::releaseResources()
{
    pitchTracker.reset();
    analyzer.reset();
    reconstruct.reset();
    sustain.reset();
    matrix.reset();
    modulation.reset();
    effects.reset();
}

bool Duplik8AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    const auto sidechain = layouts.getChannelSet (true, 1);

    if (! sidechain.isDisabled() && sidechain != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

//==============================================================================
void Duplik8AudioProcessor::readParameters (params::ParamSnapshot& snapshot) const
{
    const auto value = [this] (const char* parameterID, float fallback)
    {
        if (const auto* raw = parameters.getRawParameterValue (parameterID))
            return raw->load (std::memory_order_relaxed);

        return fallback;
    };

    const auto choice = [&value] (const char* parameterID, int fallback)
    {
        return juce::jlimit (0, 255, (int) std::lround (value (parameterID, (float) fallback)));
    };

    const auto flag = [&value] (const char* parameterID, bool fallback)
    {
        return value (parameterID, fallback ? 1.0f : 0.0f) > 0.5f;
    };

    snapshot.global.inputGainDb = value (params::id::input, 0.0f);
    snapshot.global.outputGainDb = value (params::id::output, 0.0f);
    snapshot.global.mix = value (params::id::mix, 100.0f);
    snapshot.global.dryLevel = value (params::id::dryLevel, 0.0f);
    snapshot.global.aLevel = value (params::id::aLevel, 100.0f);
    snapshot.global.bLevel = value (params::id::bLevel, 85.0f);
    snapshot.global.aMute = flag (params::id::aMute, false);
    snapshot.global.bMute = flag (params::id::bMute, false);

    snapshot.reconstruct.on = flag (params::id::aOn, true);
    snapshot.reconstruct.morph = value (params::id::aMorph, 100.0f);
    snapshot.reconstruct.emphasis = choice (params::id::aEmphasis, 2);
    snapshot.reconstruct.split = value (params::id::aSplit, 50.0f);
    snapshot.reconstruct.formant = value (params::id::aFormant, 0.0f);
    snapshot.reconstruct.density = value (params::id::aDensity, 70.0f);
    snapshot.reconstruct.comp = value (params::id::aComp, 30.0f);
    snapshot.reconstruct.fundBoostDb = value (params::id::aFundBoost, 0.0f);
    snapshot.reconstruct.root = value (params::id::aRoot, 0.0f);
    snapshot.reconstruct.color = value (params::id::aColor, 0.0f);
    snapshot.reconstruct.range = choice (params::id::aRange, 1);
    snapshot.reconstruct.shape = value (params::id::aShape, 20.0f);
    snapshot.reconstruct.scaleRoot = choice (params::id::aScaleRoot, 0);
    snapshot.reconstruct.scale = choice (params::id::aScale, 0);
    snapshot.reconstruct.orbitFreeze = flag (params::id::orbitFreeze, false);
    snapshot.reconstruct.orbitAnimate = value (params::id::orbitAnimate, 0.0f);
    snapshot.reconstruct.orbitRate = value (params::id::orbitRate, 0.4f);
    snapshot.reconstruct.orbitTilt = value (params::id::orbitTilt, 0.0f);
    snapshot.reconstruct.orbitSpread = value (params::id::orbitSpread, 0.0f);
    snapshot.reconstruct.orbitDetune = value (params::id::orbitDetune, 0.0f);

    for (int band = 0; band < params::numOrbitBands; ++band)
        snapshot.reconstruct.orbitGain[(size_t) band] = orbitGains[(size_t) band].load (std::memory_order_relaxed);

    snapshot.sustain.on = flag (params::id::bOn, true);
    snapshot.sustain.additive = value (params::id::bAdditive, 50.0f);
    snapshot.sustain.granular = value (params::id::bGranular, 70.0f);
    snapshot.sustain.blend = value (params::id::bBlend, 30.0f);
    snapshot.sustain.duration = value (params::id::bDuration, 100.0f);
    snapshot.sustain.decay = value (params::id::bDecay, 12.0f);
    snapshot.sustain.grainSizeMs = value (params::id::bGrainSize, 120.0f);
    snapshot.sustain.density = value (params::id::bDensity, 45.0f);
    snapshot.sustain.position = value (params::id::bPosition, 50.0f);
    snapshot.sustain.scan = value (params::id::bScan, 20.0f);
    snapshot.sustain.motion = choice (params::id::bMotion, 1);
    snapshot.sustain.motionRate = value (params::id::bMotionRate, 0.3f);
    snapshot.sustain.spread = value (params::id::bSpread, 60.0f);
    snapshot.sustain.transient = value (params::id::bTransient, 50.0f);

    for (int slot = 0; slot < params::numSlots; ++slot)
    {
        auto& target = snapshot.sustain.slots[(size_t) slot];
        target.level = value (params::id::slotLevelID[slot], 70.0f);
        target.pan = value (params::id::slotPanID[slot], 0.0f);
        target.pitch = value (params::id::slotPitchID[slot], 0.0f);
        target.mute = flag (params::id::slotMuteID[slot], false);
        target.solo = flag (params::id::slotSoloID[slot], false);
        target.position = value (params::id::slotPositionID[slot], 50.0f);
        target.size = value (params::id::slotSizeID[slot], 50.0f);
        target.blend = value (params::id::slotBlendID[slot], 30.0f);
        target.decay = value (params::id::slotDecayID[slot], 50.0f);
        target.motion = choice (params::id::slotMotionID[slot], 0);
    }

    snapshot.capture.mode = choice (params::id::captureMode, 0);
    snapshot.capture.thresholdDb = value (params::id::captureThreshold, -24.0f);
    snapshot.capture.lengthSeconds = value (params::id::captureLength, 2.0f);
    snapshot.capture.freeze = flag (params::id::captureFreeze, false);
    snapshot.capture.selected = choice (params::id::captureSelected, 0);
    snapshot.capture.autoAdvance = flag (params::id::captureAutoAdvance, true);
    snapshot.capture.source = choice (params::id::captureSource, 0);

    snapshot.matrix.depth = value (params::id::matrixDepth, 100.0f);
    snapshot.matrix.feedback = value (params::id::matrixFeedback, 0.0f);
    snapshot.matrix.fbDelayMs = value (params::id::matrixFbDelay, 160.0f);
    snapshot.matrix.fbTone = value (params::id::matrixFbTone, 50.0f);
    snapshot.matrix.sampleLevel = value (params::id::matrixSampleLevel, 70.0f);
    snapshot.matrix.sampleLoop = flag (params::id::matrixSampleLoop, true);

    for (int route = 0; route < params::numMatrixRoutes; ++route)
    {
        auto& target = snapshot.matrix.routes[(size_t) route];
        target.source = choice (params::id::matrixSourceID[route], 0);
        target.destination = choice (params::id::matrixDestID[route], 0);
        target.depth = value (params::id::matrixRouteDepthID[route], 0.0f);
    }

    snapshot.fx.filterOn = flag (params::id::fxFilterOn, true);
    snapshot.fx.filterType = choice (params::id::fxFilterType, 0);
    snapshot.fx.cutoff = value (params::id::fxCutoff, 12000.0f);
    snapshot.fx.resonance = value (params::id::fxResonance, 15.0f);
    snapshot.fx.filterDrive = value (params::id::fxFilterDrive, 10.0f);
    snapshot.fx.driveOn = flag (params::id::fxDriveOn, false);
    snapshot.fx.driveType = choice (params::id::fxDriveType, 0);
    snapshot.fx.drive = value (params::id::fxDrive, 20.0f);
    snapshot.fx.feedback = value (params::id::fxFeedback, 0.0f);
    snapshot.fx.fbDelayMs = value (params::id::fxFbDelay, 280.0f);
    snapshot.fx.fbDamp = value (params::id::fxFbDamp, 50.0f);
    snapshot.fx.spaceOn = flag (params::id::fxSpaceOn, true);
    snapshot.fx.reverbSize = value (params::id::fxReverbSize, 45.0f);
    snapshot.fx.reverbDamp = value (params::id::fxReverbDamp, 50.0f);
    snapshot.fx.reverbMod = value (params::id::fxReverbMod, 20.0f);
    snapshot.fx.reverbFreeze = flag (params::id::fxReverbFreeze, false);
    snapshot.fx.reverbMix = value (params::id::fxReverbMix, 22.0f);
    snapshot.fx.width = value (params::id::fxWidth, 100.0f);
    snapshot.fx.midSide = value (params::id::fxMidSide, 0.0f);
    snapshot.fx.dynamics = value (params::id::fxDynamics, 30.0f);
    snapshot.fx.transient = value (params::id::fxTransient, 0.0f);
    snapshot.fx.limiter = flag (params::id::fxLimiter, true);
    snapshot.fx.mix = value (params::id::fxMix, 100.0f);
    snapshot.fx.gainDb = value (params::id::fxGain, 0.0f);

    for (int index = 0; index < 4; ++index)
    {
        auto& lfo = snapshot.mod.lfo[(size_t) index];
        lfo.rate = value (params::id::lfoRate[index], 0.5f);
        lfo.shape = choice (params::id::lfoShape[index], 0);
        lfo.sync = flag (params::id::lfoSync[index], false);
        lfo.division = choice (params::id::lfoDivision[index], 2);
        lfo.phase = value (params::id::lfoPhase[index], 0.0f);
    }

    for (int index = 0; index < 2; ++index)
    {
        auto& jitter = snapshot.mod.jitter[(size_t) index];
        jitter.rate = value (params::id::jitterRate[index], 2.0f);
        jitter.mode = choice (params::id::jitterMode[index], 0);
        jitter.smooth = value (params::id::jitterSmooth[index], 50.0f);

        auto& seq = snapshot.mod.seq[(size_t) index];
        seq.rate = value (params::id::seqRate[index], 0.5f);
        seq.steps = choice (params::id::seqSteps[index], 8);
        seq.probability = value (params::id::seqProbability[index], 100.0f);
        seq.glide = value (params::id::seqGlide[index], 20.0f);
        seq.pattern = choice (params::id::seqPattern[index], 0);
    }

    snapshot.mod.envAttackMs = value (params::id::envAttack, 20.0f);
    snapshot.mod.envReleaseMs = value (params::id::envRelease, 220.0f);
    snapshot.mod.envSensitivity = value (params::id::envSensitivity, 60.0f);

    for (int route = 0; route < 8; ++route)
    {
        auto& target = snapshot.mod.routes[(size_t) route];
        target.source = choice (params::id::modSourceID[route], 0);
        target.destination = choice (params::id::modDestID[route], 0);
        target.depth = value (params::id::modDepthID[route], 0.0f);
    }

    snapshot.mod.macros[0] = value (params::id::macro1, 0.0f);
    snapshot.mod.macros[1] = value (params::id::macro2, 0.0f);
    snapshot.mod.macros[2] = value (params::id::macro3, 0.0f);
    snapshot.mod.macros[3] = value (params::id::macro4, 0.0f);
    snapshot.mod.xyX = value (params::id::xyX, 50.0f);
    snapshot.mod.xyY = value (params::id::xyY, 50.0f);

    snapshot.orbitFreeze = snapshot.reconstruct.orbitFreeze;
}

void Duplik8AudioProcessor::applyModulation (params::ParamSnapshot& snapshot,
                                             const std::array<float, params::numModDests>& destinations) const
{
    const auto mod = [&destinations] (params::ModDest destination)
    {
        return destinations[(size_t) destination];
    };

    const auto apply = [] (float base, float offset, float minimum, float maximum)
    {
        return juce::jlimit (minimum, maximum, base + offset);
    };

    snapshot.reconstruct.morph = apply (snapshot.reconstruct.morph, mod (params::ModDest::aMorph) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.split = apply (snapshot.reconstruct.split, mod (params::ModDest::aSplit) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.formant = apply (snapshot.reconstruct.formant, mod (params::ModDest::aFormant) * 24.0f, -24.0f, 24.0f);
    snapshot.reconstruct.density = apply (snapshot.reconstruct.density, mod (params::ModDest::aDensity) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.comp = apply (snapshot.reconstruct.comp, mod (params::ModDest::aComp) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.fundBoostDb = apply (snapshot.reconstruct.fundBoostDb, mod (params::ModDest::aFundBoost) * 12.0f, 0.0f, 12.0f);
    snapshot.reconstruct.color = apply (snapshot.reconstruct.color, mod (params::ModDest::aColor) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.shape = apply (snapshot.reconstruct.shape, mod (params::ModDest::aShape) * 100.0f, 0.0f, 100.0f);
    snapshot.reconstruct.orbitTilt = apply (snapshot.reconstruct.orbitTilt, mod (params::ModDest::orbitTilt) * 100.0f, -100.0f, 100.0f);

    snapshot.sustain.additive = apply (snapshot.sustain.additive, mod (params::ModDest::bAdditive) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.granular = apply (snapshot.sustain.granular, mod (params::ModDest::bGranular) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.blend = apply (snapshot.sustain.blend, mod (params::ModDest::bBlend) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.grainSizeMs = apply (snapshot.sustain.grainSizeMs, mod (params::ModDest::bGrainSize) * 500.0f, 10.0f, 500.0f);
    snapshot.sustain.density = apply (snapshot.sustain.density, mod (params::ModDest::bDensity) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.position = apply (snapshot.sustain.position, mod (params::ModDest::bPosition) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.scan = apply (snapshot.sustain.scan, mod (params::ModDest::bScan) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.decay = apply (snapshot.sustain.decay, mod (params::ModDest::bDecay) * 30.0f, 0.5f, 30.0f);

    snapshot.capture.thresholdDb = apply (snapshot.capture.thresholdDb,
                                          mod (params::ModDest::captureThreshold) * 72.0f, -72.0f, 0.0f);
    snapshot.capture.lengthSeconds = apply (snapshot.capture.lengthSeconds,
                                            mod (params::ModDest::captureLength) * 8.0f, 0.25f, 8.0f);

    const auto selected = juce::jlimit (0, params::numSlots - 1, snapshot.capture.selected);
    snapshot.sustain.slots[(size_t) selected].level =
        apply (snapshot.sustain.slots[(size_t) selected].level,
               mod (params::ModDest::slotLevel) * 100.0f, 0.0f, 100.0f);
    snapshot.sustain.slots[(size_t) selected].pan =
        apply (snapshot.sustain.slots[(size_t) selected].pan,
               mod (params::ModDest::slotPan) * 100.0f, -100.0f, 100.0f);

    snapshot.matrix.depth = apply (snapshot.matrix.depth, mod (params::ModDest::matrixDepth) * 100.0f, 0.0f, 100.0f);
    snapshot.global.mix = apply (snapshot.global.mix, mod (params::ModDest::outputMix) * 100.0f, 0.0f, 100.0f);
}

//==============================================================================
void Duplik8AudioProcessor::handleMidi (const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (! message.isNoteOn())
            continue;

        const auto note = message.getNoteNumber();

        if (note >= 36 && note <= 43)
            captures.requestCapture (note - 36, false);
        else if (note >= 48 && note <= 55)
            captures.requestClear (note - 48);
    }
}

void Duplik8AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    ensureCapacity (numSamples);

    const auto blockStartTicks = juce::Time::getHighResolutionTicks();

    // ---- Input -----------------------------------------------------------
    params::ParamSnapshot snapshot {};
    readParameters (snapshot);

    const auto inputGain = decibelsToGain (snapshot.global.inputGainDb);
    const auto channels = juce::jmin (2, buffer.getNumChannels());

    dryBuffer.clear (0, numSamples);

    for (int channel = 0; channel < channels; ++channel)
        dryBuffer.copyFrom (channel, 0, buffer, channel, 0, numSamples);

    if (channels == 1)
        dryBuffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    for (int channel = 0; channel < 2; ++channel)
        dryBuffer.applyGain (channel, 0, numSamples, inputGain);

    monoBuffer.clear (0, numSamples);
    auto* mono = monoBuffer.getWritePointer (0);

    for (int i = 0; i < numSamples; ++i)
        mono[i] = 0.5f * (dryBuffer.getSample (0, i) + dryBuffer.getSample (1, i));

    // ---- Sidechain -------------------------------------------------------
    sidechainActive = false;

    if (const auto* sidechainBus = getBus (true, 1))
    {
        if (sidechainBus->isEnabled())
        {
            const auto sidechain = getBusBuffer (buffer, true, 1);

            if (sidechain.getNumChannels() > 0)
            {
                sidechainBuffer.clear (0, numSamples);

                for (int channel = 0; channel < juce::jmin (2, sidechain.getNumChannels()); ++channel)
                    sidechainBuffer.copyFrom (channel, 0, sidechain, channel, 0, numSamples);

                if (sidechain.getNumChannels() == 1)
                    sidechainBuffer.copyFrom (1, 0, sidechain, 0, 0, numSamples);

                sidechainActive = true;
            }
        }
    }

    // ---- MIDI capture triggers ------------------------------------------
    handleMidi (midiMessages);

    // ---- Analysis --------------------------------------------------------
    pitchTracker.pushBlock (mono, numSamples);

    if (++pitchCounter >= 2)
    {
        pitchTracker.analyse (snapshot.reconstruct.range);
        pitchCounter = 0;
    }

    const auto pitch = pitchTracker.getFrequency();
    const auto confidence = pitchTracker.getConfidence();

    analyzer.processBlock (mono, numSamples, pitch, confidence);

    const auto inputLevel = computePeak (mono, numSamples);
    inputPeak.store (inputLevel, std::memory_order_relaxed);

    // ---- Modulation ------------------------------------------------------
    std::array<float, params::numSlots> slotEnvelopes {};
    sustain.getSlotEnvelopes (slotEnvelopes);

    auto bpm = 120.0;

    if (auto* playHead = getPlayHead())
        if (const auto position = playHead->getPosition())
            if (const auto tempo = position->getBpm())
                bpm = *tempo;

    modulation.processBlock (snapshot.mod, inputLevel, bpm, numSamples, slotEnvelopes);

    std::array<float, params::numModDests> modDestinations {};

    for (int destination = 0; destination < params::numModDests; ++destination)
        modDestinations[(size_t) destination] = modulation.getDestinationValue (destination);

    applyModulation (snapshot, modDestinations);

    // ---- Capture ---------------------------------------------------------
    captures.process (dryBuffer,
                      sidechainActive ? sidechainBuffer : emptyBuffer,
                      numSamples,
                      snapshot.capture);

    // ---- Mutation Matrix + Engine A -------------------------------------
    matrix.beginBlock (numSamples, dryBuffer, snapshot.matrix);
    matrix.makeAInput (dryBuffer, aInputBuffer, snapshot.matrix);

    additiveBuffer.clear (0, numSamples);
    reconstruct.process (aInputBuffer, additiveBuffer, numSamples,
                         snapshot.reconstruct, pitch, confidence);

    const auto morph = snapshot.reconstruct.on
                           ? juce::jlimit (0.0f, 1.0f, snapshot.reconstruct.morph / 100.0f)
                                 * juce::jlimit (0.0f, 1.0f, confidence * 1.65f)
                           : 0.0f;

    aBuffer.clear (0, numSamples);

    for (int channel = 0; channel < 2; ++channel)
    {
        auto* out = aBuffer.getWritePointer (channel);
        const auto* in = aInputBuffer.getReadPointer (channel);
        const auto* wet = additiveBuffer.getReadPointer (channel);

        for (int i = 0; i < numSamples; ++i)
            out[i] = in[i] * (1.0f - morph) + wet[i] * morph;
    }

    // ---- Engine B --------------------------------------------------------
    matrix.makeBInput (dryBuffer, aBuffer, bInputBuffer, snapshot.matrix);

    bBuffer.clear (0, numSamples);

    auto bInputLevel = 0.0f;

    for (const auto& route : snapshot.matrix.routes)
        if ((params::MatrixDest) route.destination == params::MatrixDest::engineBIn
            && (params::MatrixSource) route.source != params::MatrixSource::none)
            bInputLevel += std::abs (route.depth) / 100.0f;

    sustain.process (captures, bBuffer, numSamples, snapshot.sustain, snapshot.capture.freeze,
                     &bInputBuffer, bInputLevel > 0.01f, juce::jlimit (0.0f, 2.0f, bInputLevel));

    // ---- Mix -------------------------------------------------------------
    finalBuffer.clear (0, numSamples);

    const auto aLevel = snapshot.global.aMute ? 0.0f : snapshot.global.aLevel / 100.0f;
    const auto bLevel = snapshot.global.bMute ? 0.0f : snapshot.global.bLevel / 100.0f;
    const auto dryLevel = snapshot.global.dryLevel / 100.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        finalBuffer.addFrom (channel, 0, dryBuffer, channel, 0, numSamples, dryLevel);
        finalBuffer.addFrom (channel, 0, aBuffer, channel, 0, numSamples, aLevel);
        finalBuffer.addFrom (channel, 0, bBuffer, channel, 0, numSamples, bLevel);
    }

    matrix.commitBlock (aBuffer, bBuffer, finalBuffer, numSamples, snapshot.matrix);

    // Matrix audio-rate control for the filter and space.
    modDestinations[(size_t) params::ModDest::filterCutoff] +=
        matrix.getDestinationControl ((int) params::MatrixDest::filter) * 0.6f;
    modDestinations[(size_t) params::ModDest::reverbSize] +=
        matrix.getDestinationControl ((int) params::MatrixDest::space) * 0.8f;

    effects.process (finalBuffer, numSamples, snapshot.fx, modDestinations);

    // ---- Parallel dry/wet and output ------------------------------------
    const auto globalMix = juce::jlimit (0.0f, 1.0f, snapshot.global.mix / 100.0f);
    const auto outputGain = decibelsToGain (snapshot.global.outputGainDb);

    auto outputLevel = 0.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        auto* out = finalBuffer.getWritePointer (channel);
        const auto* dry = dryBuffer.getReadPointer (channel);

        for (int i = 0; i < numSamples; ++i)
        {
            auto value = (dry[i] * (1.0f - globalMix) + out[i] * globalMix) * outputGain;
            value = juce::jlimit (-4.0f, 4.0f, value);
            out[i] = value;
            outputLevel = juce::jmax (outputLevel, std::abs (value));
        }
    }

    outputPeak.store (outputLevel, std::memory_order_relaxed);

    for (int channel = 0; channel < channels; ++channel)
        buffer.copyFrom (channel, 0, finalBuffer, channel, 0, numSamples);

    // ---- CPU -------------------------------------------------------------
    const auto elapsed = juce::Time::highResolutionTicksToSeconds (
        juce::Time::getHighResolutionTicks() - blockStartTicks);
    const auto blockSeconds = (double) numSamples / currentSampleRate;
    const auto load = blockSeconds > 0.0 ? (float) (elapsed / blockSeconds * 100.0) : 0.0f;
    cpuLoad.store (cpuLoad.load (std::memory_order_relaxed) * 0.92f + load * 0.08f,
                   std::memory_order_relaxed);
}

//==============================================================================
juce::AudioProcessorEditor* Duplik8AudioProcessor::createEditor()
{
    return new Duplik8AudioProcessorEditor (*this);
}

int Duplik8AudioProcessor::getNumPrograms(){
    return getFactoryProgramCount();
}

void Duplik8AudioProcessor::setCurrentProgram (int index)
{
    loadFactoryProgram (index);
}

const juce::String Duplik8AudioProcessor::getProgramName (int index)
{
    return getFactoryProgramName (index);
}

//==============================================================================
int Duplik8AudioProcessor::getFactoryProgramCount()
{
    return (int) factoryPresets().size();
}

juce::String Duplik8AudioProcessor::getFactoryProgramName (int index)
{
    const auto& presets = factoryPresets();
    return presets[(size_t) juce::jlimit (0, (int) presets.size() - 1, index)].name;
}

juce::String Duplik8AudioProcessor::getFactoryProgramDescription (int index)
{
    const auto& presets = factoryPresets();
    return presets[(size_t) juce::jlimit (0, (int) presets.size() - 1, index)].description;
}

void Duplik8AudioProcessor::loadFactoryProgram (int index)
{
    const auto& presets = factoryPresets();
    const auto safe = juce::jlimit (0, (int) presets.size() - 1, index);

    captures.requestClearAll();

    // Start from the parameter defaults so a preset is a complete snapshot.
    for (auto* parameter : getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());

    for (const auto& [parameterID, value] : presets[(size_t) safe].values)
        setParameterRealValue (parameterID, value);

    resetOrbit();
    morphSnapshots = {};
    morphAmount = 0.0f;

    if (presets[(size_t) safe].name == "FROZEN ORBIT")
        randomizeOrbit();

    currentProgram = safe;
    undoManager.clearUndoHistory();
    changes.sendChangeMessage();
}

//==============================================================================
juce::File Duplik8AudioProcessor::getUserPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("ACNA AUDIO")
        .getChildFile ("DUPLIK8")
        .getChildFile ("Presets");
}

juce::Array<juce::File> Duplik8AudioProcessor::getUserPresetFiles() const
{
    juce::Array<juce::File> files;
    const auto directory = getUserPresetDirectory();

    if (directory.isDirectory())
        directory.findChildFiles (files, juce::File::findFiles, false, "*.duplik8");

    files.sort();
    return files;
}

bool Duplik8AudioProcessor::saveUserPreset (const juce::File& file, juce::String& error)
{
    if (file == juce::File())
    {
        error = "No preset file selected.";
        return false;
    }

    const auto directory = file.getParentDirectory();

    if (! directory.exists() && ! directory.createDirectory())
    {
        error = "Could not create the preset folder.";
        return false;
    }

    juce::MemoryBlock state;
    getStateInformation (state);

    if (! file.replaceWithData (state.getData(), state.getSize()))
    {
        error = "Could not write the preset.";
        return false;
    }

    changes.sendChangeMessage();
    return true;
}

bool Duplik8AudioProcessor::loadUserPreset (const juce::File& file, juce::String& error)
{
    juce::MemoryBlock state;

    if (! file.loadFileAsData (state))
    {
        error = "Could not read the preset.";
        return false;
    }

    setStateInformation (state.getData(), (int) state.getSize());
    captures.requestClearAll();
    changes.sendChangeMessage();
    return true;
}

//==============================================================================
void Duplik8AudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    addOrbitToState (state);
    addMorphToState (state);
    state.setProperty ("program", currentProgram, nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void Duplik8AudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));

    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);

    if (! state.isValid())
        return;

    updateOrbitFromState (state);
    updateMorphFromState (state);

    const auto orbit = state.getChildWithName ("ORBIT");

    if (orbit.isValid())
        state.removeChild (orbit, nullptr);

    const auto morph = state.getChildWithName ("MORPH");

    if (morph.isValid())
        state.removeChild (morph, nullptr);

    parameters.replaceState (state);
    currentProgram = (int) state.getProperty ("program", 0);
    undoManager.clearUndoHistory();
    changes.sendChangeMessage();
}

void Duplik8AudioProcessor::addOrbitToState (juce::ValueTree& state) const
{
    juce::ValueTree orbit ("ORBIT");

    for (int band = 0; band < params::numOrbitBands; ++band)
        orbit.setProperty ("g" + juce::String (band),
                           orbitGains[(size_t) band].load (std::memory_order_relaxed), nullptr);

    state.addChild (orbit, -1, nullptr);
}

void Duplik8AudioProcessor::updateOrbitFromState (const juce::ValueTree& state)
{
    resetOrbit();

    const auto orbit = state.getChildWithName ("ORBIT");

    if (! orbit.isValid())
        return;

    for (int band = 0; band < params::numOrbitBands; ++band)
    {
        const auto value = (float) orbit.getProperty ("g" + juce::String (band), 1.0);
        orbitGains[(size_t) band].store (juce::jlimit (0.0f, 2.0f, value), std::memory_order_relaxed);
    }
}

//==============================================================================
void Duplik8AudioProcessor::saveCurrentABState()
{
    abStates[(size_t) activeAB] = parameters.copyState();
    addOrbitToState (abStates[(size_t) activeAB]);
    addMorphToState (abStates[(size_t) activeAB]);
    abValid[(size_t) activeAB] = true;
}

void Duplik8AudioProcessor::selectAB (int index)
{
    const auto safe = juce::jlimit (0, 1, index);

    if (safe == activeAB)
        return;

    saveCurrentABState();

    if (abValid[(size_t) safe])
    {
        auto state = abStates[(size_t) safe];
        updateOrbitFromState (state);
        updateMorphFromState (state);
        const auto orbit = state.getChildWithName ("ORBIT");

        if (orbit.isValid())
            state.removeChild (orbit, nullptr);

        const auto morph = state.getChildWithName ("MORPH");

        if (morph.isValid())
            state.removeChild (morph, nullptr);

        parameters.replaceState (state);
    }
    else
    {
        abStates[(size_t) safe] = parameters.copyState();
        addOrbitToState (abStates[(size_t) safe]);
        addMorphToState (abStates[(size_t) safe]);
        abValid[(size_t) safe] = true;
    }

    activeAB = safe;
    undoManager.clearUndoHistory();
    changes.sendChangeMessage();
}

bool Duplik8AudioProcessor::undo()
{
    const auto result = undoManager.undo();
    changes.sendChangeMessage();
    return result;
}

bool Duplik8AudioProcessor::redo()
{
    const auto result = undoManager.redo();
    changes.sendChangeMessage();
    return result;
}

//==============================================================================
void Duplik8AudioProcessor::setParameterRealValue (const juce::String& parameterID, float value)
{
    if (auto* parameter = parameters.getParameter (parameterID))
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            parameter->setValueNotifyingHost (ranged->convertTo0to1 (value));
}

float Duplik8AudioProcessor::getParameterRealValue (const juce::String& parameterID) const
{
    if (const auto* value = parameters.getRawParameterValue (parameterID))
        return value->load (std::memory_order_relaxed);

    return 0.0f;
}

bool Duplik8AudioProcessor::assignModulationRoute (int sourceIndex, const juce::String& parameterID)
{
    const auto destination = params::modulationDestinationForParameter (parameterID);

    if (destination == params::ModDest::none)
        return false;

    auto targetRoute = -1;

    // Reuse a route already pointing at this destination.
    for (int route = 0; route < 8; ++route)
    {
        if ((int) std::lround (getParameterRealValue (params::id::modDestID[route])) == (int) destination)
        {
            targetRoute = route;
            break;
        }
    }

    if (targetRoute < 0)
    {
        for (int route = 0; route < 8; ++route)
        {
            if ((int) std::lround (getParameterRealValue (params::id::modDestID[route])) == 0)
            {
                targetRoute = route;
                break;
            }
        }
    }

    if (targetRoute < 0)
        targetRoute = 0;

    setParameterRealValue (params::id::modSourceID[targetRoute], (float) sourceIndex);
    setParameterRealValue (params::id::modDestID[targetRoute], (float) destination);
    setParameterRealValue (params::id::modDepthID[targetRoute], 55.0f);
    changes.sendChangeMessage();
    return true;
}

bool Duplik8AudioProcessor::hasModulationForParameter (const juce::String& parameterID) const
{
    const auto destination = params::modulationDestinationForParameter (parameterID);

    if (destination == params::ModDest::none)
        return false;

    for (int route = 0; route < 8; ++route)
    {
        if ((int) std::lround (getParameterRealValue (params::id::modDestID[route])) == (int) destination
            && (int) std::lround (getParameterRealValue (params::id::modSourceID[route])) != 0)
            return true;
    }

    return false;
}

void Duplik8AudioProcessor::mutateParameters()
{
    juce::Random random ((juce::int64) (juce::Time::getMillisecondCounter()
                                       ^ (juce::uint32) juce::Time::getHighResolutionTicks()));

    const auto randomise = [this, &random] (const char* parameterID, float minimum, float maximum)
    {
        setParameterRealValue (parameterID, minimum + random.nextFloat() * (maximum - minimum));
    };

    randomise (params::id::aFormant, -7.0f, 7.0f);
    randomise (params::id::aSplit, 12.0f, 88.0f);
    randomise (params::id::aDensity, 35.0f, 100.0f);
    randomise (params::id::aComp, 0.0f, 70.0f);
    randomise (params::id::aShape, 0.0f, 65.0f);
    randomise (params::id::aColor, 0.0f, 80.0f);
    randomise (params::id::bBlend, 10.0f, 85.0f);
    randomise (params::id::bDensity, 25.0f, 82.0f);
    randomise (params::id::bScan, 0.0f, 65.0f);
    randomise (params::id::bPosition, 20.0f, 80.0f);
    randomise (params::id::bSpread, 35.0f, 100.0f);
    randomise (params::id::fxWidth, 80.0f, 160.0f);
    randomise (params::id::fxReverbSize, 25.0f, 85.0f);
    randomise (params::id::matrixDepth, 45.0f, 100.0f);

    randomizeOrbit();
    changes.sendChangeMessage();
}

//==============================================================================
void Duplik8AudioProcessor::captureMorphSnapshot (int slot)
{
    const auto safe = juce::jlimit (0, 1, slot);
    auto& snapshot = morphSnapshots[(size_t) safe];
    snapshot.values.clear();

    for (auto* parameter : getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            snapshot.values.push_back (ranged->convertFrom0to1 (parameter->getValue()));
    }

    snapshot.orbit = getOrbitGains();
    snapshot.valid = true;
    changes.sendChangeMessage();
}

bool Duplik8AudioProcessor::hasMorphSnapshot (int slot) const
{
    return morphSnapshots[(size_t) juce::jlimit (0, 1, slot)].valid;
}

void Duplik8AudioProcessor::setMorphAmount (float amount)
{
    morphAmount = juce::jlimit (0.0f, 1.0f, amount);

    const auto& a = morphSnapshots[0];
    const auto& b = morphSnapshots[1];

    if (! a.valid || ! b.valid)
        return;

    if (undoManager.getCurrentTransactionName() != "Preset Morph")
        undoManager.beginNewTransaction ("Preset Morph");

    const auto& allParameters = getParameters();
    const auto count = juce::jmin ((int) allParameters.size(),
                                   juce::jmin ((int) a.values.size(), (int) b.values.size()));

    for (int index = 0; index < count; ++index)
    {
        auto* parameter = allParameters[index];
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);

        if (ranged == nullptr)
            continue;

        const auto valueA = a.values[(size_t) index];
        const auto valueB = b.values[(size_t) index];
        auto value = valueA + (valueB - valueA) * morphAmount;

        if (dynamic_cast<juce::AudioParameterChoice*> (parameter) != nullptr
            || dynamic_cast<juce::AudioParameterBool*> (parameter) != nullptr)
        {
            value = morphAmount < 0.5f ? valueA : valueB;
        }
        else if (dynamic_cast<juce::AudioParameterInt*> (parameter) != nullptr)
        {
            value = std::round (value);
        }

        parameter->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    for (int band = 0; band < params::numOrbitBands; ++band)
        setOrbitGain (band, a.orbit[(size_t) band]
                           + (b.orbit[(size_t) band] - a.orbit[(size_t) band]) * morphAmount);
}

//==============================================================================
void Duplik8AudioProcessor::addMorphToState (juce::ValueTree& state) const
{
    juce::ValueTree morph ("MORPH");
    morph.setProperty ("amount", morphAmount, nullptr);

    for (int slot = 0; slot < 2; ++slot)
    {
        const auto& snapshot = morphSnapshots[(size_t) slot];
        juce::ValueTree snap ("SNAPSHOT");
        snap.setProperty ("valid", snapshot.valid, nullptr);

        for (int index = 0; index < (int) snapshot.values.size(); ++index)
            snap.setProperty ("p" + juce::String (index), snapshot.values[(size_t) index], nullptr);

        for (int band = 0; band < params::numOrbitBands; ++band)
            snap.setProperty ("o" + juce::String (band), snapshot.orbit[(size_t) band], nullptr);

        morph.addChild (snap, -1, nullptr);
    }

    state.addChild (morph, -1, nullptr);
}

void Duplik8AudioProcessor::updateMorphFromState (const juce::ValueTree& state)
{
    morphSnapshots = {};
    morphAmount = 0.0f;

    const auto morph = state.getChildWithName ("MORPH");

    if (! morph.isValid())
        return;

    morphAmount = juce::jlimit (0.0f, 1.0f, (float) morph.getProperty ("amount", 0.0f));
    const auto parameterCount = getParameters().size();

    for (int slot = 0; slot < 2; ++slot)
    {
        const auto snap = morph.getChild (slot);

        if (! snap.isValid())
            continue;

        auto& snapshot = morphSnapshots[(size_t) slot];
        snapshot.valid = (bool) snap.getProperty ("valid", false);
        snapshot.values.resize ((size_t) parameterCount);

        for (int index = 0; index < parameterCount; ++index)
            snapshot.values[(size_t) index] = (float) snap.getProperty ("p" + juce::String (index), 0.0f);

        for (int band = 0; band < params::numOrbitBands; ++band)
            snapshot.orbit[(size_t) band] = (float) snap.getProperty ("o" + juce::String (band), 1.0f);
    }
}

//==============================================================================
void Duplik8AudioProcessor::requestCapture (int slotIndex, bool overdub)
{
    captures.requestCapture (slotIndex, overdub);
    setParameterRealValue (params::id::captureSelected, (float) juce::jlimit (0, params::numSlots - 1, slotIndex));
    changes.sendChangeMessage();
}

void Duplik8AudioProcessor::requestClearCapture (int slotIndex)
{
    captures.requestClear (slotIndex);
    changes.sendChangeMessage();
}

void Duplik8AudioProcessor::requestClearAllCaptures()
{
    captures.requestClearAll();
    changes.sendChangeMessage();
}

int Duplik8AudioProcessor::getReadySlotCount() const
{
    return captures.getReadyCount();
}

int Duplik8AudioProcessor::getSelectedSlot() const
{
    return juce::jlimit (0, params::numSlots - 1,
                         (int) std::lround (getParameterRealValue (params::id::captureSelected)));
}

SlotDisplay Duplik8AudioProcessor::getSlotDisplay (int slotIndex) const
{
    const auto safe = juce::jlimit (0, params::numSlots - 1, slotIndex);
    const auto& slot = captures.getSlot (safe);

    SlotDisplay display;
    display.state = slot.getStateCode();
    display.progress = slot.getProgress();
    display.lengthSeconds = slot.getLengthSeconds();
    display.peaks = slot.getPeaks();
    display.transients = slot.getTransientMap();
    display.muted = getParameterRealValue (params::id::slotMuteID[safe]) > 0.5f;
    display.solo = getParameterRealValue (params::id::slotSoloID[safe]) > 0.5f;
    return display;
}

bool Duplik8AudioProcessor::consumeCaptureEvent (int& slotIndex)
{
    return captures.consumeTriggerEvent (slotIndex);
}

void Duplik8AudioProcessor::clearCapturesNow()
{
    captures.requestClearAll();
}

//==============================================================================
void Duplik8AudioProcessor::getHarmonics (std::array<float, 32>& destination) const
{
    reconstruct.getHarmonicDisplay (destination);
}

juce::String Duplik8AudioProcessor::getPitchNote() const
{
    return noteNameForHz (pitchTracker.getFrequency());
}

float Duplik8AudioProcessor::getSlotEnvelope (int slot) const
{
    return sustain.getSlotEnvelope (slot);
}

float Duplik8AudioProcessor::getSlotFrequency (int slot) const
{
    return sustain.getSlotFrequency (slot);
}

//==============================================================================
std::array<float, params::numOrbitBands> Duplik8AudioProcessor::getOrbitGains() const
{
    std::array<float, params::numOrbitBands> gains {};

    for (int band = 0; band < params::numOrbitBands; ++band)
        gains[(size_t) band] = orbitGains[(size_t) band].load (std::memory_order_relaxed);

    return gains;
}

float Duplik8AudioProcessor::getOrbitGain (int band) const
{
    return orbitGains[(size_t) juce::jlimit (0, params::numOrbitBands - 1, band)]
        .load (std::memory_order_relaxed);
}

void Duplik8AudioProcessor::setOrbitGain (int band, float gain)
{
    orbitGains[(size_t) juce::jlimit (0, params::numOrbitBands - 1, band)]
        .store (juce::jlimit (0.0f, 2.0f, gain), std::memory_order_relaxed);
}

void Duplik8AudioProcessor::randomizeOrbit()
{
    juce::Random random;
    const auto seed = (int) (juce::Time::getMillisecondCounter()
                             + (juce::uint32) juce::Time::getHighResolutionTicks());
    random.setSeed (seed);

    for (int band = 0; band < params::numOrbitBands; ++band)
    {
        const auto centreBias = 1.0f - 0.25f * std::abs ((float) band / (params::numOrbitBands - 1) - 0.5f) * 2.0f;
        setOrbitGain (band, juce::jlimit (0.0f, 2.0f, (0.25f + random.nextFloat() * 1.45f) * centreBias));
    }

    changes.sendChangeMessage();
}

void Duplik8AudioProcessor::resetOrbit()
{
    for (int band = 0; band < params::numOrbitBands; ++band)
        setOrbitGain (band, 1.0f);

    changes.sendChangeMessage();
}

void Duplik8AudioProcessor::tiltOrbit (float tilt)
{
    const auto amount = juce::jlimit (-1.0f, 1.0f, tilt);

    for (int band = 0; band < params::numOrbitBands; ++band)
    {
        const auto position = ((float) band + 0.5f) / (float) params::numOrbitBands;
        const auto factor = std::pow (2.0f, amount * (position * 2.0f - 1.0f) * 1.1f);
        setOrbitGain (band, getOrbitGain (band) * factor);
    }

    changes.sendChangeMessage();
}

//==============================================================================
bool Duplik8AudioProcessor::loadInjectionSample (const juce::File& file, juce::String& error)
{
    if (! matrix.loadSample (file, error))
        return false;

    changes.sendChangeMessage();
    return true;
}

void Duplik8AudioProcessor::clearInjectionSample()
{
    matrix.clearSample();
    changes.sendChangeMessage();
}

//==============================================================================
juce::String Duplik8AudioProcessor::getStatusText() const
{
    const auto ready = getReadySlotCount();
    const auto pitch = pitchTracker.getFrequency();
    const auto conf = pitchTracker.getConfidence();

    return juce::String (ready) + "/8 HELD  /  "
         + (pitch > 0.0f ? noteNameForHz (pitch) + "  " + juce::String ((int) std::lround (conf * 100.0f)) + "%"
                         : juce::String ("NO PITCH"))
         + "  /  " + juce::String (getActiveGrainCount()) + " GRAINS";
}

} // namespace duplik8

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new duplik8::Duplik8AudioProcessor();
}
