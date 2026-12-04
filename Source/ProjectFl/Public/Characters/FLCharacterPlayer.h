// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/FLCharacterBase.h"
#include "InputActionValue.h"
#include "GameplayTagContainer.h"
#include "FLCharacterPlayer.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class UFLInputConfigDataAsset;
class UMotionWarpingComponent;

class USphereComponent;

UCLASS()
class PROJECTFL_API AFLCharacterPlayer : public AFLCharacterBase
{
	GENERATED_BODY()
	
public:
	AFLCharacterPlayer();
	
private:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<USpringArmComponent> SpringArmComponent;

public:
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext>  IMC;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

protected:
	void Look(const FInputActionValue& Value);

	void Move(const FInputActionValue& Value);

// GAS
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UFLInputConfigDataAsset> InputConfig;

	void AbilityInputPressed(FGameplayTag InputTag);

	virtual void PossessedBy(AController* NewController) override;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	void ToggleInventory();

public:
	virtual void Die() override;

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

	/*
	* 현재 상호작용하고 있는 Actor가 있을 경우 E를 눌려서 상호작용을 한다.
	*/
	UPROPERTY(EditAnywhere, Category = "Interact")
	TObjectPtr<UInputAction> InteracterAction;

	void Interact();
};
