#include "GAS/FLGameplayAbility_Attack.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Characters/FLCharacterBase.h"
#include "Combat/FLCombatComponent.h"
#include "DrawDebugHelpers.h"
#include "GAS/FLAttributeSet.h"
#include "GameplayEffect.h"
#include "Perception/AISense_Damage.h"
#include "Weapons/FLWeaponDataAsset.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimCompositeBase.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"

UFLGameplayAbility_Attack::UFLGameplayAbility_Attack()
{
	InstancingPolicy =
		EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UFLGameplayAbility_Attack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData
)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo ,TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("GA_Attack failed: CommitAbility")
		);

		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ComboIndex = 0;
	bCanReceiveComboInput = false;
	HitActors.Reset();

	const FGameplayTag ComboInputTag =
		FGameplayTag::RequestGameplayTag(
			TEXT("Event.Attack.Input")
		);

	const FGameplayTag ComboOpenTag =
		FGameplayTag::RequestGameplayTag(
			TEXT("Event.Attack.Combo.Open")
		);

	const FGameplayTag ComboCloseTag =
		FGameplayTag::RequestGameplayTag(
			TEXT("Event.Attack.Combo.Close")
		);

	ComboInputTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this,
			ComboInputTag
		);

	if (ComboInputTask)
	{
		ComboInputTask->EventReceived.AddDynamic(
			this,
			&UFLGameplayAbility_Attack::OnComboInput
		);

		ComboInputTask->ReadyForActivation();
	}

	ComboOpenTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this,
			ComboOpenTag
		);

	if (ComboOpenTask)
	{
		ComboOpenTask->EventReceived.AddDynamic(
			this,
			&UFLGameplayAbility_Attack::OnComboWindowOpen
		);

		ComboOpenTask->ReadyForActivation();
	}

	ComboCloseTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this,
			ComboCloseTag
		);

	if (ComboCloseTask)
	{
		ComboCloseTask->EventReceived.AddDynamic(
			this,
			&UFLGameplayAbility_Attack::OnComboWindowClose
		);

		ComboCloseTask->ReadyForActivation();
	}

	/*
	* 한번만 초기화 하도록
	*/
	InitializePoseData();

	PlayComboMontage();
}

void UFLGameplayAbility_Attack::PlayComboMontage()
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData ||
		!WeaponData->ComboAttacks.IsValidIndex(ComboIndex))
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	const FFLWeaponAttackData& AttackData =
		WeaponData->ComboAttacks[ComboIndex];

	if (!AttackData.AttackMontage)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	HitActors.Reset();
	bCanReceiveComboInput = false;

	SetupTraceEventTask(AttackData.AttackTraceEventTag);

	// 이전 콤보 Task가 새 몽타주 중단을
	// 실제 피격 중단으로 처리하지 못하도록 연결을 해제한다.
	if (MontageTask)
	{
		UnbindMontageTaskDelegates();
		MontageTask->EndTask();
		MontageTask = nullptr;
	}

	MontageTask =
		UAbilityTask_PlayMontageAndWait::
		CreatePlayMontageAndWaitProxy(
			this,
			NAME_None,
			AttackData.AttackMontage,
			1.f
		);

	if (!MontageTask)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	MontageTask->OnBlendOut.AddDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageBlendOut
	);

	MontageTask->OnCompleted.AddDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageCompleted
	);

	MontageTask->OnInterrupted.AddDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageInterrupted
	);

	MontageTask->OnCancelled.AddDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageCancelled
	);

	MontageTask->ReadyForActivation();

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Play Combo Montage / Index: %d"),
		ComboIndex
	);
}

void UFLGameplayAbility_Attack::SetupTraceEventTask(
	const FGameplayTag& TraceEventTag
)
{
	if (TraceEventTask)
	{
		TraceEventTask->EndTask();
		TraceEventTask = nullptr;
	}

	if (!TraceEventTag.IsValid())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("AttackTraceEventTag is invalid")
		);
		return;
	}

	TraceEventTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
			this,
			TraceEventTag
		);

	if (!TraceEventTask)
	{
		return;
	}

	TraceEventTask->EventReceived.AddDynamic(
		this,
		&UFLGameplayAbility_Attack::AttackTrace_V3
	);

	TraceEventTask->ReadyForActivation();
}

