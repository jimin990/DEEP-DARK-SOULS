// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "FLPlayerState.generated.h"

/*
* 현재 착용 중인 무기가 변경되었다는 것을 알리는 Delegate
*/
DECLARE_MULTICAST_DELEGATE_OneParam(
	FOnChangedCurWeapon,
	UObject*
);

class UAbilitySystemComponent;
class UFLAttributeSet;
class UFLAbilitySetPrimaryDataAsset;
class UGameplayEffect;
class UFLWeaponDataAsset;
class UFLInventoryComponent;

UCLASS()
class PROJECTFL_API AFLPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AFLPlayerState();

	virtual void BeginPlay() override;


// ===== GameAbilitySystem =====
public:
	virtual UAbilitySystemComponent*
		GetAbilitySystemComponent() const override;

	/*
	* OwnerActor와 AvartarActor를 지정하는 함수
	*/
	void InitAbilityActor(AActor* AvartarActor);

	// 기본 Ability를 부여하는 함수
	void GiveDefaultAbilities();

	// 기본 Effect를 부여하는 함수
	void ApplyStartupEffects();

private:
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> ASC;

	UPROPERTY()
	TObjectPtr<UFLAttributeSet> FLAttributeSet;

	UPROPERTY(EditAnywhere, Category = "GAS|Abilities")
	TObjectPtr<UFLAbilitySetPrimaryDataAsset> AbilitySet;

	// 기본 Effects
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Effects")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;


// ===== 현재 캐릭터 정보 =====
private:
	/*
	* 현재 Character가 착용 중인 Weapon Data
	*/
	UPROPERTY()
	TObjectPtr<UFLWeaponDataAsset> CurEquippedWeapon = nullptr;

public:
	/*
	* 착용한 Weapon이 바뀌면 신호를 보냄
	*/
	FOnChangedCurWeapon OnChangedCurWeapon;
	
	/*
	* 아이템 착용 함수
	* 현재 착용하고 있는 아이템을 반환하고,
	* 새로운 아이템으로 교체 착용한다.
	*/
	UFLWeaponDataAsset* EquipItem(UFLWeaponDataAsset* EquipItem);

	
// ===== Inventory =====
private:
	UPROPERTY(meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFLInventoryComponent> InventoryComponent;

public:
	UFLInventoryComponent* GetInventoryComponent() const;
};