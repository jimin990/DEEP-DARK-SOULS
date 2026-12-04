// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/FLWeaponSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Items/FLInventoryComponent.h"
#include "Items/ItemDataBase.h"

void UFLWeaponSlotWidget::InitSlot(
	UFLInventoryComponent* InInventoryComponent,
	FInventorySlot* InItemData,
	int32 InSlotIndex,
	bool bInEquippedSlot
)
{
	InventoryComponent = InInventoryComponent;
	ItemData = InItemData;
	SlotIndex = InSlotIndex;
	bEquippedSlot = bInEquippedSlot;

	RefreshSlot();
}

FReply UFLWeaponSlotWidget::NativeOnMouseButtonDown(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent
)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		EquipFromSlot();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UFLWeaponSlotWidget::RefreshSlot()
{
	if (!ItemData)
	{
		if (WeaponIcon)
		{
			WeaponIcon->SetBrushFromTexture(nullptr);
		}

		if (WeaponNameText)
		{
			WeaponNameText->SetText(FText::GetEmpty());
		}

		return;
	}

	if (WeaponIcon)
	{
		//WeaponIcon->SetBrushFromTexture(ItemData->ItemIcon);
	}

	if (WeaponNameText)
	{
		//WeaponNameText->SetText(ItemData->ItemName);
	}
}

void UFLWeaponSlotWidget::EquipFromSlot()
{
	if (!InventoryComponent || !ItemData)
	{
		return;
	}

	if (bEquippedSlot)
	{
		return;
	}

	//InventoryComponent->EquipWeaponByIndex(SlotIndex);
}