// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ProjectOverdrivePawn.h"
#include "ProjectOverdriveSportsCar.generated.h"

/**
 *  Sports car wheeled vehicle implementation
 */
UCLASS(abstract)
class AProjectOverdriveSportsCar : public AProjectOverdrivePawn
{
	GENERATED_BODY()
	
public:

	AProjectOverdriveSportsCar();
};
