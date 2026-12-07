// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/FLCharacterBase.h"
#include "AbilitySystemInterface.h"
#include "FLCharacterMonster.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
class UFLAbilitySetPrimaryDataAsset;
class UFLAttributeSet;

class UWidgetComponent;

UCLASS()
class PROJECTFL_API AFLCharacterMonster : public AFLCharacterBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AFLCharacterMonster();

protected:
	virtual void BeginPlay() override;

	// GameAbilitySystem
public:
	virtual UAbilitySystemComponent*
		GetAbilitySystemComponent() const override;

private:
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> ASC;

	UPROPERTY()
	TObjectPtr<UFLAttributeSet> FLAttributeSet;

	UPROPERTY(EditAnywhere, Category = "GAS|Abilities")
	TObjectPtr<UFLAbilitySetPrimaryDataAsset> AbilitySet;

	// ±âº» Effects
	UPROPERTY(EditDefaultsOnly, Category = "GAS|Effects")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> HealthBarWidgetComponent;

public:
	//virtual void Die() override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
	float DestroyDelayAfterDeath = 5.f;

public:
	void ShowHealthBar();
	void HideHealthBar();

protected:
	UPROPERTY(
		EditDefaultsOnly,
		BlueprintReadOnly,
		Category = "Attributes"
	)
	float InitialHealth = 30.f;
};