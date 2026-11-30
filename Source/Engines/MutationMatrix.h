#pragma once

#include "Core/DspUtils.h"
#include "Plugin/Parameters.h"

#include <atomic>
#include <memory>

namespace duplik8
{

/**
    The Mutation Matrix.

    Routes can feed live input, either engine, the injected sample or the
    feedback return into the other engine's input. The same routes also provide
    audio-rate control values for the filter and space. `beginBlock` prepares the
    sources once so both engines see the same block.
*/
class MutationMatrix
{
public:
    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void beginBlock (int numSamples, const juce::AudioBuffer<float>& input,
                     const params::MatrixParams& matrixParams);

    void makeAInput (const juce::AudioBuffer<float>& input,
                     juce::AudioBuffer<float>& destination,
                     const params::MatrixParams& matrixParams);

    void makeBInput (const juce::AudioBuffer<float>& input,
                     const juce::AudioBuffer<float>& aOutput,
                     juce::AudioBuffer<float>& destination,
                     const params::MatrixParams& matrixParams);

    void commitBlock (const juce::AudioBuffer<float>& aOutput,
                      const juce::AudioBuffer<float>& bOutput,
                      const juce::AudioBuffer<float>& finalOutput,
                      int numSamples,
                      const params::MatrixParams& matrixParams);

    bool loadSample (const juce::File& file, juce::String& error);
    void clearSample();
    bool hasSample() const;
    juce::String getSampleName() const;

    float getDestinationControl (int destinationIndex) const noexcept;
    float getSourceLevel (int sourceIndex) const noexcept;
    float getFeedbackLevel() const noexcept { return feedbackLevel.load (std::memory_order_relaxed); }

private:
    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 48000.0;
        juce::String name;
        bool valid = false;
    };

    const juce::AudioBuffer<float>* selectSource (int sourceIndex,
                                                 const juce::AudioBuffer<float>& input,
                                                 const juce::AudioBuffer<float>* currentA) const;

    static void addBuffer (juce::AudioBuffer<float>& destination,
                           const juce::AudioBuffer<float>& source,
                           float gain,
                           int numSamples);

    static void limitBuffer (juce::AudioBuffer<float>& buffer, int numSamples, float ceiling);

    double sampleRate = 48000.0;
    int maximumBlock = 512;

    std::atomic<std::shared_ptr<const SampleData>> sample;
    double samplePosition = 0.0;
    juce::AudioBuffer<float> sampleBlock;

    juce::AudioBuffer<float> previousA;
    juce::AudioBuffer<float> previousB;
    juce::AudioBuffer<float> feedbackBlock;
    juce::AudioBuffer<float> feedbackInjection;
    juce::AudioBuffer<float> feedbackDelay;
    int feedbackWritePosition = 0;
    int feedbackReadPosition = 0;
    float feedbackToneState[2] { 0.0f, 0.0f };
    int lastDelaySamples = -1;

    std::array<std::atomic<float>, params::numMatrixDests> destinationControls {};
    std::array<std::atomic<float>, params::numMatrixSources> sourceLevels {};
    std::atomic<float> feedbackLevel { 0.0f };
};

} // namespace duplik8
