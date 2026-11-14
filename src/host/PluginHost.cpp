#include "PluginHost.h"
#include "config/Constants.h"

std::unique_ptr<PluginHost> PluginHost::load (const juce::File& pluginFile, juce::String& error)
{
    juce::AudioPluginFormatManager formats;
    juce::addHeadlessDefaultFormatsToManager (formats);

    juce::VST3PluginFormatHeadless vst3;
    juce::OwnedArray<juce::PluginDescription> found;
    vst3.findAllTypesForFile (found, pluginFile.getFullPathName());

    if (found.isEmpty())
    {
        error = "no VST3 plug-in found in " + pluginFile.getFullPathName();
        return nullptr;
    }

    auto instance = formats.createPluginInstance (*found[0], constants::sampleRate, constants::blockSize, error);
    if (instance == nullptr)
        return nullptr;

    return std::unique_ptr<PluginHost> (new PluginHost (std::move (instance), *found[0]));
}

PluginHost::PluginHost (std::unique_ptr<juce::AudioPluginInstance> p, juce::PluginDescription d)
    : plugin (std::move (p)), pluginDescription (std::move (d))
{
    plugin->enableAllBuses();
    plugin->prepareToPlay (constants::sampleRate, constants::blockSize);
    buffer.setSize (juce::jmax (plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels(), 1),
                    constants::blockSize);
}

juce::HostedAudioProcessorParameter* PluginHost::findParameter (const juce::String& parameterId) const
{
    for (auto* param : parameters())
        if (param->getParameterID() == parameterId)
            return param;
    return nullptr;
}

std::vector<juce::HostedAudioProcessorParameter*> PluginHost::parameters() const
{
    std::vector<juce::HostedAudioProcessorParameter*> result;
    for (auto* param : plugin->getParameters())
        if (auto* hosted = dynamic_cast<juce::HostedAudioProcessorParameter*> (param))
            result.push_back (hosted);
    return result;
}

void PluginHost::processSilentBlock()
{
    buffer.clear();
    juce::MidiBuffer midi;
    plugin->processBlock (buffer, midi);
}
