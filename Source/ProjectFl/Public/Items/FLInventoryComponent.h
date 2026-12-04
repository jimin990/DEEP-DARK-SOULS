// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FLInventoryComponent.generated.h"

class UFLWeaponDataAsset;
class AFLCharacterPlayer;
class UItemDataBase;

DECLARE_MULTICAST_DELEGATE(FOnInventoryChanged);

USTRUCT()
struct FInventorySlot
{
	GENERATED_BODY();

public:
	//UPROPERTY()
	TObjectPtr<UItemDataBase> Item;

	UPROPERTY()
	int32 Quantity = 1;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECTFL_API UFLInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFLInventoryComponent();

public:
	FOnInventoryChanged OnInventoryChanged;

public:
	/*
	* Inventory에 Item을 추가하는 함수
	*/
	bool AddItem(UItemDataBase* InItemData, int32 InQuantity);

	/*
	* Inventory의 특정 Index에 들어 있는 Item을 꺼내는 함수
	*/
	FInventorySlot* GetInventoryAt(int32 SlotIndex);

	/*
	* 특정 Index에 들어 있는 Item을 변경하는 함수
	*/
	void ChangeToInventoryAt(UItemDataBase* InItemData, int32 InventoryIndex);;

	FORCEINLINE int32 GetInventoryCount() const {
		return Inventory.Num();
	}

	void DropItem(int32 InventoryIndex);
private:
	// 최대 인벤토리 Slot 개수
	const int32 MaxInventorySlots = 300;

	UPROPERTY()
	TArray<FInventorySlot> Inventory;

	AFLCharacterPlayer* GetCurrentPlayerCharacter() const;
	int32 FindEmptySlot() const;
};