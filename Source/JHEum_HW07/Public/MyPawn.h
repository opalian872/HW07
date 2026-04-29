// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MyPawn.generated.h"


class UBoxComponent; 
class USkeletalMeshComponent;
class USpringArmComponent;
class UCameraComponent;
struct FInputActionValue;


UCLASS()
class JHEUM_HW07_API AMyPawn : public APawn
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AMyPawn();


	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
		USpringArmComponent* SpringArmComp;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
		UCameraComponent* CameraComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
		UBoxComponent* BoxComp;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
		USkeletalMeshComponent* SkeletalComp;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
		TArray<UStaticMeshComponent*> StaticComp;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
		float WingInterpSpeed = 5.f;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MaxMoveSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float Acceleration;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float Inertia;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float AirSpeedModifier;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float Gravity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float GravityScale;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MaxVertSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MaxFallSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float VertAcceleration;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float InAirDistance;// InAirDistance: 이 거리보다 멀면 공중 상태로 판단
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float GroundStopDistance;// GroundStopDistance: 이 거리 이하면 낙하 속도 제거
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MinGroundDistance; // MinGroundDistance: 지면에 너무 가까울 때 보정할 최소 거리

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Trace")
	float GroundTraceLength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ground Trace")
	float GroundDistance;
	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	float MouseSensitivity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	float MinPitch;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	float MaxPitch;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	float FlightControlStartDistance;// FlightControlStartDistance: 이 거리보다 멀면 Pitch/Roll 공중 조작 허용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	float GroundPitchReturnSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float GroundArmLength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float AirArmLength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float AirCameraPitch;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CameraStateInterpSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	FVector AirCameraOffset;



	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roll")
	float RollPerWheel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roll")
	float MaxRoll;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roll")
	float RollReturnSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roll")
	float RollInterpSpeed;

	
	




protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	FVector2D MoveInput;
	FVector CurrentVelocity = FVector::ZeroVector;
	bool bIsInAir;
	float GravityVelocity = 0.f;

	float VerticalInput = 0.f;
	float TargetWingSpeed = 0.f;
	float CurrentWingSpeed = 0.f;

	float CameraPitch = 0.f;

	float RollInput = 0.f;
	float CurrentRoll = 0.f;
	float TargetRoll = 0.f;

	UFUNCTION()
	void Move(const FInputActionValue& value);
	UFUNCTION()
	void UpdateMove(float DeltaTime);	

	UFUNCTION()
	void Look(const FInputActionValue& value);

	UFUNCTION()
	void Roll(const FInputActionValue& value);
	UFUNCTION()
	void UpdateRoll(float DeltaTime);

	UFUNCTION()
	void Vertical(const FInputActionValue& value);
	UFUNCTION()
	void UpdateVertical(float DeltaTime);

	UFUNCTION()
	void ApplyGravity(float DeltaTime);

	UFUNCTION()
	bool InAirCheck();

	UFUNCTION()
	void UpdateGroundPitch(float DeltaTime);

	UFUNCTION()
	void UpdateCameraByFlightState(float DeltaTime);

	UFUNCTION()
	void UpdateWingRotation(float DeltaTime);
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
