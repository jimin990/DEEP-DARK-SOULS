// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/FLInventoryEntryWidget.h"
#include "UI/FLInventoryListItem.h"
#include "Items/FLWeaponDataAsset.h"
#include "Components/Image.h"
#include "Components/MenuAnchor.h"
#include "UI/ItemContextMenu.h"
#include "InputCoreTypes.h"

void UFLInventoryEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

    UFLInventoryListItem* Item = Cast<UFLInventoryListItem>(ListItemObject);

    ItemIcon->SetBrushFromTexture(nullptr);

    if (!Item->ItemIcon)
    {
        ItemIcon->SetBrushFromTexture(nullptr);

        return;
    }

    ItemIcon->SetBrushFromTexture(Item->ItemIcon);

    InventoryIndex = Item->InventoryIndex;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Entry: %s / Item: %s"),
        *GetName(),
        *GetNameSafe(ListItemObject)
    );

    /*
    * ItemMenuAnchor의 Open이 실행될때, 동작할 함수 바인딩
    */
    ItemMenuAnchor->OnGetUserMenuContentEvent.BindDynamic(
        this,
        &UFLInventoryEntryWidget::CreateMenuContent
    );
}

void UFLInventoryEntryWidget::NativeOnEntryReleased()
{
    if (ItemMenuAnchor)
    {
        ItemMenuAnchor->Close();
    }

    IUserListEntry::NativeOnEntryReleased();
}

UUserWidget* UFLInventoryEntryWidget::CreateMenuContent()
{
    UItemContextMenu* Menu = CreateWidget<UItemContextMenu>(
        GetOwningPlayer(), ItemContextMenuClass);

    if (Menu)
    {
        Menu->OnEquipRequested.BindUObject(
            this,
            &UFLInventoryEntryWidget::RequestEquipItem
        );

        Menu->OnDropRequested.AddUObject(
            this,
            &UFLInventoryEntryWidget::RequestDropItem
        );
    }

    return Menu;
}

void UFLInventoryEntryWidget::RequestDropItem()
{
    OnDropRequested.Broadcast(GetListItem<UObject>());

    UE_LOG(LogTemp, Log, TEXT("Drop Item!"));
}

void UFLInventoryEntryWidget::RequestEquipItem()
{
    OnEquipRequested.ExecuteIfBound(GetListItem<UObject>());
}

FReply UFLInventoryEntryWidget::NativeOnMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
    {
        ItemMenuAnchor->Open(true);

        return FReply::Handled();
    }

    return Super::NativeOnMouseButtonDown(
        InGeometry, InMouseEvent);
}