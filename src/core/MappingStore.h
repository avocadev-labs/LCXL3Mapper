#pragma once

#include "Binding.h"

/** JSON persistence for mappings: one preset file per plug-in, optional per-instance overrides. */
namespace mapping_store
{
    /** Serialises a mapping to a JSON string. */
    juce::String toJson (const Mapping&);

    /** Parses a mapping; returns nullopt (and fills `error`) on malformed input. */
    std::optional<Mapping> fromJson (const juce::String& json, juce::String& error);

    /** Default preset file for a plug-in identifier (filesystem-safe). */
    juce::File presetFileFor (const juce::String& pluginIdentifier);

    /** Writes the mapping; returns false if the file could not be written. */
    bool save (const Mapping&, const juce::File&);

    /** Loads a mapping file; nullopt if missing or invalid (`error` explains). */
    std::optional<Mapping> load (const juce::File&, juce::String& error);
}
