// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/Interactable.h"
#include "BossRoomDoor.generated.h"

class UBoxComponent;

UCLASS()
class PROJECTFL_API ABossRoomDoor : public AActor, public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABossRoomDoor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<UBoxComponent> BoxComponent;

	UPROPERTY(EditAnywhere, Category = "Message")
	FText InteractMessage = FText::FromString("TEST");

public:
	/*
	* 상호작용할 Actor를 인자로 보내서, 이 함수를 상속받은 객체가 꺼내서 쓰도록함.
	*/
	virtual void Interact(ACharacter* Interactor) override;

	virtual const FText GetInteractMessage() const override;
};
