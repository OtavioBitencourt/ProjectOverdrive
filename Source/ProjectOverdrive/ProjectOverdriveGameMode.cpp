// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectOverdriveGameMode.h"
#include "ProjectOverdrivePlayerController.h"

AProjectOverdriveGameMode::AProjectOverdriveGameMode()
{
	PlayerControllerClass = AProjectOverdrivePlayerController::StaticClass();
}
