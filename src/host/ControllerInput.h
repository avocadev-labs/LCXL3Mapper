#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <functional>

/** Listens to one controller port by name, delivers CCs on the message thread,
    and reopens the port automatically when the device is unplugged and reconnected. */
class ControllerInput : private juce::MidiInputCallback, private juce::Timer
{
public:
    /** Receives (channel 1..16, controller number, value) on the message thread. */
    using Handler = std::function<void (int, int, int)>;

    ControllerInput (juce::String portName, Handler);
    ~ControllerInput() override;

    bool isConnected() const { return device != nullptr; }

private:
    void timerCallback() override;
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;
    std::optional<juce::MidiDeviceInfo> findPort() const;

    const juce::String portName;
    Handler handler;
    std::unique_ptr<juce::MidiInput> device;
    juce::String openIdentifier;
};
