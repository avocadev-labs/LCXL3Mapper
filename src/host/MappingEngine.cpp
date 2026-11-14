#include "MappingEngine.h"
#include "config/Constants.h"

namespace
{
    /** Discrete parameters quantise automatically unless the binding sets its own step count. */
    Transform effectiveTransform (const Binding& binding, const juce::HostedAudioProcessorParameter& param)
    {
        auto transform = binding.transform;
        const auto steps = param.getNumSteps();
        if (transform.steps == 0 && param.isDiscrete() && steps >= 2 && steps <= 128)
            transform.steps = steps;
        return transform;
    }
}

MappingEngine::MappingEngine (PluginHost& h, const Mapping& mapping) : host (h)
{
    if (mapping.banks.empty())
        return;

    for (const auto& binding : mapping.banks[(size_t) mapping.activeBank].bindings)
    {
        if (auto* param = host.findParameter (binding.parameterId))
        {
            auto resolved = binding;
            resolved.transform = effectiveTransform (binding, *param);
            slots.push_back ({ resolved, param, {} });
        }
        else
        {
            unresolved.add (binding.parameterId);
        }
    }
}

std::optional<MappingEngine::Change> MappingEngine::handleController (int channel, int controller, int value)
{
    for (auto& slot : slots)
    {
        if (slot.binding.channel != channel || slot.binding.controller != controller)
            continue;

        if (const auto target = targetFor (slot, value))
            return write (slot, *target);
        return std::nullopt;
    }
    return std::nullopt;
}

std::optional<float> MappingEngine::targetFor (Slot& slot, int value) const
{
    const auto& transform = slot.binding.transform;
    const auto current = slot.parameter->getValue();
    const auto pressed = value >= constants::buttonPressThreshold;
    const auto wasPressed = std::exchange (slot.pressed, pressed);

    switch (slot.binding.mode)
    {
        case BindingMode::toggle:
            if (pressed && ! wasPressed)
                return nextToggleValue (current, transform);
            return std::nullopt;

        case BindingMode::momentary:
            if (pressed == wasPressed)
                return std::nullopt;
            return pressed ? transform.max : transform.min;

        case BindingMode::absolute:
            break;
    }

    const auto target = controllerToNormalised (value, transform);
    if (slot.binding.takeover == Takeover::pickup && ! slot.takeover.shouldApply (target, current))
        return std::nullopt;
    return target;
}

MappingEngine::Change MappingEngine::write (Slot& slot, float normalised)
{
    auto& param = *slot.parameter;
    param.beginChangeGesture();
    param.setValueNotifyingHost (normalised);
    param.endChangeGesture();
    host.processSilentBlock();

    const auto actual = param.getValue();
    slot.takeover.noteApplied (actual);
    return { slot.binding.parameterName, actual, param.getCurrentValueAsText() };
}

std::vector<MappingEngine::Change> MappingEngine::currentValues() const
{
    std::vector<Change> values;
    for (const auto& slot : slots)
        values.push_back ({ slot.binding.parameterName, slot.parameter->getValue(),
                            slot.parameter->getCurrentValueAsText() });
    return values;
}
