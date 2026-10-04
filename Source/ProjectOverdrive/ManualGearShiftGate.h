#pragma once

#include "CoreMinimal.h"

enum class EManualShiftResult : uint8
{
	Unchanged,
	ClutchRequired,
	InvalidGear,
	Accepted
};

/** Rejects a selector movement without queuing it for a later clutch press. */
struct FManualGearShiftGate
{
	float ClutchInput = 0.0f;
	int32 LastSelectorGear = 0;

	EManualShiftResult Request(int32 Gear, int32 ForwardGears, float ClutchThreshold)
	{
		if (Gear == LastSelectorGear)
		{
			return EManualShiftResult::Unchanged;
		}
		// Remember rejected movements too: pressing the clutch afterwards must not shift.
		LastSelectorGear = Gear;
		if (Gear < -1 || Gear > ForwardGears)
		{
			return EManualShiftResult::InvalidGear;
		}
		return ClutchInput >= ClutchThreshold
			? EManualShiftResult::Accepted : EManualShiftResult::ClutchRequired;
	}
};
