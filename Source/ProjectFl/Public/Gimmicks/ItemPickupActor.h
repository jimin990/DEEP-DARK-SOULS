// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/Interactable.h"
#include "ItemPickupActor.generated.h"

class UItemDataBase;
class USphereComponent;

UCLASS()
class PROJECTFL_API AItemPickupActor : public AActor, public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AItemPickupActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(EditAnywhere, Category = "Overlap")
	TObjectPtr<USphereComponent> SphereComponent;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/*
	* Blueprint로 넣어줄 값
	*/
	UPROPERTY(EditAnywhere, Category = "Item")
	TObjectPtr<UItemDataBase> ItemData = nullptr;

	UPROPERTY(EditAnywhere, Category = "Message")
	FText InteractMessage = FText::FromString(TEXT("Pickup the Item"));

public:
	virtual void Interact(ACharacter* Interactor) override;

	virtual const FText GetInteractMessage() const override;
};
