#include "Core/DspUtils.h"
#include "Plugin/Parameters.h"

#include <iostream>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            ++failures;
            std::cerr << "FAIL: " << message << '\n';
        }
        else
        {
            std::cout << "ok: " << message << '\n';
        }
    }
}

int main()
{
    using namespace duplik8;

    check (std::abs (decibelsToGain (0.0f) - 1.0f) < 0.0001f, "0 dB is unity");
    check (std::abs (decibelsToGain (-6.0206f) - 0.5f) < 0.001f, "-6 dB is half gain");
    check (std::abs (softLimit (0.5f, 1.0f) - 0.5f) < 0.0001f, "soft limiter is linear below its knee");
    check (std::abs (softLimit (10.0f, 1.0f)) <= 1.0001f, "soft limiter stays bounded");

    check (std::abs (midiNoteToHz (69.0) - 440.0) < 0.001, "A4 is 440 Hz");
    check (hzToMidiNote (440.0) > 68.99 && hzToMidiNote (440.0) < 69.01, "440 Hz maps to MIDI 69");

    const auto snapped = snapToScale (445.0f, 0, 0, 1.0f);
    check (std::abs (snapped - 440.0f) < 0.5f, "chromatic color snaps 445 Hz to A4");

    const auto unsnapped = snapToScale (445.0f, 0, 0, 0.0f);
    check (std::abs (unsnapped - 445.0f) < 0.001f, "color amount zero leaves pitch untouched");

    check (params::divisionBeats (2) == 1.0, "1/4 sync is one beat");
    check (params::divisionBeats (7) == 0.75, "1/8 triplet is 3/4 beat");

    check (params::formatParameter (params::id::input, 0.0f).contains ("dB"), "gain formats as dB");
    check (params::formatParameter (params::id::bGrainSize, 120.0f).contains ("ms"), "grain size formats as ms");
    check (params::formatParameter (params::id::fxCutoff, 1200.0f).contains ("kHz"), "cutoff formats as kHz");

    check (params::modulationDestinationForParameter (params::id::aMorph) == params::ModDest::aMorph,
           "A morph maps to its modulation destination");
    check (params::modulationDestinationForParameter (params::id::fxCutoff) == params::ModDest::filterCutoff,
           "filter cutoff maps to its modulation destination");
    check (params::modulationDestinationForParameter (params::id::captureLength) == params::ModDest::captureLength,
           "capture length is a modulation destination");
    check (params::modulationDestinationForParameter (params::id::slotPanID[0]) == params::ModDest::slotPan,
           "slot pan is a modulation destination");
    check (! params::isModulatable ("a.emphasis"), "choice parameters are not modulation destinations");
    check (params::isModulatable (params::id::aDensity), "continuous parameters are modulatable");

    check (params::scaleContains (1, 0), "major contains the root");
    check (! params::scaleContains (1, 1), "major does not contain the minor second");
    check (params::scaleContains (6, 7), "pentatonic contains the fifth");

    check (noteNameForHz (440.0).startsWith ("A4"), "note names use scientific pitch");

    // Sine lookup should be close to std::sin for a few phases.
    bool sineOk = true;

    for (int i = 0; i < 100; ++i)
    {
        const auto phase = (float) i / 100.0f;
        const auto expected = std::sin ((double) phase * juce::MathConstants<double>::twoPi);
        sineOk = sineOk && std::abs (sineLookup (phase) - expected) < 0.002;
    }

    check (sineOk, "sine table interpolation is accurate");

    std::cout << (failures == 0 ? "ALL CORE TESTS PASSED" : "CORE TESTS FAILED") << '\n';
    return failures == 0 ? 0 : 1;
}