void UFLGameplayAbility_Attack::UnbindMontageTaskDelegates()
{
	if (!MontageTask)
	{
		return;
	}

	MontageTask->OnCompleted.RemoveDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageCompleted
	);

	MontageTask->OnInterrupted.RemoveDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageInterrupted
	);

	MontageTask->OnCancelled.RemoveDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageCancelled
	);

	MontageTask->OnBlendOut.RemoveDynamic(
		this,
		&UFLGameplayAbility_Attack::OnAttackMontageBlendOut
	);
}

void UFLGameplayAbility_Attack::OnComboInput(
	FGameplayEventData Payload
)
{
	if (!bCanReceiveComboInput)
	{
		return;
	}

	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData)
	{
		return;
	}

	const int32 NextComboIndex = ComboIndex + 1;

	if (!WeaponData->ComboAttacks.IsValidIndex(NextComboIndex))
	{
		bCanReceiveComboInput = false;
		return;
	}

	// 플레이어만 입력 방향으로 콤보 방향을 보정한다.
	// AI는 AIController의 Focus 방향을 사용한다.
	if (Character->IsPlayerControlled())
	{
		ApplyAttackDirection(Character);
	}

	bCanReceiveComboInput = false;
	ComboIndex = NextComboIndex;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Combo changed: %d"),
		ComboIndex
	);

	PlayComboMontage();
}

void UFLGameplayAbility_Attack::OnComboWindowOpen(
	FGameplayEventData Payload
)
{
	bCanReceiveComboInput = true;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Combo Window Open / Index: %d"),
		ComboIndex
	);

	RequestNextComboForAI();
}

void UFLGameplayAbility_Attack::OnComboWindowClose(
	FGameplayEventData Payload
)
{
	bCanReceiveComboInput = false;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Combo Window Close / Index: %d"),
		ComboIndex
	);
}

void UFLGameplayAbility_Attack::RequestNextComboForAI()
{
	if (!bAutoContinueComboForAI)
	{
		return;
	}

	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character || Character->IsPlayerControlled())
	{
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData)
	{
		return;
	}

	const int32 NextComboIndex = ComboIndex + 1;

	if (!WeaponData->ComboAttacks.IsValidIndex(NextComboIndex))
	{
		return;
	}

	UAbilitySystemComponent* ASC =
		GetAbilitySystemComponentFromActorInfo();

	if (!ASC)
	{
		return;
	}

	const FGameplayTag ComboInputTag =
		FGameplayTag::RequestGameplayTag(
			TEXT("Event.Attack.Input")
		);

	if (!ComboInputTag.IsValid())
	{
		return;
	}

	FGameplayEventData EventData;
	EventData.EventTag = ComboInputTag;
	EventData.Instigator = Character;
	EventData.Target = Character;

	ASC->HandleGameplayEvent(
		ComboInputTag,
		&EventData
	);

	UE_LOG(
		LogTemp,
		Log,
		TEXT("AI Combo Input Sent / CurrentIndex: %d"),
		ComboIndex
	);
}

void UFLGameplayAbility_Attack::AttackTrace_V1(FGameplayEventData Payload)
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	if (!CombatComponent)
	{
		return;
	}

	float Radius = 0.f;

	UWorld* World = Character->GetWorld();

	if (!World)
	{
		return;
	}

	if (!CombatComponent->GetAttackTraceInfo(
		CurStart,
		CurEnd,
		Radius,
		ComboIndex
	))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("GA_Attack Trace failed")
		);
		return;
	}

	Radius = 5.0;

	TArray<FHitResult> HitResults;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Character);

	const bool bHit = World->SweepMultiByChannel(
		HitResults,
		CurStart,
		CurEnd,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(Radius),
		Params
	);

	/*DrawDebugSphere(
		World,
		Start,
		Radius,
		12,
		FColor::Green,
		false,
		1.f
	);

	DrawDebugSphere(
		World,
		End,
		Radius,
		12,
		FColor::Red,
		false,
		1.f
	);

	DrawDebugLine(
		World,
		Start,
		End,
		FColor::Yellow,
		false,
		1.f,
		0,
		2.f
	);*/

	const FVector Direction = CurEnd - CurStart;
	const float Distance = Direction.Length();

	const FVector Center = (CurStart + CurEnd) * 0.5f;

	const float HalfHeight = Distance * 0.5f + Radius;

	const FQuat Rotation = FRotationMatrix::MakeFromZ(
		Direction.GetSafeNormal()
	).ToQuat();

	DrawDebugCapsule(
		World,
		Center,
		HalfHeight,
		Radius,
		Rotation,
		FColor::Green,
		false,
		5.0f,
		0,
		1.5f
	);

	if (!bHit)
	{
		return;
	}

	for (const FHitResult& Hit : HitResults)
	{
		AActor* TargetActor = Hit.GetActor();

		if (!TargetActor ||
			TargetActor == Character ||
			HitActors.Contains(TargetActor))
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC =
			UAbilitySystemBlueprintLibrary::
			GetAbilitySystemComponent(TargetActor);

		if (!TargetASC)
		{
			continue;
		}

		HitActors.Add(TargetActor);

		UE_LOG(
			LogTemp,
			Log,
			TEXT("%s is Attacked / Combo: %d"),
			*TargetActor->GetName(),
			ComboIndex
		);

		ApplyDamageEffectToTarget(TargetActor);
	}
}

