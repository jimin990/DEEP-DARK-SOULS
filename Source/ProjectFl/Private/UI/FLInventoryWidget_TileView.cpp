// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/FLInventoryWidget_TileView.h"
#include "UI/FLInventoryEntryWidget.h"
#include "UI/FLInventoryListItem.h"
#include "Items/FLInventoryComponent.h"
#include "Items/ItemDataBase.h"
#include "Items/FLWeaponDataAsset.h"
#include "Combat/FLCombatComponent.h"
#include "Components/TileView.h"
#include "Characters/FLCharacterPlayer.h"

void UFLInventoryWidget_TileView::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (!TileView)
    {
        UE_LOG(LogTemp, Error, TEXT("tileView binding failed"));
        return;
    }   

    /*
    * Entry가 생성될 때 반응하는 델리게이트와 함수 바인딩
    */
    TileView->OnEntryWidgetGenerated().AddUObject(
        this,
        &UFLInventoryWidget_TileView::HandleEntryGenerated
    );

    /*
    * Entry 제거 될때 델리게이트 바인딩 해제
    */
    TileView->OnEntryWidgetReleased().AddUObject(
        this,
        &UFLInventoryWidget_TileView::HandleEntryReleased
    );
}

void UFLInventoryWidget_TileView::InitWidget(UFLInventoryComponent* InInventoryComponent)
{
    InventoryComponent = InInventoryComponent;

    if (InventoryComponent.IsValid())
    {
        InventoryComponent->OnInventoryChanged.RemoveAll(this);

        InventoryComponent->OnInventoryChanged.AddUObject(
            this,
            &UFLInventoryWidget_TileView::RefreshWidget
        );
    }

    RefreshWidget();
}

void UFLInventoryWidget_TileView::RefreshWidget()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Inventory_RefreshWidget);

    if (!InventoryComponent.IsValid()) return;

    TileView->ClearListItems();

    const int32 ItemCount = InventoryComponent->GetInventoryCount();

    for (int32 i = 0; i < ItemCount; i++)
    {
        // Inventory 에서 가져온 아이템 데이터
        const FInventorySlot* Item = InventoryComponent->GetInventoryAt(i);

        if (!Item)
        {
            UE_LOG(LogTemp, Warning, TEXT("Item is null!"));
            return;
        }

        // TileView에 넣을 데이터
        UFLInventoryListItem* SlotItem = NewObject<UFLInventoryListItem>(this);

        /*
        * 데이터 적용
        * Slot에는 Widget에 필요한 데이터만, 즉 보여주는 데이터만
        */
        SlotItem->InventoryIndex = i;
        SlotItem->ItemIcon = Item->Item->ItemIcon;
        SlotItem->ItemCount = Item->Quantity;

        // 아이템 넣기
        TileView->AddItem(SlotItem);
    }
}

void UFLInventoryWidget_TileView::HandleEntryGenerated(UUserWidget& EntryWidget)
{
    auto* Entry = Cast<UFLInventoryEntryWidget>(&EntryWidget);

    if (Entry)
    {
        Entry->OnDropRequested.RemoveAll(this);

        Entry->OnDropRequested.AddUObject(
            this,
            &UFLInventoryWidget_TileView::DropRequested
        );

        Entry->OnEquipRequested.Unbind();

        Entry->OnEquipRequested.BindUObject(
            this,
            &UFLInventoryWidget_TileView::EquipRequested
        );
    }
}

void UFLInventoryWidget_TileView::HandleEntryReleased(
    UUserWidget& EntryWidget)
{
    if (auto* Entry = Cast<UFLInventoryEntryWidget>(&EntryWidget))
    {
        Entry->OnDropRequested.RemoveAll(this);
    }
}

void UFLInventoryWidget_TileView::DropRequested(UObject* ListItemObject)
{
    if (InventoryComponent.IsValid())
    {
        UFLInventoryListItem* DropItem = Cast<UFLInventoryListItem>(ListItemObject);
        
        // 아이템의 인벤토리의 Index
        int32 ItemInventoryIndex = DropItem->InventoryIndex;
        
        InventoryComponent->DropItem(ItemInventoryIndex);
    }
}

void UFLInventoryWidget_TileView::EquipRequested(UObject* ListItemObject)
{
    // TileView Entry에서 사용하는 슬롯 정보
    UFLInventoryListItem* EquipItem = Cast<UFLInventoryListItem>(ListItemObject);

    // 무기를 장착 요청
    if (AFLCharacterPlayer* Player = GetOwningPlayerPawn<AFLCharacterPlayer>())
    {
        UFLCombatComponent* CombatComponent = Player->CombatComponent;

        if (!InventoryComponent.IsValid()) return;

        int32 InventoryIndex = EquipItem->InventoryIndex;

        // 실제 인벤토리 슬롯 정보
        FInventorySlot* InventorySlot = InventoryComponent->GetInventoryAt(InventoryIndex);

        UFLWeaponDataAsset* EquipWeapon = Cast<UFLWeaponDataAsset>(InventorySlot->Item);

        // 현재 장착 중인 무기가 있다면, 자리 교체
        if (CombatComponent->CurrentWeaponData)
        {
            InventoryComponent->ChangeToInventoryAt(CombatComponent->CurrentWeaponData, InventoryIndex);
        }
        else // 만약 현재 착용 중인 무기가 없다면 제거하도록 한다.
        {
            InventoryComponent->DropItem(InventoryIndex);
        }

        CombatComponent->EquipWeapon(EquipWeapon);
    }
}
