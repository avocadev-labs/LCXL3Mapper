#include "ControllerInput.h"
#include "config/Constants.h"

ControllerInput::ControllerInput (juce::String name, Handler h)
    : portName (std::move (name)), handler (std::move (h))
{
    timerCallback();
    startTimer (constants::reconnectPollMs);
}

ControllerInput::~ControllerInput()
{
    stopTimer();
    if (device != nullptr)
        device->stop();
}

std::optional<juce::MidiDeviceInfo> ControllerInput::findPort() const
{
    for (const auto& info : juce::MidiInput::getAvailableDevices())
        if (info.name == portName)
            return info;
    return std::nullopt;
}

void ControllerInput::timerCallback()
{
    const auto port = findPort();

    // Port vanished, or came back under a new identifier: drop the stale handle first.
    if (device != nullptr && (! port || port->identifier != openIdentifier))
    {
        device->stop();
        device.reset();
        juce::Logger::writeToLog ("controller disconnected: " + portName);
    }

    if (device == nullptr && port)
    {
        device = juce::MidiInput::openDevice (port->identifier, this);
        if (device != nullptr)
        {
            openIdentifier = port->identifier;
            device->start();
            juce::Logger::writeToLog ("controller connected: " + portName);
        }
    }
}

void ControllerInput::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& message)
{
    if (! message.isController())
        return;

    juce::MessageManager::callAsync ([deliver = handler, channel = message.getChannel(),
                                      number = message.getControllerNumber(),
                                      value = message.getControllerValue()]
                                     { deliver (channel, number, value); });
}
