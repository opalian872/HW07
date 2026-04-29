// Fill out your copyright notice in the Description page of Project Settings.


#include "MyPawn.h"
#include "MyPlayerController.h"
#include "EnhancedInputComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"




// Sets default values
AMyPawn::AMyPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	BoxComp = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(BoxComp);

	BoxComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BoxComp->SetCollisionObjectType(ECC_Pawn);
	BoxComp->SetCollisionResponseToAllChannels(ECR_Block);

	SkeletalComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Skeletal Mesh"));
	SkeletalComp->SetupAttachment(BoxComp);

	StaticComp.SetNum(4);
	for (int32 i = 0; i < StaticComp.Num(); i++){

		FName CompName = FName(*FString::Printf(TEXT("StaticMesh_%d"), i + 1));
		StaticComp[i] = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		StaticComp[i]->SetupAttachment(SkeletalComp);
		StaticComp[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StaticComp[i]->SetCollisionResponseToAllChannels(ECR_Ignore);
		StaticComp[i]->SetGenerateOverlapEvents(false);
	}
	WingInterpSpeed = 5.f;

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComp->SetupAttachment(BoxComp);
	SpringArmComp->TargetArmLength = 300.f;
	SpringArmComp->bUsePawnControlRotation = false;

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
	CameraComp->bUsePawnControlRotation = false;

	MaxMoveSpeed = 1000.f;
	Acceleration = 2000.f;
	Inertia = 2000.f;
	AirSpeedModifier = .5f;
	Gravity = -980.f;
	GravityScale = 0.4f;
	MaxVertSpeed = 1000.f;
	MaxFallSpeed = 1500.f;
	VertAcceleration = 2200.f;
	InAirDistance = 50.f;
	GroundStopDistance = 30.f;
	MinGroundDistance = 19.f;
	GroundTraceLength = 300.f;
	GroundDistance = 0.f;

	MouseSensitivity = 1.f;
	MinPitch = -89.9f;
	MaxPitch = 89.9f;
	FlightControlStartDistance = 60.f;
	GroundPitchReturnSpeed = 5.f;
	GroundArmLength = 300.f;
	AirArmLength = 450.f;
	AirCameraPitch = -10.f;
	CameraStateInterpSpeed = 5.f;;
	AirCameraOffset = FVector(0.f, 0.f, 100.f);

	RollPerWheel = 5.f;
	MaxRoll = 45.f;
	RollReturnSpeed = 1.f;
	RollInterpSpeed = 5.f;

	bIsInAir = false;

}

// Called when the game starts or when spawned
void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
	
}



// Called every frame
void AMyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	InAirCheck();
	UpdateGroundPitch(DeltaTime);
	UpdateCameraByFlightState(DeltaTime);
	UpdateRoll(DeltaTime);
	UpdateMove(DeltaTime);
	UpdateVertical(DeltaTime);
	ApplyGravity(DeltaTime);
	UpdateWingRotation(DeltaTime);

	const FVector LocalGravityVelocity = GetActorTransform().InverseTransformVectorNoScale(FVector(0.f, 0.f, GravityVelocity));

	const FVector FinalLocalVelocity = CurrentVelocity + LocalGravityVelocity;
	AddActorLocalOffset(FinalLocalVelocity * DeltaTime, true);


}

// Called to bind functionality to input
void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (AMyPlayerController* PlayerController = Cast<AMyPlayerController>(GetController()))
		{
			if (PlayerController->MoveAction)
			{
				EnhancedInput->BindAction(
					PlayerController->MoveAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Move
				);
			}
			if (PlayerController->MoveAction)
			{
				EnhancedInput->BindAction(
					PlayerController->MoveAction,
					ETriggerEvent::Completed,
					this,
					&AMyPawn::Move
				);
			}
			if (PlayerController->LookAction)
			{
				EnhancedInput->BindAction(
					PlayerController->LookAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Look
				);
			}
			if (PlayerController->RollAction)
			{
				EnhancedInput->BindAction(
					PlayerController->RollAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Roll
				);
			}
			if (PlayerController->RollAction)
			{
				EnhancedInput->BindAction(
					PlayerController->RollAction,
					ETriggerEvent::Completed,
					this,
					&AMyPawn::Roll
				);
			}
			if (PlayerController->VerticalAction)
			{
				EnhancedInput->BindAction(
					PlayerController->VerticalAction,
					ETriggerEvent::Triggered,
					this,
					&AMyPawn::Vertical
				);
			}
			if (PlayerController->VerticalAction)
			{
				EnhancedInput->BindAction(
					PlayerController->VerticalAction,
					ETriggerEvent::Completed,
					this,
					&AMyPawn::Vertical
				);
			}
		}
	}
}



