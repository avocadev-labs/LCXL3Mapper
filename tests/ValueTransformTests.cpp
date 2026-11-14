#include "core/ValueTransform.h"

#include <juce_core/juce_core.h>

class ValueTransformTests final : public juce::UnitTest
{
public:
    ValueTransformTests() : juce::UnitTest ("ValueTransform") {}

    void runTest() override
    {
        beginTest ("linear endpoints and clamping");
        expectEquals (controllerToNormalised (0, {}), 0.0f);
        expectEquals (controllerToNormalised (127, {}), 1.0f);
        expectEquals (controllerToNormalised (200, {}), 1.0f);

        beginTest ("invert and range limits");
        Transform limited { 0.2f, 0.6f, true, Curve::linear, 0 };
        expectWithinAbsoluteError (controllerToNormalised (0, limited), 0.6f, 1.0e-6f);
        expectWithinAbsoluteError (controllerToNormalised (127, limited), 0.2f, 1.0e-6f);

        beginTest ("curves stay monotonic and keep endpoints");
        for (auto curve : { Curve::exponential, Curve::logarithmic })
        {
            Transform t { 0.0f, 1.0f, false, curve, 0 };
            expectEquals (controllerToNormalised (127, t), 1.0f);
            expect (controllerToNormalised (40, t) < controllerToNormalised (41, t));
        }
        expect (controllerToNormalised (64, { 0.0f, 1.0f, false, Curve::exponential, 0 }) < 0.5f);
        expect (controllerToNormalised (64, { 0.0f, 1.0f, false, Curve::logarithmic, 0 }) > 0.5f);

        beginTest ("stepped parameters quantise");
        expectEquals (quantiseToSteps (0.3f, 3), 0.5f);
        expectEquals (quantiseToSteps (0.2f, 3), 0.0f);
        expectEquals (quantiseToSteps (0.3f, 0), 0.3f);

        beginTest ("toggle flips between range ends");
        expectEquals (nextToggleValue (0.0f, {}), 1.0f);
        expectEquals (nextToggleValue (1.0f, {}), 0.0f);

        beginTest ("pickup ignores hardware until it reaches the parameter");
        SoftTakeover pickup;
        expect (! pickup.shouldApply (0.1f, 0.5f));
        expect (! pickup.shouldApply (0.3f, 0.5f));
        expect (pickup.shouldApply (0.6f, 0.5f), "crossing the current value engages");
        pickup.noteApplied (0.6f);
        expect (pickup.shouldApply (0.65f, 0.6f));

        beginTest ("external change releases pickup");
        pickup.noteApplied (0.65f);
        expect (! pickup.shouldApply (0.7f, 0.1f), "mouse moved the parameter to 0.1");
        expect (pickup.shouldApply (0.1f, 0.1f));
    }
};

static ValueTransformTests valueTransformTests;
