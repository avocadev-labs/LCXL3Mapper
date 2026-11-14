#include "cli/Commands.h"

#include <juce_events/juce_events.h>

int main (int argc, char* argv[])
{
    // VST3 hosting and MIDI callbacks both need a live message thread.
    juce::ScopedJuceInitialiser_GUI juce;
    const juce::ArgumentList args (argc, argv);
    const auto command = args.size() > 0 ? args[0].text : juce::String();

    if (command == "list")  return commands::list (args);
    if (command == "bind")  return commands::bind (args);
    if (command == "learn") return commands::learn (args);
    if (command == "apply") return commands::apply (args);
    if (command == "run")   return commands::run (args);
    return commands::usage();
}
