// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/FLPlayerAnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "KismetAnimationLibrary.h"
#include "Characters/FLCharacterPlayer.h"

void UFLPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	if (OwnerCharacter = Cast<ACharacter>(GetOwningActor()))
	{
		MovementComp = OwnerCharacter->GetCharacterMovement();
	}
}

void UFLPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (MovementComp)
	{
		Velocity = MovementComp->Velocity;
		GroundSpeed = Velocity.Size2D();

		bIsIdle = GroundSpeed < 3.f && MovementComp->GetCurrentAcceleration() == FVector::ZeroVector;
		bIsFalling = MovementComp->IsFalling();

		FRotator ControlRot = OwnerCharacter->GetControlRotation();
		FRotator PlayerRot = OwnerCharacter->GetActorRotation();
		FRotator DeltaRot = (ControlRot - PlayerRot).GetNormalized();

		AimYaw = DeltaRot.Yaw;
		AimPitch = DeltaRot.Pitch;

		const float CurrentYaw =
			OwnerCharacter->GetActorRotation().Yaw;

		const float DeltaYaw =
			FMath::FindDeltaAngleDegrees(PreviousYaw, CurrentYaw);

		if (DeltaSeconds > KINDA_SMALL_NUMBER)
		{
			const float YawRate = DeltaYaw / DeltaSeconds;

			const float TargetLean =
				FMath::Clamp(YawRate / 360.f, -1.f, 1.f);

			Lean = FMath::FInterpTo(
				Lean,
				TargetLean,
				DeltaSeconds,
				6.f
			);
		}

		PreviousYaw = CurrentYaw;

		SlopeForwardAngle = GroundSpeed;
	}

	UAbilitySystemComponent* ASC =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);

	if (!ASC)
	{
		bIsDead = false;
		return;
	}

	const FGameplayTag DeadTag =
		FGameplayTag::RequestGameplayTag(TEXT("State.Dead"), false);

	bIsDead = DeadTag.IsValid() && ASC->HasMatchingGameplayTag(DeadTag);

	// юс╫ц

	AFLCharacterPlayer* FLPlayer = Cast<AFLCharacterPlayer>(OwnerCharacter);
	if (FLPlayer)
	{
		AttackTargetLocation = FLPlayer->AttackTargetLocation;
	}
}

void UFLPlayerAnimInstance::SetAnimSet(FItemAnimSet* AnimSet)
{
	CurAnimSet = AnimSet;
}
