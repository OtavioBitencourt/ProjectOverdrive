// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectOverdriveWheelFront.h"
#include "UObject/ConstructorHelpers.h"

UProjectOverdriveWheelFront::UProjectOverdriveWheelFront()
{
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	MaxSteerAngle = 40.f;
}