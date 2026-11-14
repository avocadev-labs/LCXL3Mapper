#include "ValueTransform.h"
#include "config/Constants.h"

#include <cmath>

namespace
{
    float applyCurve (float position, Curve curve)
    {
        switch (curve)
        {
            case Curve::exponential: return position * position;
            case Curve::logarithmic: return std::sqrt (position);
            case Curve::linear:      break;
        }
        return position;
    }

    bool isBetween (float value, float a, float b)
    {
        return value >= juce::jmin (a, b) && value <= juce::jmax (a, b);
    }
}

float quantiseToSteps (float normalised, int steps)
{
    if (steps < 2)
        return normalised;

    const auto last = (float) (steps - 1);
    return std::round (normalised * last) / last;
}

float controllerToNormalised (int controllerValue, const Transform& transform)
{
    auto position = (float) juce::jlimit (0, 127, controllerValue) / 127.0f;

    if (transform.invert)
        position = 1.0f - position;

    const auto shaped = applyCurve (position, transform.curve);
    const auto ranged = transform.min + shaped * (transform.max - transform.min);
    return quantiseToSteps (juce::jlimit (0.0f, 1.0f, ranged), transform.steps);
}

float nextToggleValue (float currentNormalised, const Transform& transform)
{
    const auto midpoint = (transform.min + transform.max) * 0.5f;
    const auto isHigh = transform.max >= transform.min ? currentNormalised >= midpoint
                                                       : currentNormalised <= midpoint;
    return isHigh ? transform.min : transform.max;
}

bool SoftTakeover::shouldApply (float target, float current)
{
    const auto tolerance = constants::takeoverTolerance;

    // Someone else moved the parameter since our last write: hand control back to them.
    if (engaged && lastWritten.has_value() && std::abs (current - *lastWritten) > tolerance)
        engaged = false;

    if (! engaged)
    {
        const auto reached = std::abs (target - current) <= tolerance;
        const auto crossed = lastTarget.has_value() && isBetween (current, *lastTarget, target);
        engaged = reached || crossed;
    }

    lastTarget = target;
    return engaged;
}