void UFLGameplayAbility_Attack::AttackTrace_V2(
	FGameplayEventData Payload
)
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	if (!CombatComponent)
	{
		return;
	}

	float Radius = 0.f;

	if (!CombatComponent->GetAttackTraceInfo(
		CurStart,
		CurEnd,
		Radius,
		ComboIndex
	))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("GA_Attack Trace failed")
		);
		return;
	}

	TArray<FHitResult> Hits;

	/*
	* Lerp(선형보간)을 통해서 프레임과 다음 프레임 사이의 빈 범위를 감지한다.
	*/

	Radius = 5;

	// 첫 번째 Trace
	if (!bHasPrevTrace)
	{
		PrevStart = CurStart;
		PrevEnd = CurEnd;
		bHasPrevTrace = true;

		GetWorld()->SweepMultiByChannel(
			Hits,
			CurStart,
			CurEnd,
			FQuat::Identity,
			ECC_Pawn,
			FCollisionShape::MakeSphere(Radius)
		);

		/*DrawDebugSphere(
			GetWorld(),
			Start,
			Radius,
			12,
			FColor::Green,
			false,
			30.f
		);

		DrawDebugSphere(
			GetWorld(),
			End,
			Radius,
			12,
			FColor::Green,
			false,
			30.f
		);

		DrawDebugLine(
			GetWorld(),
			Start,
			End,
			FColor::Green,
			false,
			30.f,
			0,
			1.f
		);*/

		return;
	}

	const float StartDistance =
		FVector::Distance(PrevStart, CurStart);

	const float EndDistance =
		FVector::Distance(PrevEnd, CurEnd);

	const float MaxDistance =
		FMath::Max(StartDistance, EndDistance);

	constexpr float StepDistance = 10.f;

	const int32 SubSteps =
		FMath::Clamp(
			FMath::CeilToInt(MaxDistance / StepDistance),
			1,
			10
		);


	for (int32 i = 1; i < SubSteps; ++i)
	{
		const float Alpha =
			static_cast<float>(i) / SubSteps;

		FVector Start1 = FMath::Lerp(PrevStart, CurStart, Alpha);

		FVector End1 = FMath::Lerp(PrevEnd, CurEnd, Alpha);

		GetWorld()->SweepMultiByChannel(
			Hits,
			Start1,
			End1,
			FQuat::Identity,
			ECC_Pawn,
			FCollisionShape::MakeSphere(Radius)
		);

		/*DrawDebugSphere(
			GetWorld(),
			Start1,
			Radius,
			12,
			FColor::Red,
			false,
			30.f
		);

		DrawDebugSphere(
			GetWorld(),
			End1,
			Radius,
			12,
			FColor::Red,
			false,
			30.f
		);

		DrawDebugLine(
			GetWorld(),
			Start1,
			End1,
			FColor::Red,
			false,
			30.f,
			0,
			1.f
		);*/
	}

	GetWorld()->SweepMultiByChannel(
		Hits,
		CurStart,
		CurEnd,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(Radius)
	);

	/*DrawDebugSphere(
		GetWorld(),
		Start,
		Radius,
		12,
		FColor::Green,
		false,
		30.f
	);

	DrawDebugSphere(
		GetWorld(),
		End,
		Radius,
		12,
		FColor::Green,
		false,
		30.f
	);

	DrawDebugLine(
		GetWorld(),
		Start,
		End,
		FColor::Green,
		false,
		30.f,
		0,
		1.f
	);*/

	// 마지막에 저장
	PrevStart = CurStart;
	PrevEnd = CurEnd;
}

