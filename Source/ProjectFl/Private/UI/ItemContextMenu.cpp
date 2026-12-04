// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ItemContextMenu.h"
#include "Components/Button.h"

void UItemContextMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	EquipButton->OnClicked.AddDynamic(
		this,
		&UItemContextMenu::OnEquipClicked
	);

	DropButton->OnClicked.AddDynamic(
		this,
		&UItemContextMenu::OnDropClicked
	);
}

void UItemContextMenu::OnEquipClicked()
{
	OnEquipRequested.Execute();
}

void UItemContextMenu::OnDropClicked()
{
	OnDropRequested.Broadcast();
}
