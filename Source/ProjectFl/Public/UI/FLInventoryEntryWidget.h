// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "FLInventoryEntryWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(
    FOnInventoryEntryDropRequested, UObject*);

DECLARE_DELEGATE_OneParam(
    FOnInventoryEntryEquipRequested, UObject*);

class UImage;
class UMenuAnchor;
class UItemContextMenu;

UCLASS()
class PROJECTFL_API UFLInventoryEntryWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

protected:
    virtual void NativeOnListItemObjectSet(
        UObject* ListItemObject
    ) override;

    virtual void NativeOnEntryReleased() override;

public:
    FOnInventoryEntryDropRequested OnDropRequested;

    FOnInventoryEntryEquipRequested OnEquipRequested;

private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> ItemIcon;

    int32 SlotIndex = 0;

    int32 InventoryIndex = 0;

    // Menu Anchor
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UMenuAnchor> ItemMenuAnchor;

    UPROPERTY(EditAnywhere, Category = "ItemContextMenu")
    TSubclassOf<UItemContextMenu> ItemContextMenuClass;

    UPROPERTY()
    TSubclassOf<UItemContextMenu> ItemContextMenu;

public:
    UFUNCTION()
    UUserWidget* CreateMenuContent();

    UFUNCTION()
    void RequestDropItem();

    UFUNCTION()
    void RequestEquipItem();

    virtual FReply NativeOnMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent) override;
};