void UFLGameplayAbility_Attack::AttackTrace_V3(FGameplayEventData Payload)
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData ||
		!WeaponData->ComboAttacks.IsValidIndex(ComboIndex))
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	const FFLWeaponAttackData& AttackData =
		WeaponData->ComboAttacks[ComboIndex];

	if (!AttackData.AttackMontage)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return;
	}

	UAnimInstance* AnimInstance =
		Character->GetMesh()->GetAnimInstance();

	if (!AnimInstance || !AttackData.AttackMontage)
	{
		return;
	}

	if (!AnimInstance->Montage_IsPlaying(AttackData.AttackMontage))
	{
		return;
	}

	/*
	* 현재 몽타주 실행 시간을 받아온다.
	*/
	const float CurrentMontageTime =
		AnimInstance->Montage_GetPosition(AttackData.AttackMontage);

	TArray<FHitResult> Hits;
	TraceVector traceVector{};

	/*
	* 첫 호출
	* 첫 트레이스 호출에는 LastSampleTime이 없으므로, 예외 처리를 한다.
	*/
	if (!bHasLastSampleTime)
	{
		LastSampleTime = CurrentMontageTime;

		if (!EvaluateAttackPose(LastSampleTime, traceVector))
		{

			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Trace Failed!")
			);

			return;
		}



		bHasLastSampleTime = true;
		return;
	}

	// 몽타주가 이전 시간보다 뒤로 이동했다면
	// 섹션 점프 또는 재시작 가능성이 있으므로 초기화
	if (CurrentMontageTime < LastSampleTime)
	{
		LastSampleTime = CurrentMontageTime;
		return;
	}

	// 0.01초 간격으로 시간 샘플링
	while (LastSampleTime + SampleInterval <= CurrentMontageTime)
	{
		const float SampleTime =
			LastSampleTime + SampleInterval;

		LastSampleTime = SampleTime;

		if(!EvaluateAttackPose(SampleTime, traceVector)) 
		{

			UE_LOG(
				LogTemp,
				Warning,
				TEXT("Trace Failed!")
			);

			return;
		}

		CurStart = traceVector.Start;
		CurEnd = traceVector.End;

		if (!bHasPrevTrace)
		{
			GetWorld()->SweepMultiByChannel(
				Hits,
				CurStart,
				CurEnd,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			DrawDebugLine(
				GetWorld(),
				CurStart,
				CurEnd,
				FColor::Green,
				false,
				30.f,
				0,
				1.f
			);

			bHasPrevTrace = true;
		} 
		else 
		{
			GetWorld()->SweepMultiByChannel(
				Hits,
				CurStart,
				CurEnd,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			GetWorld()->SweepMultiByChannel(
				Hits,
				CurStart,
				PrevStart,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			GetWorld()->SweepMultiByChannel(
				Hits,
				CurEnd,
				PrevEnd,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			GetWorld()->SweepMultiByChannel(
				Hits,
				CurStart,
				PrevEnd,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			GetWorld()->SweepMultiByChannel(
				Hits,
				PrevStart,
				CurEnd,
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(0.1)
			);

			DrawDebugLine(
				GetWorld(),
				CurStart,
				CurEnd,
				FColor::Green,
				false,
				30.f,
				0,
				1.f
			);

			DrawDebugLine(
				GetWorld(),
				CurStart,
				PrevStart,
				FColor::Green,
				false,
				30.f,
				0,
				1.f
			);

			DrawDebugLine(
				GetWorld(),
				CurEnd,
				PrevEnd,
				FColor::Green,
				false,
				30.f,
				0,
				1.f
			);

			DrawDebugLine(
				GetWorld(),
				CurStart,
				PrevEnd,
				FColor::Blue,
				false,
				30.f,
				0,
				1.f
			);

			DrawDebugLine(
				GetWorld(),
				PrevStart,
				CurEnd,
				FColor::Red,
				false,
				30.f,
				0,
				1.f
			);
		}

		PrevStart = CurStart;
		PrevEnd = CurEnd;

		for (const FHitResult& Hit : Hits)
		{
			AActor* TargetActor = Hit.GetActor();

			if (!TargetActor ||
				TargetActor == Character ||
				HitActors.Contains(TargetActor))
			{
				continue;
			}

			UAbilitySystemComponent* TargetASC =
				UAbilitySystemBlueprintLibrary::
				GetAbilitySystemComponent(TargetActor);

			if (!TargetASC)
			{
				continue;
			}

			HitActors.Add(TargetActor);

			UE_LOG(
				LogTemp,
				Log,
				TEXT("%s is Attacked / Combo: %d"),
				*TargetActor->GetName(),
				ComboIndex
			);

			ApplyDamageEffectToTarget(TargetActor);
		}
	}
}

bool UFLGameplayAbility_Attack::EvaluateAttackPose(float SampleTime, TraceVector& InTraceVector)
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);

		return false;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData ||
		!WeaponData->ComboAttacks.IsValidIndex(ComboIndex))
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return false;
	}

	const FFLWeaponAttackData& AttackData =
		WeaponData->ComboAttacks[ComboIndex];

	if (!AttackData.AttackMontage)
	{
		EndAbility(
			CurrentSpecHandle,
			CurrentActorInfo,
			CurrentActivationInfo,
			true,
			true
		);
		return false;
	}

	if (!AttackData.AttackMontage)
	{
		return false;
	}

	// 우선 첫 번째 슬롯 트랙을 사용하는 몽타주라고 가정
	if (AttackData.AttackMontage->SlotAnimTracks.IsEmpty())
	{
		return false;
	}

	/*
	* Slot을 0이라고 가정
	*/
	const FSlotAnimationTrack& SlotTrack =
		AttackData.AttackMontage->SlotAnimTracks[0];

	/*
	* 현재 재생시간의 segment를 가져온다.
	* Sampletime은 몽타주 트랙 기준 시간이다. 
	* 즉, 이 몽타주 트랙 시간이 포함된 Segment를 가져오는것.
	*/
	const FAnimSegment* Segment =
		SlotTrack.AnimTrack.GetSegmentAtTime(SampleTime);

	if (!Segment)
	{
		return false;
	}

	/*
	* 몽타주 시간을 실제 애님 시퀀스의 내부 시간으로 변환한다.
	*/
	const float SequenceTime =
		Segment->ConvertTrackPosToAnimPos(SampleTime);

	// 세그먼트가 참조하는 애니메이션
	UAnimSequence* Sequence =
		Cast<UAnimSequence>(Segment->GetAnimReference().Get());

	if (!Sequence)
	{
		return false;
	}

	// 애니메이션 커브 데이터를 저장할 공간
	FBlendedCurve Curve;
	Curve.InitFrom(*BoneContainer);

	// 애니메이션 속성 데이터를 저장할 공간
	UE::Anim::FStackAttributeContainer Attributes;

	//Pose = MakeUnique<FCompactPose>();
	FCompactPose Pose;

	// Pose가 어떤 본 목록과 인덱스 체계를 사용할지 지정
	// FCompactPose는 BoneContainer를 참조해서 자신이 저장할 본들을 알게 된다.
	Pose.SetBoneContainer(BoneContainer.Get());

	//포즈를 스켈레탈 메시의 Reference Pose로 초기화
	Pose.ResetToRefPose();

	// 포즈, 커브, 속성을 하나로 묶음
	FAnimationPoseData PoseData(Pose, Curve, Attributes);

	// 평가할 애니메이션 시간 지정
	/*
	* 현재 캐릭터 위치: 루트 모션으로 이미 앞으로 이동함
	* 샘플 포즈: 루트 본의 전진 이동이 남아 있음

	* 둘을 결합
	* → 이동량이 추가로 반영되어 칼보다 앞으로 표시됨
	* 
	* true로 평가하면 루트 본을 설정된 Root Lock 기준으로 고정한 포즈를 얻고, 여기에 현재 메시의 월드 Transform을 곱해서 위치를 구한다.
	*/
	FAnimExtractContext ExtractContext(SequenceTime,true);

	// 실제 애니메이션 포즈 계산
	Sequence->GetAnimationPose(PoseData, ExtractContext);

	/*
	* CompactPose 인덱스로 변환
	*/
	const FCompactPoseBoneIndex CompactHandIndex =
		BoneContainer->MakeCompactPoseIndex(
			FMeshPoseBoneIndex(HandBoneIndex)
		);

	if (CompactHandIndex == INDEX_NONE)
	{
		return false;
	}

	const FTransform HandLocalTransform =
		(Pose)[CompactHandIndex];

	/*
	* FCompactPose: 각 본의 부모 기준 Local Transform을 저장
	* FCSPose<FCompactPose>: 부모 본들의 Transform을 반영한 Component Space Transform을 제공
	*/
	// 로컬 포즈를 바탕으로 부모 본 변환까지 반영한다.
	FCSPose<FCompactPose> ComponentPose;
	ComponentPose.InitPose(Pose);

	/*
	* 본의 부모 관계들을 다 계산해서 컴포넌트 위치로 계산을 하주는 함수
	*/
	const FTransform HandComponentTransform =
		ComponentPose.GetComponentSpaceTransform(CompactHandIndex);

	// 메시 기준 위치를 현재 월드 위치로 변환한다.
	const FTransform HandWorldTransform =
		HandComponentTransform *
		Character->GetMesh()->GetComponentTransform();

	/*
	* 이제 무기를 장착한 소켓의 위치를 받아오기
	*/
	USkeletalMeshComponent* MeshComp = Character->GetMesh();

	const USkeletalMeshSocket* WeaponSocket =
		MeshComp->GetSocketByName(TEXT("Attach_Weapon"));

	if (!WeaponSocket)
	{
		return false;
	}

	const FTransform WeaponSocketLocal(
		WeaponSocket->RelativeRotation,
		WeaponSocket->RelativeLocation,
		WeaponSocket->RelativeScale
	);

	/*
	* 월드 무기 장착 소켓 위치
	*/
	const FTransform WeaponSocketWorld =
		WeaponSocketLocal * HandWorldTransform;

	UStaticMeshComponent* WeaponMeshComponent = Character->WeaponMeshComponent;

	const FTransform WeaponRelativeTransform =
		WeaponMeshComponent->GetRelativeTransform();

	const FTransform WeaponWorldTransform =
		WeaponRelativeTransform * WeaponSocketWorld;

	UStaticMesh* WeaponMesh = WeaponData->WeaponMesh.Get();

	if (!WeaponMesh)
	{
		return false;
	}

	const UStaticMeshSocket* StartSocket =
		WeaponMesh->FindSocket(TEXT("TraceStart"));

	const UStaticMeshSocket* EndSocket =
		WeaponMesh->FindSocket(TEXT("TraceEnd"));

	if (!StartSocket || !EndSocket)
	{
		return false;
	}

	const FTransform StartSocketLocal(
		StartSocket->RelativeRotation,
		StartSocket->RelativeLocation,
		StartSocket->RelativeScale
	);

	const FTransform EndSocketLocal(
		EndSocket->RelativeRotation,
		EndSocket->RelativeLocation,
		EndSocket->RelativeScale
	);

	const FTransform StartSocketWorld =
		StartSocketLocal * WeaponWorldTransform;

	const FTransform EndSocketWorld =
		EndSocketLocal * WeaponWorldTransform;

	const FVector TraceStart = StartSocketWorld.GetLocation();
	const FVector TraceEnd = EndSocketWorld.GetLocation();

	UE_LOG(
		LogTemp,
		Log,
		TEXT("DRAW Frame=%llu Time=%.4f Start=%s End=%s"),
		static_cast<unsigned long long>(GFrameCounter),
		SampleTime,
		*TraceStart.ToString(),
		*TraceEnd.ToString()
	);

	InTraceVector = {TraceStart,TraceEnd};

	return true;
}

