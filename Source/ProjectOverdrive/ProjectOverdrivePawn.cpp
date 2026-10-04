// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectOverdrivePawn.h"
#include "ProjectOverdriveWheelFront.h"
#include "ProjectOverdriveWheelRear.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ProjectOverdrive.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "VehiclePawn"

AProjectOverdrivePawn::AProjectOverdrivePawn()
{
	// construct the front camera boom
	FrontSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Front Spring Arm"));
	FrontSpringArm->SetupAttachment(GetMesh());
	FrontSpringArm->TargetArmLength = 0.0f;
	FrontSpringArm->bDoCollisionTest = false;
	FrontSpringArm->bEnableCameraRotationLag = true;
	FrontSpringArm->CameraRotationLagSpeed = 15.0f;
	FrontSpringArm->SetRelativeLocation(FVector(30.0f, 0.0f, 120.0f));

	FrontCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Front Camera"));
	FrontCamera->SetupAttachment(FrontSpringArm);
	FrontCamera->bAutoActivate = false;

	// construct the back camera boom
	BackSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Back Spring Arm"));
	BackSpringArm->SetupAttachment(GetMesh());
	BackSpringArm->TargetArmLength = 650.0f;
	BackSpringArm->SocketOffset.Z = 150.0f;
	BackSpringArm->bDoCollisionTest = false;
	BackSpringArm->bInheritPitch = false;
	BackSpringArm->bInheritRoll = false;
	BackSpringArm->bEnableCameraRotationLag = true;
	BackSpringArm->CameraRotationLagSpeed = 2.0f;
	BackSpringArm->CameraLagMaxDistance = 50.0f;

	BackCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Back Camera"));
	BackCamera->SetupAttachment(BackSpringArm);

	// Configure the car mesh
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(FName("Vehicle"));

	// get the Chaos Wheeled movement component
	ChaosVehicleMovement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());

}

void AProjectOverdrivePawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// steering
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::Steering);
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::Steering);

		// throttle
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::Throttle);
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::Throttle);

		// break
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::Brake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Started, this, &AProjectOverdrivePawn::StartBrake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::StopBrake);

		// H-pattern selector and clutch
		if (bUseManualTransmission && ClutchAction && GearSelectionAction)
		{
			EnhancedInputComponent->BindAction(ClutchAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::Clutch);
			EnhancedInputComponent->BindAction(ClutchAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::Clutch);
			EnhancedInputComponent->BindAction(ClutchAction, ETriggerEvent::Canceled, this, &AProjectOverdrivePawn::Clutch);
			EnhancedInputComponent->BindAction(GearSelectionAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::SelectGear);
			EnhancedInputComponent->BindAction(GearSelectionAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::SelectGear);
			EnhancedInputComponent->BindAction(GearSelectionAction, ETriggerEvent::Canceled, this, &AProjectOverdrivePawn::SelectGear);
		}

		// handbrake
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &AProjectOverdrivePawn::StartHandbrake);
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &AProjectOverdrivePawn::StopHandbrake);

		// look around
		EnhancedInputComponent->BindAction(LookAroundAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::LookAround);

		// toggle camera
		EnhancedInputComponent->BindAction(ToggleCameraAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::ToggleCamera);

		// reset the vehicle
		EnhancedInputComponent->BindAction(ResetVehicleAction, ETriggerEvent::Triggered, this, &AProjectOverdrivePawn::ResetVehicle);
	}
	else
	{
		UE_LOG(LogProjectOverdrive, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProjectOverdrivePawn::BeginPlay()
{
	Super::BeginPlay();

	if (bUseManualTransmission)
	{
		// Reverse-as-brake would otherwise select first/reverse without the clutch gate.
		ChaosVehicleMovement->bReverseAsBrake = false;
		ChaosVehicleMovement->bThrottleAsBrake = false;
		ChaosVehicleMovement->SetUseAutomaticGears(false);
		ChaosVehicleMovement->SetTargetGear(0, true);
		UE_LOG(LogProjectOverdrive, Log, TEXT("MANUAL TRANSMISSION: neutral, clutch threshold %.2f"), ClutchShiftThreshold);
	}

	// set up the flipped check timer
	GetWorld()->GetTimerManager().SetTimer(FlipCheckTimer, this, &AProjectOverdrivePawn::FlippedCheck, FlipCheckTime, true);
}

void AProjectOverdrivePawn::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	// clear the flipped check timer
	GetWorld()->GetTimerManager().ClearTimer(FlipCheckTimer);

	Super::EndPlay(EndPlayReason);
}

void AProjectOverdrivePawn::Tick(float Delta)
{
	Super::Tick(Delta);

	// add some angular damping if the vehicle is in midair
	bool bMovingOnGround = ChaosVehicleMovement->IsMovingOnGround();
	GetMesh()->SetAngularDamping(bMovingOnGround ? 0.0f : 3.0f);

	// realign the camera yaw to face front
	float CameraYaw = BackSpringArm->GetRelativeRotation().Yaw;
	CameraYaw = FMath::FInterpTo(CameraYaw, 0.0f, Delta, 1.0f);

	BackSpringArm->SetRelativeRotation(FRotator(0.0f, CameraYaw, 0.0f));
}

void AProjectOverdrivePawn::Steering(const FInputActionValue& Value)
{
	// route the input
	DoSteering(Value.Get<float>());
}

void AProjectOverdrivePawn::Throttle(const FInputActionValue& Value)
{
	// route the input
	DoThrottle(Value.Get<float>());
}

void AProjectOverdrivePawn::Brake(const FInputActionValue& Value)
{
	// route the input
	DoBrake(Value.Get<float>());
}

void AProjectOverdrivePawn::Clutch(const FInputActionValue& Value)
{
	DoClutch(Value.Get<float>());
}

void AProjectOverdrivePawn::SelectGear(const FInputActionValue& Value)
{
	DoSelectGear(FMath::RoundToInt(Value.Get<float>()));
}

void AProjectOverdrivePawn::DoClutch(float ClutchValue)
{
	ManualShiftGate.ClutchInput = FMath::Clamp(ClutchValue, 0.0f, 1.0f);
}

bool AProjectOverdrivePawn::DoSelectGear(int32 Gear)
{
	if (!bUseManualTransmission)
	{
		return false;
	}
	const EManualShiftResult Result = ManualShiftGate.Request(
		Gear, ChaosVehicleMovement->TransmissionSetup.ForwardGearRatios.Num(), ClutchShiftThreshold);
	if (Result == EManualShiftResult::Accepted)
	{
		ChaosVehicleMovement->SetTargetGear(Gear, true);
		UE_LOG(LogProjectOverdrive, Log, TEXT("MANUAL SHIFT ACCEPTED: gear=%d clutch=%.3f"), Gear, ManualShiftGate.ClutchInput);
		return true;
	}
	if (Result != EManualShiftResult::Unchanged)
	{
		UE_LOG(LogProjectOverdrive, Log, TEXT("MANUAL SHIFT REJECTED: gear=%d clutch=%.3f reason=%s"),
			Gear, ManualShiftGate.ClutchInput, Result == EManualShiftResult::ClutchRequired ? TEXT("clutch required") : TEXT("invalid gear"));
	}
	return false;
}

void AProjectOverdrivePawn::StartBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStart();
}

