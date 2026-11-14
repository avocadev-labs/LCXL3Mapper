#pragma once

#include <juce_core/juce_core.h>

/** Tunable constants for the mapper; one place so defaults are never duplicated. */
namespace constants
{
    /** CoreMIDI source that carries the Launch Control XL 3's custom-mode controls. */
    inline const juce::String controllerPortName { "LCXL3 1 MIDI Out" };

    inline constexpr double sampleRate = 48000.0;
    inline constexpr int blockSize = 512;

    /** Pickup window in normalised units: about 1.5 steps of a 7-bit control. */
    inline constexpr float takeoverTolerance = 1.5f / 127.0f;

    /** Values at or above this count as "pressed" for button bindings. */
    inline constexpr int buttonPressThreshold = 64;

    inline constexpr int reconnectPollMs = 1000;
    inline constexpr int learnTimeoutMs = 30000;

    /** Per-plugin mapping presets live here, one JSON file per plugin identifier. */
    inline juce::File presetDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("Application Support/LCXL3Mapper/presets");
    }
}