void UFLGameplayAbility_Attack::InitializePoseData()
{
	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	/*
	* Character->GetMesh()가 반환하는 것은 USkeletalMesh가 아니라 USkeletalMeshComponent*
	*/
	USkeletalMeshComponent* MeshComp = Character->GetMesh();

	if (!MeshComp)
	{
		return;
	}

	/*
	* 실제 매시 에셋을 가져온다.
	*/
	USkeletalMesh* SkeletalMesh = MeshComp->GetSkeletalMeshAsset();

	if (!SkeletalMesh)
	{
		return;
	}

	/*
	* FReferenceSkeleton은 스켈레탈 메시의 기준 본 구조(Reference Skeleton) 를 관리하는 자료구조
	* 본의 이름 (root, pelvis, hand_r 등)
	* 각 본의 인덱스
	* 부모 본의 인덱스
	* 각 본의 기준 자세(Reference Pose) Transform
	* 등을 가지고 있다.
	*
	* 여기서 Reference Pose는 애니메이션이 적용되지 않은 기준 본 자세를 의미한다.
	*/
	const FReferenceSkeleton& RefSkeleton =
		SkeletalMesh->GetRefSkeleton();

	HandBoneIndex =
		RefSkeleton.FindBoneIndex(TEXT("hand_r"));

	if (HandBoneIndex == INDEX_NONE)
	{
		return;
	}

	TArray<FBoneIndexType> RequiredBones;

	const int32 NumBones = RefSkeleton.GetNum();

	for (int32 BoneIndex = 0; BoneIndex < NumBones; ++BoneIndex)
	{
		RequiredBones.Add(BoneIndex);
	}

	BoneContainer = MakeUnique<FBoneContainer>(
		RequiredBones,
		FCurveEvaluationOption(false),
		*SkeletalMesh
	);

	/*
	Pose = MakeUnique<FCompactPose>();

	// Pose가 어떤 본 목록과 인덱스 체계를 사용할지 지정
	// FCompactPose는 BoneContainer를 참조해서 자신이 저장할 본들을 알게 된다.
	
	Pose->SetBoneContainer(BoneContainer.Get());
	
	//포즈를 스켈레탈 메시의 Reference Pose로 초기화
	
	Pose->ResetToRefPose();
	*/
}