void AProjectOverdrivePawn::StopBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStop();
}

void AProjectOverdrivePawn::StartHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStart();
}

void AProjectOverdrivePawn::StopHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStop();
}

void AProjectOverdrivePawn::LookAround(const FInputActionValue& Value)
{
	// route the input
	DoLookAround(Value.Get<float>());
}

void AProjectOverdrivePawn::ToggleCamera(const FInputActionValue& Value)
{
	// route the input
	DoToggleCamera();
}

void AProjectOverdrivePawn::ResetVehicle(const FInputActionValue& Value)
{
	// route the input
	DoResetVehicle();
}

void AProjectOverdrivePawn::DoSteering(float SteeringValue)
{
	// add the input
	ChaosVehicleMovement->SetSteeringInput(SteeringValue);
}

void AProjectOverdrivePawn::DoThrottle(float ThrottleValue)
{
	// add the input
	ChaosVehicleMovement->SetThrottleInput(ThrottleValue);

	// reset the brake input
	ChaosVehicleMovement->SetBrakeInput(0.0f);
}

void AProjectOverdrivePawn::DoBrake(float BrakeValue)
{
	// add the input
	ChaosVehicleMovement->SetBrakeInput(BrakeValue);

	// reset the throttle input
	ChaosVehicleMovement->SetThrottleInput(0.0f);
}

void AProjectOverdrivePawn::DoBrakeStart()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(true);
}

void AProjectOverdrivePawn::DoBrakeStop()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(false);

	// reset brake input to zero
	ChaosVehicleMovement->SetBrakeInput(0.0f);
}

void AProjectOverdrivePawn::DoHandbrakeStart()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(true);

	// call the Blueprint hook for the break lights
	BrakeLights(true);
}

void AProjectOverdrivePawn::DoHandbrakeStop()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(false);

	// call the Blueprint hook for the break lights
	BrakeLights(false);
}

void AProjectOverdrivePawn::DoLookAround(float YawDelta)
{
	// rotate the spring arm
	BackSpringArm->AddLocalRotation(FRotator(0.0f, YawDelta, 0.0f));
}

void AProjectOverdrivePawn::DoToggleCamera()
{
	// toggle the active camera flag
	bFrontCameraActive = !bFrontCameraActive;

	FrontCamera->SetActive(bFrontCameraActive);
	BackCamera->SetActive(!bFrontCameraActive);
}

void AProjectOverdrivePawn::DoResetVehicle()
{
	// reset to a location slightly above our current one
	FVector ResetLocation = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	// reset to our yaw. Ignore pitch and roll
	FRotator ResetRotation = GetActorRotation();
	ResetRotation.Pitch = 0.0f;
	ResetRotation.Roll = 0.0f;

	// teleport the actor to the reset spot and reset physics
	SetActorTransform(FTransform(ResetRotation, ResetLocation, FVector::OneVector), false, nullptr, ETeleportType::TeleportPhysics);

	GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
}

void AProjectOverdrivePawn::FlippedCheck()
{
	// check the difference in angle between the mesh's up vector and world up
	const float UpDot = FVector::DotProduct(FVector::UpVector, GetMesh()->GetUpVector());

	if (UpDot < FlipCheckMinDot)
	{
		// is this the second time we've checked that the vehicle is still flipped?
		if (bPreviousFlipCheck)
		{
			// reset the vehicle to upright
			DoResetVehicle();
		}

		// set the flipped check flag so the next check resets the car
		bPreviousFlipCheck = true;

	} else {

		// we're upright. reset the flipped check flag
		bPreviousFlipCheck = false;
	}
}

#undef LOCTEXT_NAMESPACE
