// Fill out your copyright notice in the Description page of Project Settings.


#include "Gimmicks/ItemPickupActor.h"
#include "Player/FLPlayerState.h"
#include "GameFramework/Character.h"
#include "Items/FLInventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

// Sets default values
AItemPickupActor::AItemPickupActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	SphereComponent->SetSphereRadius(80.f);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

	RootComponent = SphereComponent;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	MeshComponent->SetupAttachment(RootComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// Called when the game starts or when spawned
void AItemPickupActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AItemPickupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AItemPickupActor::Interact(ACharacter* Interactor)
{
	if (!ItemData)
	{
		UE_LOG(LogTemp, Warning, TEXT("ItemData is null, Plz insert ItemData in itemPickupActor"));

		return;
	}

	AFLPlayerState* PS = Interactor->GetPlayerState<AFLPlayerState>();

	UFLInventoryComponent* Inventory = PS->GetInventoryComponent();

	// юс╫ц Quantity
	Inventory->AddItem(ItemData, 1);

	Destroy();
}

const FText AItemPickupActor::GetInteractMessage() const
{
	return InteractMessage;
}
