#pragma once

#include <juce_core/juce_core.h>

/** Command-line entry points. Each returns a process exit code. */
namespace commands
{
    /** `list <plugin.vst3>`: print every parameter's VST3 ID, name, steps and value. */
    int list (const juce::ArgumentList&);

    /** `bind <plugin.vst3> <paramId> --cc=N [--channel=C] [options]`: add a binding without hardware. */
    int bind (const juce::ArgumentList&);

    /** `learn <plugin.vst3> <paramId> [options]`: bind the next CC received from the controller. */
    int learn (const juce::ArgumentList&);

    /** `apply <plugin.vst3> ch:cc:value...`: load the saved mapping in a fresh host and feed CCs. */
    int apply (const juce::ArgumentList&);

    /** `run <plugin.vst3> [--seconds=N]`: drive the plug-in live from the controller. */
    int run (const juce::ArgumentList&);

    /** Prints usage. */
    int usage();
}
