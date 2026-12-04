// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemContextMenu.generated.h"

DECLARE_DELEGATE(FOnContextMenuEquipRequested);

DECLARE_MULTICAST_DELEGATE(FOnContextMenuDropRequested);

class UButton;

UCLASS()
class PROJECTFL_API UItemContextMenu : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeOnInitialized() override;

public:
	FOnContextMenuDropRequested OnDropRequested;

	FOnContextMenuEquipRequested OnEquipRequested;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> EquipButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DropButton;

public:
	UFUNCTION()
	void OnEquipClicked();

	UFUNCTION()
	void OnDropClicked();
};
