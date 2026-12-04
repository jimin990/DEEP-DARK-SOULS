// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/FLInventoryComponent.h"
#include "Items/FLWeaponDataAsset.h"
#include "Items/ItemDataBase.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Characters/FLCharacterPlayer.h"
#include "Combat/FLCombatComponent.h"

UFLInventoryComponent::UFLInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UFLInventoryComponent::AddItem(UItemDataBase* InItemData, int32 InQuantity)
{
	const int32 EmptySlotIndex = FindEmptySlot();

	if (EmptySlotIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("Inventory is full"));
		return false;
	}

	Inventory.Add(FInventorySlot{ InItemData, InQuantity});

	OnInventoryChanged.Broadcast();

	return true;
}

FInventorySlot* UFLInventoryComponent::GetInventoryAt(int32 SlotIndex)
{
	if (!Inventory.IsValidIndex(SlotIndex))
	{
		return nullptr;
	}

	return &Inventory[SlotIndex];
}

void UFLInventoryComponent::ChangeToInventoryAt(UItemDataBase* InItemData, int32 InventoryIndex)
{
	if (GetInventoryCount() > InventoryIndex)
	{
		Inventory[InventoryIndex] = FInventorySlot{ InItemData, 1 };
	}

	OnInventoryChanged.Broadcast();
}

void UFLInventoryComponent::DropItem(int32 InventoryIndex)
{
	// TArray 에서 특정 부분을 제거하고 앞으로 당기는 함수
	Inventory.RemoveAt(InventoryIndex);

	OnInventoryChanged.Broadcast();
}

AFLCharacterPlayer* UFLInventoryComponent::GetCurrentPlayerCharacter() const
{
	const APlayerState* OwnerPlayerState = Cast<APlayerState>(GetOwner());

	if (!OwnerPlayerState)
	{
		return nullptr;
	}

	APlayerController* PC = Cast<APlayerController>(OwnerPlayerState->GetOwner());

	if (!PC)
	{
		return nullptr;
	}

	return Cast<AFLCharacterPlayer>(PC->GetPawn());
}

int32 UFLInventoryComponent::FindEmptySlot() const
{
	if (Inventory.Num() < MaxInventorySlots)
	{
		return Inventory.Num();
	}

	return INDEX_NONE;
}