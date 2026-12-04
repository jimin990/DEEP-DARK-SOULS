// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FLPlayerAnimInstance.generated.h"

USTRUCT(BlueprintType)
struct FItemAnimSet 
{
	GENERATED_BODY();

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequence> RunAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimSequence> DieAnimation;
};

class ACharacter;
class UCharacterMovementComponent;

UCLASS()
class PROJECTFL_API UFLPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reference")
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reference")
	TObjectPtr<UCharacterMovementComponent> MovementComp;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	bool bIsIdle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	bool bIsFalling;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	float GroundSpeed;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Data")
	float AimYaw;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Data")
	float AimPitch;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	FVector Velocity;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	bool bIsDead = false;

	float PreviousYaw = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	float Lean = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	float SlopeForwardAngle = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	FVector AttackTargetLocation;

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

public:
	FItemAnimSet* CurAnimSet = nullptr;

	void SetAnimSet(FItemAnimSet* AnimSet);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlendSpace")
	TObjectPtr<UBlendSpace> BlendSpace;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlendSpace")
	TObjectPtr<UBlendSpace> BlendSpace_LockOn;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BlendSpace")
	bool isLockOn = false;
};
