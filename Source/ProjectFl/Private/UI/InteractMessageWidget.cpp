// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/InteractMessageWidget.h"
#include "Components/TextBlock.h"

void UInteractMessageWidget::SetInteractMessageText(FText InteractMessage)
{
	InteractMessageText->SetText(InteractMessage);
}
