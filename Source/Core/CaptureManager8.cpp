#include "CaptureManager8.h"

namespace duplik8
{

void CaptureManager8::prepare (double newSampleRate)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);

    for (auto& slot : slots)
        slot.prepare (sampleRate, 8.0);

    reset();
    prepared = true;
}

void CaptureManager8::reset()
{
    for (auto& slot : slots)
        slot.reset();

    for (auto& request : captureRequests)
        request.store (0);

    for (auto& request : clearRequests)
        request.store (false);

    clearAllRequest.store (false);
    frozen.store (false);
    inputLevel.store (0.0f);
    lastTriggered.store (-1);
    armed = true;
}

AudioCaptureEngine& CaptureManager8::getSlot (int slotIndex) noexcept
{
    return slots[(size_t) juce::jlimit (0, params::numSlots - 1, slotIndex)];
}

const AudioCaptureEngine& CaptureManager8::getSlot (int slotIndex) const noexcept
{
    return slots[(size_t) juce::jlimit (0, params::numSlots - 1, slotIndex)];
}

void CaptureManager8::requestCapture (int slotIndex, bool overdub)
{
    if (! juce::isPositiveAndBelow (slotIndex, params::numSlots))
        return;

    captureRequests[(size_t) slotIndex].store (overdub ? 2 : 1, std::memory_order_relaxed);
}

void CaptureManager8::requestClear (int slotIndex)
{
    if (juce::isPositiveAndBelow (slotIndex, params::numSlots))
        clearRequests[(size_t) slotIndex].store (true, std::memory_order_relaxed);
}

void CaptureManager8::requestClearAll()
{
    clearAllRequest.store (true, std::memory_order_relaxed);
}

int CaptureManager8::chooseTargetSlot (int selected, bool autoAdvance) const
{
    const auto safeSelected = juce::jlimit (0, params::numSlots - 1, selected);

    if (! autoAdvance)
        return safeSelected;

    for (int offset = 0; offset < params::numSlots; ++offset)
    {
        const auto index = (safeSelected + offset) % params::numSlots;

        if (! slots[(size_t) index].isReady() && ! slots[(size_t) index].isRecording())
            return index;
    }

    // All slots are full: replace the selected slot.
    return safeSelected;
}

void CaptureManager8::process (const juce::AudioBuffer<float>& input,
                               const juce::AudioBuffer<float>& sidechain,
                               int numSamples,
                               const params::CaptureParams& captureParams)
{
    if (! prepared || numSamples <= 0)
        return;

    frozen.store (captureParams.freeze, std::memory_order_relaxed);

    if (clearAllRequest.exchange (false, std::memory_order_relaxed))
        for (auto& slot : slots)
            slot.clear();

    for (int index = 0; index < params::numSlots; ++index)
        if (clearRequests[(size_t) index].exchange (false, std::memory_order_relaxed))
            slots[(size_t) index].clear();

    const auto useSidechain = captureParams.source == 1 && sidechain.getNumChannels() > 0;
    const auto& source = useSidechain ? sidechain : input;

    if (source.getNumChannels() > 0)
    {
        auto level = 0.0f;

        for (int channel = 0; channel < source.getNumChannels(); ++channel)
            level = juce::jmax (level, computePeak (source.getReadPointer (channel), numSamples));

        inputLevel.store (level, std::memory_order_relaxed);

        const auto threshold = decibelsToGain (captureParams.thresholdDb);

        if (! captureParams.freeze && captureParams.mode == 0)
        {
            if (armed && level > threshold && level > 1.0e-5f)
            {
                auto anyRecording = false;

                for (const auto& slot : slots)
                    anyRecording = anyRecording || slot.isRecording();

                if (! anyRecording)
                {
                    const auto target = chooseTargetSlot (captureParams.selected, captureParams.autoAdvance);
                    slots[(size_t) target].startCapture (captureParams.lengthSeconds, false);
                    lastTriggered.store (target, std::memory_order_relaxed);
                    ++triggerSerial;
                    armed = false;
                }
            }
            else if (level < threshold * 0.55f)
            {
                armed = true;
            }
        }
    }

    // Explicit capture requests (UI button, MIDI notes, tests).
    for (int index = 0; index < params::numSlots; ++index)
    {
        const auto request = captureRequests[(size_t) index].exchange (0, std::memory_order_relaxed);

        if (request != 0)
        {
            slots[(size_t) index].startCapture (captureParams.lengthSeconds, request == 2);
            lastTriggered.store (index, std::memory_order_relaxed);
            ++triggerSerial;
        }
    }

    // Record every active slot.
    for (auto& slot : slots)
        if (slot.isRecording())
            slot.processInput (source, numSamples);
}

int CaptureManager8::getReadyCount() const
{
    auto count = 0;

    for (const auto& slot : slots)
        count += slot.isReady() ? 1 : 0;

    return count;
}

bool CaptureManager8::consumeTriggerEvent (int& slotIndex)
{
    const auto serial = triggerSerial.load (std::memory_order_relaxed);

    if (serial == consumedSerial)
        return false;

    consumedSerial = serial;
    slotIndex = juce::jmax (0, lastTriggered.load (std::memory_order_relaxed));
    return true;
}

} // namespace duplik8