void AMyPawn::Move(const FInputActionValue& value)
{
	if (!Controller) return;

	//UE_LOG(LogTemp, Warning, TEXT("Move called."));

	MoveInput = value.Get<FVector2D>();
}



void AMyPawn::UpdateMove(float DeltaTime)
{
	//UE_LOG(LogTemp, Warning, TEXT("UpdateMove called."));	
	float SpeedModifier = bIsInAir ? AirSpeedModifier : 1.f;

	FVector DesiredDirection = FVector(MoveInput.X, MoveInput.Y, 0.f);
	FVector HorizontalVelocity = FVector(CurrentVelocity.X, CurrentVelocity.Y, 0.f);

	if (!DesiredDirection.IsNearlyZero())
	{
		DesiredDirection = DesiredDirection.GetSafeNormal();

		HorizontalVelocity += DesiredDirection * Acceleration * DeltaTime * SpeedModifier;
		HorizontalVelocity = HorizontalVelocity.GetClampedToMaxSize(MaxMoveSpeed * SpeedModifier);
	}
	else
	{
		HorizontalVelocity = FMath::VInterpConstantTo(
			HorizontalVelocity,
			FVector::ZeroVector,
			DeltaTime,
			Inertia
		);
	}

	CurrentVelocity.X = HorizontalVelocity.X;
	CurrentVelocity.Y = HorizontalVelocity.Y;
	//CurrentVelocity.Z = 0.f;
}

void AMyPawn::Look(const FInputActionValue& value)
{
	if (!Controller) return;

	const FVector2D LookInput = value.Get<FVector2D>();
	const float YawValue = LookInput.X * MouseSensitivity;
	const float PitchValue = LookInput.Y * MouseSensitivity;

	if (GroundDistance < FlightControlStartDistance)
	{
		AddActorLocalRotation(FRotator(0.f, YawValue, 0.f));

		CameraPitch = FMath::Clamp(
			CameraPitch - PitchValue,
			MinPitch,
			MaxPitch
		);
	}
	else
	{
		// 공중에서는 기체 자체가 Pitch/Yaw 회전
		AddActorLocalRotation(FRotator(-PitchValue, YawValue, 0.f));

		// Pitch 과회전 방지
		FRotator NewRotation = GetActorRotation();
		NewRotation.Pitch = FMath::Clamp(
			FRotator::NormalizeAxis(NewRotation.Pitch),
			MinPitch,
			MaxPitch
		);

		SetActorRotation(NewRotation);
	}
	
}

void AMyPawn::Roll(const FInputActionValue& value)
{
	if (!Controller) return;
	if (GroundDistance <= FlightControlStartDistance)
	{
		RollInput = 0.f;
		TargetRoll = 0.f;
		return;
	}

	RollInput = value.Get<float>();
	TargetRoll += RollInput * RollPerWheel;
	TargetRoll = FMath::Clamp(TargetRoll, -MaxRoll, MaxRoll);
}

void AMyPawn::UpdateRoll(float DeltaTime)
{
	TargetRoll = FMath::FInterpTo(
		TargetRoll,
		0.f,
		DeltaTime,
		RollReturnSpeed
	);

	CurrentRoll = FMath::FInterpTo(
		CurrentRoll,
		TargetRoll,
		DeltaTime,
		RollInterpSpeed
	);

	FRotator NewRotation = GetActorRotation();
	NewRotation.Roll = CurrentRoll;
	SetActorRotation(NewRotation);
}

void AMyPawn::Vertical(const FInputActionValue& value)
{
	if (!Controller) return;
	VerticalInput = value.Get<float>();
	//UE_LOG(LogTemp, Warning, TEXT("VerticalInput: %f"), VerticalInput);

}

void AMyPawn::UpdateVertical(float DeltaTime)
{
	if (!bIsInAir)
	{
		if (CurrentVelocity.Z < 0.f) CurrentVelocity.Z = 0.f;
		if (VerticalInput < 0.f) return;
	}
	TargetWingSpeed = VerticalInput * VertAcceleration;
	if (!FMath::IsNearlyZero(VerticalInput))
	{
		CurrentVelocity.Z += VerticalInput *VertAcceleration * DeltaTime;
		CurrentVelocity.Z = FMath::Clamp(CurrentVelocity.Z, -MaxVertSpeed, MaxVertSpeed);
	}
	else
	{
		if (CurrentVelocity.Z > 0.f)
		{
			CurrentVelocity.Z = FMath::FInterpConstantTo(
				CurrentVelocity.Z,
				0.f,
				DeltaTime,
				Inertia
			);
		}
	}
}

