// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/FLPlayerState.h"
#include "AbilitySystemComponent.h"
#include "Items/FLInventoryComponent.h"
#include "Items/FLWeaponDataAsset.h"
#include "GAS/FLAttributeSet.h"
#include "GameplayEffect.h"
#include "Abilities/GameplayAbility.h"
#include "Combat/FLAbilitySetPrimaryDataAsset.h"

AFLPlayerState::AFLPlayerState()
{
	ASC = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));

	InventoryComponent = CreateDefaultSubobject<UFLInventoryComponent>(TEXT("InventoryComponent"));

	FLAttributeSet = CreateDefaultSubobject<UFLAttributeSet>(TEXT("AttributeSet"));
}

void AFLPlayerState::BeginPlay()
{
	Super::BeginPlay();

	// 어빌리티 부여
	GiveDefaultAbilities();

	// 이펙트 부여
	ApplyStartupEffects();
}

UAbilitySystemComponent* AFLPlayerState::GetAbilitySystemComponent() const
{
	return ASC;
}

void AFLPlayerState::InitAbilityActor(AActor* AvartarActor)
{
	ASC->InitAbilityActorInfo(this, AvartarActor);
}

void AFLPlayerState::GiveDefaultAbilities()
{
	if (!ASC || !AbilitySet)
	{
		UE_LOG(LogTemp, Warning, TEXT("Plz Insert defualt abilitySet in PlayerState"));

		return;
	}

	for (const FFLAbilitySetItem& AbilityItem : AbilitySet->Abilities)
	{
		if (!AbilityItem.AbilityClass)
		{
			continue;
		}

		FGameplayAbilitySpec AbilitySpec(
			AbilityItem.AbilityClass,
			AbilityItem.AbilityLevel
		);

		if (AbilityItem.ActivationTag.IsValid())
		{
			AbilitySpec.DynamicAbilityTags.AddTag(AbilityItem.ActivationTag);
		}

		ASC->GiveAbility(AbilitySpec);
	}
}

void AFLPlayerState::ApplyStartupEffects()
{
	if (!ASC)
	{
		return;
	}

	for (TSubclassOf<UGameplayEffect> EffectClass : StartupEffects)
	{
		if (!EffectClass)
		{
			continue;
		}

		FGameplayEffectContextHandle Context =
			ASC->MakeEffectContext();

		Context.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle =
			ASC->MakeOutgoingSpec(
				EffectClass,
				1.f,
				Context
			);

		if (SpecHandle.IsValid())
		{
			ASC->ApplyGameplayEffectSpecToSelf(
				*SpecHandle.Data.Get()
			);
		}
	}
}

UFLWeaponDataAsset* AFLPlayerState::EquipItem(UFLWeaponDataAsset* EquipItem)
{
	UFLWeaponDataAsset* PreEquippedItem = CurEquippedWeapon;

	CurEquippedWeapon = EquipItem;

	// 착용한 아이템의 변경을 알림
	OnChangedCurWeapon.Broadcast(CurEquippedWeapon.Get());

	return PreEquippedItem;
}

UFLInventoryComponent* AFLPlayerState::GetInventoryComponent() const
{
	return InventoryComponent;
}