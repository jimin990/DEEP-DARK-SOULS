// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FLInventoryWidget_TileView.generated.h"

class UTileView;
class UFLInventoryComponent;
class UUserWidget;

UCLASS()
class PROJECTFL_API UFLInventoryWidget_TileView : public UUserWidget
{
	GENERATED_BODY()
	
private:
	UPROPERTY(meta= (BindWidget))
	TObjectPtr<UTileView> TileView;

	UPROPERTY()
	TWeakObjectPtr<UFLInventoryComponent> InventoryComponent;

protected:
	virtual void NativeOnInitialized() override;

public:
	/*
	* Tileview 초기화
	* Invetory와 델리게이트 연결 및 참조를 진행,
	* 기존에 있던 Item들을 다 제거하고, 현재 Inventory에 있는 요소들을 추가한다.
	*/
	void InitWidget(UFLInventoryComponent* InInventoryComponent);

	UFUNCTION()
	void RefreshWidget();
	
	void HandleEntryGenerated(UUserWidget& EntryWidget);

	void HandleEntryReleased(UUserWidget& EntryWidget);

	/*
	* Inventory에 아이템을 제거를 요청하는 함수
	*/
	UFUNCTION()
	void DropRequested(UObject* ListItemObject);

	/*
	* Inventory에 아이템을 제거하도록 요청하고, 
	* Playerstate에는 아이템을 장착하도록 요청을 한다.
	*/
	UFUNCTION()
	void EquipRequested(UObject* ListItemObject);
};
