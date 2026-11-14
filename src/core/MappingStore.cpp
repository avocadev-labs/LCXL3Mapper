#include "MappingStore.h"
#include "config/Constants.h"

namespace
{
    constexpr int formatVersion = 1;

    template <typename Enum>
    std::optional<Enum> parseEnum (const juce::String& text, std::initializer_list<Enum> values)
    {
        for (auto value : values)
            if (toString (value) == text)
                return value;
        return std::nullopt;
    }

    juce::var bindingToVar (const Binding& b)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty ("channel", b.channel);
        obj->setProperty ("cc", b.controller);
        obj->setProperty ("parameterId", b.parameterId);
        obj->setProperty ("parameterName", b.parameterName);
        obj->setProperty ("mode", toString (b.mode));
        obj->setProperty ("takeover", toString (b.takeover));
        obj->setProperty ("min", b.transform.min);
        obj->setProperty ("max", b.transform.max);
        obj->setProperty ("invert", b.transform.invert);
        obj->setProperty ("curve", toString (b.transform.curve));
        obj->setProperty ("steps", b.transform.steps);
        return juce::var (obj);
    }

    std::optional<Binding> bindingFromVar (const juce::var& v, juce::String& error)
    {
        Binding b;
        b.channel = (int) v.getProperty ("channel", 1);
        b.controller = (int) v.getProperty ("cc", -1);
        b.parameterId = v.getProperty ("parameterId", {}).toString();
        b.parameterName = v.getProperty ("parameterName", {}).toString();
        b.transform.min = (float) (double) v.getProperty ("min", 0.0);
        b.transform.max = (float) (double) v.getProperty ("max", 1.0);
        b.transform.invert = (bool) v.getProperty ("invert", false);
        b.transform.steps = (int) v.getProperty ("steps", 0);

        const auto mode = bindingModeFromString (v.getProperty ("mode", "absolute").toString());
        const auto takeover = takeoverFromString (v.getProperty ("takeover", "pickup").toString());
        const auto curve = curveFromString (v.getProperty ("curve", "linear").toString());

        if (! juce::isPositiveAndBelow (b.controller, 128) || ! juce::isPositiveAndBelow (b.channel - 1, 16)
            || b.parameterId.isEmpty() || ! mode || ! takeover || ! curve)
        {
            error = "invalid binding: " + juce::JSON::toString (v, true);
            return std::nullopt;
        }

        b.mode = *mode;
        b.takeover = *takeover;
        b.transform.curve = *curve;
        return b;
    }
}

juce::String toString (BindingMode m)
{
    switch (m)
    {
        case BindingMode::toggle:    return "toggle";
        case BindingMode::momentary: return "momentary";
        case BindingMode::absolute:  break;
    }
    return "absolute";
}

juce::String toString (Curve c)
{
    switch (c)
    {
        case Curve::exponential: return "exponential";
        case Curve::logarithmic: return "logarithmic";
        case Curve::linear:      break;
    }
    return "linear";
}

juce::String toString (Takeover t) { return t == Takeover::jump ? "jump" : "pickup"; }

std::optional<BindingMode> bindingModeFromString (const juce::String& s)
{
    return parseEnum (s, { BindingMode::absolute, BindingMode::toggle, BindingMode::momentary });
}

std::optional<Curve> curveFromString (const juce::String& s)
{
    return parseEnum (s, { Curve::linear, Curve::exponential, Curve::logarithmic });
}

std::optional<Takeover> takeoverFromString (const juce::String& s)
{
    return parseEnum (s, { Takeover::pickup, Takeover::jump });
}

namespace mapping_store
{
    juce::String toJson (const Mapping& m)
    {
        juce::Array<juce::var> banks;
        for (const auto& bank : m.banks)
        {
            juce::Array<juce::var> bindings;
            for (const auto& b : bank.bindings)
                bindings.add (bindingToVar (b));

            auto* bankObj = new juce::DynamicObject();
            bankObj->setProperty ("name", bank.name);
            bankObj->setProperty ("bindings", bindings);
            banks.add (juce::var (bankObj));
        }

        auto* root = new juce::DynamicObject();
        root->setProperty ("version", formatVersion);
        root->setProperty ("pluginName", m.pluginName);
        root->setProperty ("pluginIdentifier", m.pluginIdentifier);
        root->setProperty ("activeBank", m.activeBank);
        root->setProperty ("banks", banks);
        return juce::JSON::toString (juce::var (root));
    }

    std::optional<Mapping> fromJson (const juce::String& json, juce::String& error)
    {
        juce::var root;
        if (const auto result = juce::JSON::parse (json, root); result.failed() || ! root.isObject())
        {
            error = "not a JSON object: " + result.getErrorMessage();
            return std::nullopt;
        }

        if ((int) root.getProperty ("version", 0) != formatVersion)
        {
            error = "unsupported mapping version";
            return std::nullopt;
        }

        Mapping m;
        m.pluginName = root.getProperty ("pluginName", {}).toString();
        m.pluginIdentifier = root.getProperty ("pluginIdentifier", {}).toString();

        if (const auto* banks = root.getProperty ("banks", {}).getArray())
        {
            for (const auto& bankVar : *banks)
            {
                Bank bank { bankVar.getProperty ("name", "Bank").toString(), {} };
                if (const auto* bindings = bankVar.getProperty ("bindings", {}).getArray())
                    for (const auto& bindingVar : *bindings)
                    {
                        auto binding = bindingFromVar (bindingVar, error);
                        if (! binding)
                            return std::nullopt;
                        bank.bindings.push_back (*binding);
                    }
                m.banks.push_back (std::move (bank));
            }
        }

        m.activeBank = juce::jlimit (0, juce::jmax (0, (int) m.banks.size() - 1),
                                     (int) root.getProperty ("activeBank", 0));
        return m;
    }

    juce::File presetFileFor (const juce::String& pluginIdentifier)
    {
        return constants::presetDirectory().getChildFile (juce::File::createLegalFileName (pluginIdentifier) + ".json");
    }

    bool save (const Mapping& m, const juce::File& file)
    {
        return file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText (toJson (m));
    }

    std::optional<Mapping> load (const juce::File& file, juce::String& error)
    {
        if (! file.existsAsFile())
        {
            error = "no mapping at " + file.getFullPathName();
            return std::nullopt;
        }
        return fromJson (file.loadFileAsString(), error);
    }
}