void AMyPawn::ApplyGravity(float DeltaTime)
{
	if (!bIsInAir && GroundDistance <= GroundStopDistance)
	{		
		if (GravityVelocity < 0.f) GravityVelocity = 0.f;
		if (GroundDistance < MinGroundDistance)
		{
			AddActorWorldOffset(
				FVector(0.f, 0.f, MinGroundDistance - GroundDistance),
				true
			);
		}
		return;
	}

	if (VerticalInput > 0.f)
	{
		GravityVelocity = FMath::FInterpConstantTo(GravityVelocity, 0.f, DeltaTime, 1000.f);
		GravityVelocity += Gravity * GravityScale * DeltaTime;
		if (GravityVelocity < -MaxFallSpeed*GravityScale) GravityVelocity = -MaxFallSpeed * GravityScale;

	}
	else GravityVelocity += Gravity * DeltaTime;

	if (GravityVelocity < -MaxFallSpeed) GravityVelocity = -MaxFallSpeed;
}

bool AMyPawn::InAirCheck()
{
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	FHitResult HitResult;


	bool bHit = UKismetSystemLibrary::LineTraceSingle(
		GetWorld(),
		GetActorLocation(),
		GetActorLocation() - FVector(0.f, 0.f, GroundTraceLength),
		UEngineTypes::ConvertToTraceType(ECC_Visibility),
		false, // bTraceComplex
		ActorsToIgnore,
		EDrawDebugTrace::ForOneFrame,
		HitResult,
		true, // bIgnoreSelf
		FLinearColor::Red,
		FLinearColor::Green,
		0.f
	);
	if (bHit)
	{
		GroundDistance = HitResult.Distance;
		//UE_LOG(LogTemp, Warning, TEXT("Ground Detected / Distance: %.2f / Hit Actor: %s"),
		//	GroundDistance,
		//	*HitResult.GetActor()->GetName()
		//);
		bIsInAir = GroundDistance > InAirDistance;
	}
	else
	{
		GroundDistance = GroundTraceLength;
		bIsInAir = true;

		//UE_LOG(LogTemp, Warning, TEXT("No Ground Detected"));
	}	
	return bHit;
}

void AMyPawn::UpdateGroundPitch(float DeltaTime)
{
	if (GroundDistance > FlightControlStartDistance)
	{
		return;
	}

	FRotator NewRotation = GetActorRotation();

	const float CurrentPitch = FRotator::NormalizeAxis(NewRotation.Pitch);

	if (!FMath::IsNearlyZero(CurrentPitch, 0.1f))
	{
		NewRotation.Pitch = FMath::FInterpTo(
			CurrentPitch,
			0.f,
			DeltaTime,
			GroundPitchReturnSpeed
		);

		SetActorRotation(NewRotation);
	}
}

void AMyPawn::UpdateCameraByFlightState(float DeltaTime)
{
	float TargetArmLength = GroundDistance > FlightControlStartDistance
		? AirArmLength
		: GroundArmLength;

	FVector TargetOffset = GroundDistance > FlightControlStartDistance
		? AirCameraOffset
		: FVector(0.f,0.f,0.f);

	float TargetPitch = GroundDistance > FlightControlStartDistance
		? AirCameraPitch
		: CameraPitch;

	SpringArmComp->TargetArmLength = FMath::FInterpTo(
		SpringArmComp->TargetArmLength,
		TargetArmLength,
		DeltaTime,
		CameraStateInterpSpeed
	);

	SpringArmComp->SocketOffset = FMath::VInterpTo(
		SpringArmComp->SocketOffset,
		TargetOffset,
		DeltaTime,
		CameraStateInterpSpeed
	);

	const FRotator TargetRotation = FRotator(TargetPitch, 0.f, 0.f);

	const FRotator NewRotation = FMath::RInterpTo(
		SpringArmComp->GetRelativeRotation(),
		TargetRotation,
		DeltaTime,
		CameraStateInterpSpeed
	);

	SpringArmComp->SetRelativeRotation(NewRotation);
}

void AMyPawn::UpdateWingRotation(float DeltaTime)
{
	if (StaticComp.Num() <= 0) return;	

	if (!bIsInAir)
	{
		CurrentWingSpeed = 0.f;
		TargetWingSpeed = 0.f;
		return;
	}
	
	CurrentWingSpeed = FMath::FInterpTo(
		CurrentWingSpeed,
		TargetWingSpeed,
		DeltaTime,
		WingInterpSpeed
	);
	if (FMath::IsNearlyZero(CurrentWingSpeed, 1.f))
	{
		CurrentWingSpeed = 0.f;
		return;
	}
	float RotationAmount = CurrentWingSpeed * DeltaTime;

	for (int32 i = 0; i < StaticComp.Num(); i++)
	{
		if (!StaticComp[i])
		{
			continue;
		}
		float Direction = (i % 2 == 0) ? 1.f : -1.f;
		FRotator DeltaRotation = FRotator(0.f, RotationAmount*Direction, 0.f);
		StaticComp[i]->AddLocalRotation(DeltaRotation);
	}
}
