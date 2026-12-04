// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "FLPlayerState.generated.h"

class UFLInventoryComponent;
class UFLWeaponDataAsset;

UCLASS()
class PROJECTFL_API AFLPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AFLPlayerState();

	UFLInventoryComponent* GetInventoryComponent() const;

private:
	UPROPERTY(meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFLInventoryComponent> InventoryComponent;
};