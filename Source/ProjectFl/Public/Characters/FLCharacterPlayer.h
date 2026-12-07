// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/FLCharacterBase.h"
#include "InputActionValue.h"
#include "GameplayTagContainer.h"
#include "FLCharacterPlayer.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UAnimMontage;
class USphereComponent;

UCLASS()
class PROJECTFL_API AFLCharacterPlayer : public AFLCharacterBase
{
	GENERATED_BODY()
	
public:
	AFLCharacterPlayer();
	
protected:
	/*
	* PlayerState가 소유한 ASC의 AvartarActor로 연결을 한다.
	*/
	virtual void PossessedBy(AController* NewController) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<USpringArmComponent> SpringArmComponent;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	void Look(const FInputActionValue& Value);

	void Move(const FInputActionValue& Value);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
	float RespawnDelay = 3.f;

public:
	void UpdateAttackTarget();

	FVector AttackTargetLocation;

private:
	/*
	* Interactable을 상속받은 액터를 감지
	*/
	UPROPERTY(EditAnywhere)
	TObjectPtr<USphereComponent> OverlapComponent;

	/*
	* 가장 마지막으로 Overlap된 Actor하나만 상호작용을 하도록 한다.
	* 만약 overlap이 끝나면 nullptr로 변경한다.
	*/
	UPROPERTY()
	TWeakObjectPtr<AActor> CurrentOverlapActor;

	UFUNCTION()
	void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnOverlapEnd(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);

	/*
	* Controller에 Interactable 객체에서 받은 Interact 메시지를 표시 요청
	* 나중에는 메시지들을 저장하는 파일로 분리, 임시로 각 객체가 가지고 있도록 함
	*/
	void RequestViewInteractMessage(FText InteractMessege);

	void RequestHideInteractMessage();

	void Interact();
};
