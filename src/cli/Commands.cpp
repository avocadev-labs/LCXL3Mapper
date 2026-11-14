#include "Commands.h"
#include "config/Constants.h"
#include "core/MappingStore.h"
#include "host/ControllerInput.h"
#include "host/MappingEngine.h"

namespace
{
    struct Session
    {
        std::unique_ptr<PluginHost> host;
        juce::File mappingFile;
    };

    void print (const juce::String& line) { std::cout << line << std::endl; }

    int fail (const juce::String& message)
    {
        std::cerr << "error: " << message << std::endl;
        return 1;
    }

    /** Value of `--name=value` or `--name value`; JUCE only parses the first form for long options. */
    juce::String option (const juce::ArgumentList& args, const juce::String& name, const juce::String& fallback = {})
    {
        if (const auto value = args.getValueForOption (name); value.isNotEmpty())
            return value;

        const auto index = args.indexOfOption (name);
        if (index >= 0 && index + 1 < args.size() && ! args[index + 1].isOption())
            return args[index + 1].text;
        return fallback;
    }

    std::optional<Session> openSession (const juce::ArgumentList& args, juce::String& error)
    {
        if (args.size() < 2)
        {
            error = "missing plug-in path";
            return std::nullopt;
        }

        auto host = PluginHost::load (args[1].resolveAsFile(), error);
        if (host == nullptr)
            return std::nullopt;

        // Per-instance override when --mapping is given, otherwise the plug-in's own preset.
        const auto mappingFile = args.containsOption ("--mapping")
                                     ? juce::File::getCurrentWorkingDirectory().getChildFile (option (args, "--mapping"))
                                     : mapping_store::presetFileFor (host->description().createIdentifierString());
        return Session { std::move (host), mappingFile };
    }

    Mapping loadOrCreate (const Session& session)
    {
        juce::String ignored;
        if (auto existing = mapping_store::load (session.mappingFile, ignored))
            return *existing;

        const auto& desc = session.host->description();
        return { desc.name, desc.createIdentifierString(), { Bank { "Main", {} } }, 0 };
    }

    std::optional<Binding> bindingFromOptions (const juce::ArgumentList& args, const PluginHost& host, juce::String& error)
    {
        if (args.size() < 3)
        {
            error = "missing parameter ID";
            return std::nullopt;
        }

        const auto parameterId = args[2].text;
        auto* param = host.findParameter (parameterId);
        if (param == nullptr)
        {
            error = "plug-in has no parameter with ID " + parameterId;
            return std::nullopt;
        }

        const auto mode = bindingModeFromString (option (args, "--mode", "absolute"));
        const auto curve = curveFromString (option (args, "--curve", "linear"));
        const auto takeover = takeoverFromString (option (args, "--takeover", "pickup"));
        if (! mode || ! curve || ! takeover)
        {
            error = "invalid --mode, --curve or --takeover";
            return std::nullopt;
        }

        Binding b;
        b.parameterId = parameterId;
        b.parameterName = param->getName (64);
        b.mode = *mode;
        b.takeover = *takeover;
        b.transform.curve = *curve;
        b.transform.invert = args.containsOption ("--invert");
        b.transform.min = option (args, "--min", "0").getFloatValue();
        b.transform.max = option (args, "--max", "1").getFloatValue();
        return b;
    }

    /** Replaces any binding on the same control or parameter in the active bank, then saves. */
    int storeBinding (const Session& session, Binding binding)
    {
        auto mapping = loadOrCreate (session);
        auto& bindings = mapping.banks[(size_t) mapping.activeBank].bindings;
        std::erase_if (bindings, [&] (const Binding& b)
        {
            return b.parameterId == binding.parameterId
                || (b.channel == binding.channel && b.controller == binding.controller);
        });
        bindings.push_back (binding);

        if (! mapping_store::save (mapping, session.mappingFile))
            return fail ("could not write " + session.mappingFile.getFullPathName());

        print ("bound ch" + juce::String (binding.channel) + " CC" + juce::String (binding.controller) + " -> "
               + binding.parameterName + " [" + binding.parameterId + "] (" + toString (binding.mode) + ")");
        print ("saved " + session.mappingFile.getFullPathName());
        return 0;
    }

    std::optional<MappingEngine> engineFor (const Session& session, juce::String& error)
    {
        auto mapping = mapping_store::load (session.mappingFile, error);
        if (! mapping)
            return std::nullopt;

        MappingEngine engine (*session.host, *mapping);
        for (const auto& id : engine.unresolvedParameterIds())
            print ("warning: mapped parameter " + id + " not found in this plug-in");
        return engine;
    }

    void printChange (const MappingEngine::Change& c)
    {
        print ("  " + c.parameterName + " = " + juce::String (c.value, 4) + " (" + c.text + ")");
    }
}

