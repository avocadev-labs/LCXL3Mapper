#pragma once

#include "core/ValueTransform.h"
#include "host/PluginHost.h"

/** Applies controller messages to a hosted plug-in through the active bank of a mapping.
    Must be called on the message thread: VST3 edit controllers expect parameter edits there. */
class MappingEngine
{
public:
    /** Result of a message that changed a parameter, for logging and UI. */
    struct Change
    {
        juce::String parameterName;
        float value;
        juce::String text;
    };

    MappingEngine (PluginHost&, const Mapping&);

    /** Routes one CC; returns the change it caused, or nullopt if unbound or held back by pickup. */
    std::optional<Change> handleController (int channel, int controller, int value);

    /** Parameter IDs in the active bank that this plug-in does not have. */
    juce::StringArray unresolvedParameterIds() const { return unresolved; }

    /** Names and current values of every bound parameter, for showing recalled state. */
    std::vector<Change> currentValues() const;

private:
    struct Slot
    {
        Binding binding;
        juce::HostedAudioProcessorParameter* parameter;
        SoftTakeover takeover;
        bool pressed = false;
    };

    std::optional<float> targetFor (Slot&, int value) const;
    Change write (Slot&, float normalised);

    PluginHost& host;
    std::vector<Slot> slots;
    juce::StringArray unresolved;
};
