#pragma once

#include "Binding.h"

/** Maps a 7-bit controller value (0..127) to a normalised parameter value (0..1).
    @param controllerValue  raw CC value; clamped to 0..127
    @param transform        range, inversion, curve and step quantisation to apply
    @return the normalised parameter value
*/
float controllerToNormalised (int controllerValue, const Transform& transform);

/** Snaps a normalised value to the nearest of `steps` evenly spaced states (no-op when steps < 2). */
float quantiseToSteps (float normalised, int steps);

/** Next value for a toggle binding: flips between the transform's min and max. */
float nextToggleValue (float currentNormalised, const Transform& transform);

/** Soft takeover ("pickup"): hardware only takes control once it reaches the parameter's
    current value, so moving a control never makes the parameter jump. Control is released
    again when the parameter changes behind our back (mouse, automation, preset load). */
class SoftTakeover
{
public:
    /** Decides whether a new hardware target may be applied.
        @param target   the value the hardware asks for
        @param current  the parameter's value right now
        @return true if the target should be written to the parameter
    */
    bool shouldApply (float target, float current);

    /** Records the value the parameter actually holds after we wrote it. */
    void noteApplied (float valueAfterWrite) { lastWritten = valueAfterWrite; }

    bool isEngaged() const { return engaged; }

private:
    bool engaged = false;
    std::optional<float> lastTarget;
    std::optional<float> lastWritten;
};