namespace commands
{
    int list (const juce::ArgumentList& args)
    {
        juce::String error;
        auto session = openSession (args, error);
        if (! session)
            return fail (error);

        print (session->host->description().name + "  id=" + session->host->description().createIdentifierString());
        for (auto* p : session->host->parameters())
            print (p->getParameterID().paddedRight (' ', 12) + " " + p->getName (40).paddedRight (' ', 40)
                   + " steps=" + juce::String (p->getNumSteps()) + (p->isBoolean() ? " bool" : "")
                   + (p->isDiscrete() ? " discrete" : "") + "  value=" + juce::String (p->getValue(), 4)
                   + " (" + p->getCurrentValueAsText() + ")");
        return 0;
    }

    int bind (const juce::ArgumentList& args)
    {
        juce::String error;
        auto session = openSession (args, error);
        if (! session)
            return fail (error);

        auto binding = bindingFromOptions (args, *session->host, error);
        if (! binding)
            return fail (error);
        if (! args.containsOption ("--cc"))
            return fail ("bind needs --cc (use learn to capture from hardware)");

        binding->controller = option (args, "--cc").getIntValue();
        binding->channel = option (args, "--channel", "1").getIntValue();
        if (! juce::isPositiveAndBelow (binding->controller, 128) || ! juce::isPositiveAndBelow (binding->channel - 1, 16))
            return fail ("--cc must be 0..127 and --channel 1..16");
        return storeBinding (*session, *binding);
    }

    int learn (const juce::ArgumentList& args)
    {
        juce::String error;
        auto session = openSession (args, error);
        if (! session)
            return fail (error);

        auto binding = bindingFromOptions (args, *session->host, error);
        if (! binding)
            return fail (error);

        std::optional<std::pair<int, int>> captured;
        ControllerInput input (constants::controllerPortName,
                               [&] (int channel, int number, int) { if (! captured) captured = { channel, number }; });
        if (! input.isConnected())
            return fail (constants::controllerPortName + " not found");

        print ("learning " + binding->parameterName + ": move a control on the Launch Control XL 3...");
        const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) constants::learnTimeoutMs;
        while (! captured && juce::Time::getMillisecondCounter() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        if (! captured)
            return fail ("timed out waiting for a control");

        binding->channel = captured->first;
        binding->controller = captured->second;
        return storeBinding (*session, *binding);
    }

    int apply (const juce::ArgumentList& args)
    {
        juce::String error;
        auto session = openSession (args, error);
        if (! session)
            return fail (error);

        auto engine = engineFor (*session, error);
        if (! engine)
            return fail (error);

        print ("recalled " + session->mappingFile.getFullPathName());
        for (const auto& c : engine->currentValues())
            printChange (c);

        for (int i = 2; i < args.size(); ++i)
        {
            const auto parts = juce::StringArray::fromTokens (args[i].text, ":", {});
            if (parts.size() != 3)
                continue;

            print ("ch" + parts[0] + " CC" + parts[1] + " = " + parts[2]);
            if (const auto change = engine->handleController (parts[0].getIntValue(), parts[1].getIntValue(), parts[2].getIntValue()))
                printChange (*change);
            else
                print ("  (no change: unbound, held by pickup, or button release)");
        }
        return 0;
    }

    int run (const juce::ArgumentList& args)
    {
        juce::String error;
        auto session = openSession (args, error);
        if (! session)
            return fail (error);

        auto engine = engineFor (*session, error);
        if (! engine)
            return fail (error);

        ControllerInput input (constants::controllerPortName, [&] (int channel, int number, int value)
        {
            if (const auto change = engine->handleController (channel, number, value))
                printChange (*change);
        });

        const auto seconds = option (args, "--seconds", "0").getIntValue();
        print ("running " + session->host->description().name + (seconds > 0 ? " for " + juce::String (seconds) + " s" : "") + " (Ctrl-C to stop)");
        const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) seconds * 1000u;
        while (seconds == 0 || juce::Time::getMillisecondCounter() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        return 0;
    }

    int usage()
    {
        print ("lcxl3map list  <plugin.vst3>\n"
               "lcxl3map bind  <plugin.vst3> <paramId> --cc=N [--channel=C] [options]\n"
               "lcxl3map learn <plugin.vst3> <paramId> [options]\n"
               "lcxl3map apply <plugin.vst3> ch:cc:value ...\n"
               "lcxl3map run   <plugin.vst3> [--seconds=N]\n"
               "options: --mode=absolute|toggle|momentary  --curve=linear|exponential|logarithmic\n"
               "         --takeover=pickup|jump  --invert  --min=0..1  --max=0..1  --mapping=file.json");
        return 2;
    }
}