void UFLGameplayAbility_Attack::SweepAndDraw(
	FVector InStart, 
	FVector InEnd, 
	TArray<FHitResult>& HitArray, 
	bool shouldDraw)
{
	GetWorld()->SweepMultiByChannel(
		HitArray,
		InStart,
		InEnd,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(0.1)
	);

	GetWorld()->SweepMultiByChannel(
		HitArray,
		CurStart,
		PrevStart,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(0.1)
	);

	GetWorld()->SweepMultiByChannel(
		HitArray,
		CurEnd,
		PrevEnd,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(0.1)
	);
}

void UFLGameplayAbility_Attack::ApplyDamageEffectToTarget(
	AActor* TargetActor
)
{
	if (!TargetActor)
	{
		return;
	}

	UAbilitySystemComponent* SourceASC =
		GetAbilitySystemComponentFromActorInfo();

	UAbilitySystemComponent* TargetASC =
		UAbilitySystemBlueprintLibrary::
		GetAbilitySystemComponent(TargetActor);

	if (!SourceASC || !TargetASC)
	{
		return;
	}

	AFLCharacterBase* Character =
		Cast<AFLCharacterBase>(GetAvatarActorFromActorInfo());

	if (!Character)
	{
		return;
	}

	UFLCombatComponent* CombatComponent =
		Character->GetCombatComponent();

	UFLWeaponDataAsset* WeaponData =
		CombatComponent
		? CombatComponent->GetCurrentWeaponData()
		: nullptr;

	if (!WeaponData ||
		!WeaponData->ComboAttacks.IsValidIndex(ComboIndex))
	{
		return;
	}

	const FFLWeaponAttackData& AttackData =
		WeaponData->ComboAttacks[ComboIndex];

	const FGameplayTag InvincibleTag =
		FGameplayTag::RequestGameplayTag(
			TEXT("State.Invincible"),
			false
		);

	if (InvincibleTag.IsValid() &&
		TargetASC->HasMatchingGameplayTag(InvincibleTag))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Target is invincible")
		);
		return;
	}

	FGameplayEffectContextHandle ContextHandle =
		SourceASC->MakeEffectContext();

	ContextHandle.AddSourceObject(this);
	ContextHandle.AddInstigator(Character, Character);

	for (const TSubclassOf<UGameplayEffect>& EffectClass :
		AttackData.TargetEffects)
	{
		if (!EffectClass)
		{
			continue;
		}

		FGameplayEffectSpecHandle SpecHandle =
			SourceASC->MakeOutgoingSpec(
				EffectClass,
				GetAbilityLevel(),
				ContextHandle
			);

		if (!SpecHandle.IsValid())
		{
			continue;
		}

		SourceASC->ApplyGameplayEffectSpecToTarget(
			*SpecHandle.Data.Get(),
			TargetASC
		);
	}

	const UFLAttributeSet* TargetAttributeSet =
		TargetASC->GetSet<UFLAttributeSet>();

	if (TargetAttributeSet)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("Target: %s / Health: %.1f / MaxHealth: %.1f"),
			*TargetActor->GetName(),
			TargetAttributeSet->GetHealth(),
			TargetAttributeSet->GetMaxHealth()
		);
	}

	if (AttackData.HitReactEventTag.IsValid())
	{
		FGameplayEventData EventData;
		EventData.EventTag = AttackData.HitReactEventTag;
		EventData.Instigator = Character;
		EventData.Target = TargetActor;

		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			TargetActor,
			AttackData.HitReactEventTag,
			EventData
		);
	}

	ReportDamageToPerception(TargetActor, 1.f);
}

