// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/FLInventoryWidget.h"
#include "UI/FLWeaponSlotWidget.h"
#include "Components/UniformGridPanel.h"
#include "Items/FLInventoryComponent.h"
#include "Items/FLWeaponDataAsset.h"

void UFLInventoryWidget::InitInventory(UFLInventoryComponent* InInventoryComponent)
{
	InventoryComponent = InInventoryComponent;

	if (InventoryComponent.IsValid())
	{
		InventoryComponent->OnInventoryChanged.AddUObject(
			this,
			&UFLInventoryWidget::RefreshInventory
		);
	}

	RefreshInventory();
}

void UFLInventoryWidget::NativeDestruct()
{
	if (InventoryComponent.IsValid())
	{
		InventoryComponent->OnInventoryChanged.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UFLInventoryWidget::RefreshInventory()
{
	if (!InventoryComponent.IsValid() || !InventoryGrid || !WeaponSlotWidgetClass)
	{
		return;
	}

	InventoryGrid->ClearChildren();

	if (EquippedWeaponSlot)
	{
		/*EquippedWeaponSlot->InitSlot(
			InventoryComponent.Get(),
			InventoryComponent->GetEquippedWeapon(),
			INDEX_NONE,
			true
		);*/
	}

	constexpr int32 ColumnCount = 4;
	const int32 ItemCount = InventoryComponent->GetInventoryCount();

	for (int32 Index = 0; Index < ItemCount; ++Index)
	{
		UFLWeaponSlotWidget* SlotWidget =
			CreateWidget<UFLWeaponSlotWidget>(this, WeaponSlotWidgetClass);

		if (!SlotWidget)
		{
			continue;
		}

		SlotWidget->InitSlot(
			InventoryComponent.Get(),
			InventoryComponent->GetInventoryAt(Index),
			Index,
			false
		);

		const int32 Row = Index / ColumnCount;
		const int32 Column = Index % ColumnCount;

		InventoryGrid->AddChildToUniformGrid(SlotWidget, Row, Column);
	}
}