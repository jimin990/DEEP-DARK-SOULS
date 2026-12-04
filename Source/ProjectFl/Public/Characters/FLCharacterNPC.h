// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/FLCharacterBase.h"
#include "Interface/Interactable.h"
#include "FLCharacterNPC.generated.h"

class USphereComponent;
/**
 * 
 */
UCLASS()
class PROJECTFL_API AFLCharacterNPC : public AFLCharacterBase, public IInteractable
{
	GENERATED_BODY()
	
public:
	AFLCharacterNPC();

private:
	UPROPERTY(EditAnywhere, Category = "Overlap")
	TObjectPtr<USphereComponent> SphereComponent;
public:
	virtual void Interact(ACharacter* Interactor) override;

	virtual const FText GetInteractMessage() const override;
};
