// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "FLGameplayAbility_Attack.generated.h"

class AFLCharacterBase;
class UAbilityTask_PlayMontageAndWait;
class UAbilityTask_WaitGameplayEvent;

struct TraceVector{
	FVector Start;
	FVector End;
};

UCLASS()
class PROJECTFL_API UFLGameplayAbility_Attack : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UFLGameplayAbility_Attack();

	virtual void ActivateAbility(
		FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

	virtual void EndAbility(
		FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;

	void ApplyDamageEffectToTarget(AActor* TargetActor);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	bool bAutoContinueComboForAI = true;

private:
	UPROPERTY()
	TSet<TObjectPtr<AActor>> HitActors;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> TraceEventTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ComboInputTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ComboOpenTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ComboCloseTask;

	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> MontageTask;

	int32 ComboIndex = 0;
	bool bCanReceiveComboInput = false;

private:
	void PlayComboMontage();
	void SetupTraceEventTask(const FGameplayTag& TraceEventTag);
	void UnbindMontageTaskDelegates();
	void RequestNextComboForAI();
	void ApplyAttackDirection(AFLCharacterBase* InCharacter);

	void ReportDamageToPerception(
		AActor* TargetActor,
		float DamageAmount
	);

	UFUNCTION()
	void OnComboInput(FGameplayEventData Payload);

	UFUNCTION()
	void OnComboWindowOpen(FGameplayEventData Payload);

	UFUNCTION()
	void OnComboWindowClose(FGameplayEventData Payload);

	UFUNCTION()
	void OnAttackMontageCompleted();

	UFUNCTION()
	void OnAttackMontageInterrupted();

	UFUNCTION()
	void OnAttackMontageCancelled();

	UFUNCTION()
	void OnAttackMontageBlendOut();

private:
	FVector PrevStart;
	FVector PrevEnd;

	FVector CurStart;
	FVector CurEnd;

	/*
	* 처음 Trace 함수
	* 애니메이션 몽타주에서 AnimNotifyState로 Trace 명령을 보내는 방식
	* 
	* 문제점
	* 프레임 사이의 공격 판정이 누락되어 일부 공격이 적에게 적중하지 않는 문제가 발생한다.
	*/
	UFUNCTION()
	void AttackTrace_V1(FGameplayEventData Payload);

	/*
	* Lerp Trace 함수
	* 처음 Trace 함수 방식에서 프레임과 프레임 사이 범위를 보간하여 사이 감지 영역을 보강한 방식
	* 
	* 문제점
	* 프레임에 따라서 공격의 범위가 달라짐, 선형 보간을 사용함으로 공격이 부채꼴이 아닌, 각이 진 형태로 나타남
	*/
	UFUNCTION()
	void AttackTrace_V2(FGameplayEventData Payload);

	bool bHasPrevTrace = false;

	UFUNCTION()
	void AttackTrace_V3(FGameplayEventData Payload);

	float LastSampleTime = 0.f;

	/*
	* 처음 호출을 감지 판정
	* 처음 호출 시에는 LastSampleTime이 없기 때문에 예외처리를 위한 변수
	*/
	bool bHasLastSampleTime = false;

	/*
	* 일정한 간격으로 시간을 샘플링하기 위한 간격 변수
	*/
	float SampleInterval = 0.005f;

	bool EvaluateAttackPose(float SampleTime, TraceVector& InTraceVector);

	void InitializePoseData();

	/*
	* 왜 TUniquePtr을 사용했는지 정리
	*/

	/*
	* Bone Container은 평가할 본 목록
	* 부모본 관계
	* Skeleton Bone Index <-> CompactPose Bone Index 매핑
	* 를 한다.
	* 서로 다른 본 인덱스 체계를 연결하는 역활을 한다.
	*/
	TUniquePtr<FBoneContainer> BoneContainer;

	/*
	* CompactPose 초기화 단계
	
	TUniquePtr<FCompactPose> Pose;
	*/
	bool bPoseInitialized = false;

	int32 HandBoneIndex;

private:
	/*
	* InStart	: Sweep 시작 범위
	* InEnd		: Sweep 끝 범위
	* HitArray	: Hit한 객체를 넣을 리스트
	* shouldDraw: 범위를 그릴지 정하는 bool 변수 
	*/
	void SweepAndDraw(
		FVector InStart,
		FVector InEnd,
		TArray<FHitResult>& HitArray,
		bool shouldDraw
	);
};