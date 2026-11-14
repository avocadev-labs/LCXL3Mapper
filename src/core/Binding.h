#pragma once

#include <juce_core/juce_core.h>
#include <optional>

/** How a binding turns incoming controller values into parameter values. */
enum class BindingMode { absolute, toggle, momentary };

/** Response curve applied to the 0..1 controller position before range scaling. */
enum class Curve { linear, exponential, logarithmic };

/** Whether hardware must "pick up" the current parameter value before it takes control. */
enum class Takeover { pickup, jump };

/** Value shaping shared by every binding mode. */
struct Transform
{
    float min = 0.0f;
    float max = 1.0f;
    bool invert = false;
    Curve curve = Curve::linear;
    /** Number of discrete parameter states; 0 or 1 means continuous. */
    int steps = 0;
};

/** One physical control (MIDI channel + CC) bound to one plug-in parameter by its VST3 ID. */
struct Binding
{
    int channel = 1;
    int controller = 0;
    juce::String parameterId;
    juce::String parameterName;
    BindingMode mode = BindingMode::absolute;
    Takeover takeover = Takeover::pickup;
    Transform transform;
};

/** A named page of bindings; the controller drives one active bank at a time. */
struct Bank
{
    juce::String name;
    std::vector<Binding> bindings;
};

/** Everything persisted for one plug-in (or one instance override). */
struct Mapping
{
    juce::String pluginName;
    juce::String pluginIdentifier;
    std::vector<Bank> banks;
    int activeBank = 0;
};

juce::String toString (BindingMode);
juce::String toString (Curve);
juce::String toString (Takeover);
std::optional<BindingMode> bindingModeFromString (const juce::String&);
std::optional<Curve> curveFromString (const juce::String&);
std::optional<Takeover> takeoverFromString (const juce::String&);
