// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectOverdriveWheelRear.h"
#include "UObject/ConstructorHelpers.h"

UProjectOverdriveWheelRear::UProjectOverdriveWheelRear()
{
	AxleType = EAxleType::Rear;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
}