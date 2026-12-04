// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/FLCharacterNPC.h"
#include "Components/SphereComponent.h"

AFLCharacterNPC::AFLCharacterNPC()
{
	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));

	SphereComponent->SetSphereRadius(80.f);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

	SphereComponent->SetupAttachment(RootComponent);
}

void AFLCharacterNPC::Interact(ACharacter* Interactor)
{
}

const FText AFLCharacterNPC::GetInteractMessage() const
{
	return FText::FromString(TEXT("Start dialog"));
}
