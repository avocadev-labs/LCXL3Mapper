#pragma once

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <memory>

/** Owns one hosted VST3 instance and resolves its parameters by stable VST3 parameter ID. */
class PluginHost
{
public:
    /** Loads the first VST3 found in `pluginFile`; returns nullptr and fills `error` on failure. */
    static std::unique_ptr<PluginHost> load (const juce::File& pluginFile, juce::String& error);

    juce::AudioPluginInstance& instance() { return *plugin; }
    const juce::PluginDescription& description() const { return pluginDescription; }

    /** Parameter with the given VST3 ID, or nullptr if the plug-in has no such parameter. */
    juce::HostedAudioProcessorParameter* findParameter (const juce::String& parameterId) const;

    /** All parameters that expose a host-visible ID. */
    std::vector<juce::HostedAudioProcessorParameter*> parameters() const;

    /** Runs one silent block so the audio processor receives queued parameter changes,
        the way a real host would on its next audio callback. */
    void processSilentBlock();

private:
    PluginHost (std::unique_ptr<juce::AudioPluginInstance>, juce::PluginDescription);

    std::unique_ptr<juce::AudioPluginInstance> plugin;
    juce::PluginDescription pluginDescription;
    juce::AudioBuffer<float> buffer;
};