void UFLGameplayAbility_Attack::ApplyAttackDirection(
	AFLCharacterBase* InCharacter
)
{
	if (!InCharacter)
	{
		return;
	}

	FVector Direction =
		InCharacter->GetLastMoveInputWorldDirection();

	Direction.Z = 0.f;

	if (Direction.IsNearlyZero())
	{
		return;
	}

	Direction.Normalize();

	const FRotator TargetRotation = Direction.Rotation();

	InCharacter->SetActorRotation(
		FRotator(0.f, TargetRotation.Yaw, 0.f)
	);
}

void UFLGameplayAbility_Attack::OnAttackMontageCompleted()
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Attack Montage Completed")
	);

	EndAbility(
		CurrentSpecHandle,
		CurrentActorInfo,
		CurrentActivationInfo,
		false,
		false
	);

	bHasPrevTrace = false;
}

void UFLGameplayAbility_Attack::OnAttackMontageInterrupted()
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Attack Montage Interrupted")
	);

	EndAbility(
		CurrentSpecHandle,
		CurrentActorInfo,
		CurrentActivationInfo,
		true,
		true
	);

	bHasPrevTrace = false;
}

void UFLGameplayAbility_Attack::OnAttackMontageCancelled()
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Attack Montage Cancelled")
	);

	EndAbility(
		CurrentSpecHandle,
		CurrentActorInfo,
		CurrentActivationInfo,
		true,
		true
	);

	bHasPrevTrace = false;
}

