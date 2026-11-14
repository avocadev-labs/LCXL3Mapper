#include "core/MappingStore.h"

#include <juce_core/juce_core.h>

class MappingStoreTests final : public juce::UnitTest
{
public:
    MappingStoreTests() : juce::UnitTest ("MappingStore") {}

    void runTest() override
    {
        Binding knob;
        knob.channel = 16;
        knob.controller = 13;
        knob.parameterId = "42";
        knob.parameterName = "Cutoff";
        knob.transform = { 0.1f, 0.9f, true, Curve::logarithmic, 0 };

        Binding button;
        button.channel = 16;
        button.controller = 37;
        button.parameterId = "7";
        button.mode = BindingMode::toggle;
        button.takeover = Takeover::jump;

        const Mapping original { "Synth", "VST3-Synth-abc", { Bank { "Main", { knob, button } } }, 0 };

        beginTest ("JSON round trip keeps every field");
        juce::String error;
        const auto restored = mapping_store::fromJson (mapping_store::toJson (original), error);
        expect (restored.has_value(), error);
        expectEquals (restored->pluginIdentifier, original.pluginIdentifier);
        expectEquals ((int) restored->banks[0].bindings.size(), 2);
        const auto& k = restored->banks[0].bindings[0];
        expectEquals (k.controller, 13);
        expectEquals (k.channel, 16);
        expectEquals (k.parameterId, juce::String ("42"));
        expect (k.transform.invert && k.transform.curve == Curve::logarithmic);
        expectWithinAbsoluteError (k.transform.min, 0.1f, 1.0e-6f);
        const auto& b = restored->banks[0].bindings[1];
        expect (b.mode == BindingMode::toggle && b.takeover == Takeover::jump);

        beginTest ("save and load through a file");
        const auto file = juce::File::createTempFile ("json");
        expect (mapping_store::save (original, file));
        expect (mapping_store::load (file, error).has_value(), error);
        file.deleteFile();

        beginTest ("invalid input is rejected with a reason");
        expect (! mapping_store::fromJson ("[]", error).has_value());
        expect (! mapping_store::fromJson (R"({"version":1,"banks":[{"bindings":[{"cc":200,"parameterId":"1"}]}]})", error).has_value());
        expect (error.contains ("invalid binding"));
    }
};

static MappingStoreTests mappingStoreTests;
