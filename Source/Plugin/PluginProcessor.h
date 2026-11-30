#pragma once

#include "Core/CaptureManager8.h"
#include "Core/ModulationEngine.h"
#include "Core/PitchTracker.h"
#include "Core/SpectralAnalyzer.h"
#include "Effects/EffectsRack.h"
#include "Engines/MutationMatrix.h"
#include "Engines/ReconstructEngine.h"
#include "Engines/SustainEngine.h"
#include "Plugin/Parameters.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace duplik8
{

struct SlotDisplay
{
    int state = 0;
    float progress = 0.0f;
    float lengthSeconds = 0.0f;
    bool muted = false;
    bool solo = false;
    std::array<float, AudioCaptureEngine::numDisplayPeaks> peaks {};
    std::array<float, AudioCaptureEngine::numDisplayPeaks> transients {};
};

//==============================================================================
class Duplik8AudioProcessor final : public juce::AudioProcessor
{
public:
    Duplik8AudioProcessor();
    ~Duplik8AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ACNA DUPLIK8"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 40.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState parameters;
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    juce::ChangeBroadcaster& getChangeBroadcaster() noexcept { return changes; }

    //==========================================================================
    // Capture
    void requestCapture (int slotIndex, bool overdub = false);
    void requestClearCapture (int slotIndex);
    void requestClearAllCaptures();
    int getReadySlotCount() const;
    SlotDisplay getSlotDisplay (int slotIndex) const;
    int getSelectedSlot() const;
    int getLastTriggeredSlot() const noexcept { return captures.getLastTriggeredSlot(); }
    bool consumeCaptureEvent (int& slotIndex);

    //==========================================================================
    // Analysis and performance readouts
    void getSpectrum (SpectrumSnapshot& destination) const { analyzer.getSnapshot (destination); }
    void getHarmonics (std::array<float, 32>& destination) const;
    float getPitchHz() const noexcept { return pitchTracker.getFrequency(); }
    float getPitchConfidence() const noexcept { return pitchTracker.getConfidence(); }
    juce::String getPitchNote() const;
    float getSlotEnvelope (int slot) const;
    float getSlotFrequency (int slot) const;
    int getActiveGrainCount() const noexcept { return sustain.getActiveGrainCount(); }
    float getInputPeak() const noexcept { return inputPeak.load (std::memory_order_relaxed); }
    float getOutputPeak() const noexcept { return outputPeak.load (std::memory_order_relaxed); }
    float getCpuLoad() const noexcept { return cpuLoad.load (std::memory_order_relaxed); }

    //==========================================================================
    // Modulation
    float getModSourceValue (int sourceIndex) const { return modulation.getSourceValue (sourceIndex); }
    float getModDestinationValue (int destinationIndex) const { return modulation.getDestinationValue (destinationIndex); }
    float getLfoValue (int lfoIndex) const { return modulation.getLfoDisplay (lfoIndex); }
    int getSequencerStep (int sequencerIndex) const { return modulation.getSequencerStep (sequencerIndex); }

    //==========================================================================
    // Harmonic Orbit
    std::array<float, params::numOrbitBands> getOrbitGains() const;
    float getOrbitGain (int band) const;
    void setOrbitGain (int band, float gain);
    void randomizeOrbit();
    void resetOrbit();
    void tiltOrbit (float tilt);

    //==========================================================================
    // Sample injection
    bool loadInjectionSample (const juce::File& file, juce::String& error);
    void clearInjectionSample();
    bool hasInjectionSample() const { return matrix.hasSample(); }
    juce::String getInjectionSampleName() const { return matrix.getSampleName(); }

    //==========================================================================
    // Programs and presets
    static int getFactoryProgramCount();
    static juce::String getFactoryProgramName (int index);
    static juce::String getFactoryProgramDescription (int index);
    void loadFactoryProgram (int index);

    static juce::File getUserPresetDirectory();
    juce::Array<juce::File> getUserPresetFiles() const;
    bool saveUserPreset (const juce::File& file, juce::String& error);
    bool loadUserPreset (const juce::File& file, juce::String& error);

    //==========================================================================
    // A/B and undo
    int getActiveAB() const noexcept { return activeAB; }
    void selectAB (int index);
    bool undo();
    bool redo();
    bool canUndo() const { return undoManager.canUndo(); }
    bool canRedo() const { return undoManager.canRedo(); }

    void setParameterRealValue (const juce::String& parameterID, float value);
    float getParameterRealValue (const juce::String& parameterID) const;

    /** Creates or reuses a modulation route from a dragged source to a parameter.
        Returns false when the parameter cannot be modulated. */
    bool assignModulationRoute (int sourceIndex, const juce::String& parameterID);
    bool hasModulationForParameter (const juce::String& parameterID) const;

    /** Musical randomisation across the harmonic and sustain controls. */
    void mutateParameters();

    //==========================================================================
    // Preset morphing
    void captureMorphSnapshot (int slot);
    bool hasMorphSnapshot (int slot) const;
    void setMorphAmount (float amount);
    float getMorphAmount() const noexcept { return morphAmount; }

    juce::String getStatusText() const;
    juce::String getBuildVersion() const { return "1.0.0"; }

private:
    void prepareBuffers (int blockSize);
    void ensureCapacity (int numSamples);
    void readParameters (params::ParamSnapshot& snapshot) const;
    void applyModulation (params::ParamSnapshot& snapshot,
                          const std::array<float, params::numModDests>& destinations) const;
    void handleMidi (const juce::MidiBuffer& midi);
    void updateOrbitFromState (const juce::ValueTree& state);
    void addOrbitToState (juce::ValueTree& state) const;
    void addMorphToState (juce::ValueTree& state) const;
    void updateMorphFromState (const juce::ValueTree& state);
    void saveCurrentABState();
    void clearCapturesNow();

    struct MorphSnapshot
    {
        std::vector<float> values;
        std::array<float, params::numOrbitBands> orbit {};
        bool valid = false;
    };

    std::array<MorphSnapshot, 2> morphSnapshots;
    float morphAmount = 0.0f;

    juce::ChangeBroadcaster changes;

    PitchTracker pitchTracker;
    SpectralAnalyzer analyzer;
    CaptureManager8 captures;
    ReconstructEngine reconstruct;
    SustainEngine sustain;
    MutationMatrix matrix;
    ModulationEngine modulation;
    EffectsRack effects;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> sidechainBuffer;
    juce::AudioBuffer<float> emptyBuffer;
    juce::AudioBuffer<float> aInputBuffer;
    juce::AudioBuffer<float> bInputBuffer;
    juce::AudioBuffer<float> additiveBuffer;
    juce::AudioBuffer<float> aBuffer;
    juce::AudioBuffer<float> bBuffer;
    juce::AudioBuffer<float> finalBuffer;
    juce::AudioBuffer<float> monoBuffer;

    std::array<std::atomic<float>, params::numOrbitBands> orbitGains {};
    std::array<juce::ValueTree, 2> abStates;
    std::array<bool, 2> abValid { false, false };
    int activeAB = 0;
    int currentProgram = 0;

    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<float> cpuLoad { 0.0f };

    double currentSampleRate = 48000.0;
    int currentBlockSize = 512;
    int maximumBlock = 0;
    int pitchCounter = 0;
    bool sidechainActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Duplik8AudioProcessor)
};

} // namespace duplik8