void UFLGameplayAbility_Attack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled
)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[%s] GA_Attack Ended / Cancelled: %s"),
		*GetNameSafe(GetAvatarActorFromActorInfo()),
		bWasCancelled ? TEXT("true") : TEXT("false")
	);

	HitActors.Reset();
	ComboIndex = 0;
	bCanReceiveComboInput = false;

	Super::EndAbility(
		Handle,
		ActorInfo,
		ActivationInfo,
		bReplicateEndAbility,
		bWasCancelled
	);

	MontageTask = nullptr;
	TraceEventTask = nullptr;
	ComboInputTask = nullptr;
	ComboOpenTask = nullptr;
	ComboCloseTask = nullptr;
}

void UFLGameplayAbility_Attack::ReportDamageToPerception(
	AActor* TargetActor,
	float DamageAmount
)
{
	if (!TargetActor || DamageAmount <= 0.f)
	{
		return;
	}

	AActor* InstigatorActor =
		GetAvatarActorFromActorInfo();

	if (!InstigatorActor)
	{
		return;
	}

	UWorld* World = TargetActor->GetWorld();

	if (!World)
	{
		return;
	}

	UAISense_Damage::ReportDamageEvent(
		World,
		TargetActor,
		InstigatorActor,
		DamageAmount,
		InstigatorActor->GetActorLocation(),
		TargetActor->GetActorLocation()
	);
}

void UFLGameplayAbility_Attack::OnAttackMontageBlendOut()
{
	if (!IsActive())
	{
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[%s] Attack Montage BlendOut"),
		*GetNameSafe(GetAvatarActorFromActorInfo())
	);

	EndAbility(
		CurrentSpecHandle,
		CurrentActorInfo,
		CurrentActivationInfo,
		false,
		false
	);

	bHasPrevTrace = false;
}