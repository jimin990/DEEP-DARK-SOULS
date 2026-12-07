// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/FLCharacterPlayer.h"
#include "Player/FLPlayerState.h"

#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Player/FLPlayerController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "Core/FLGameMode.h"
#include "DrawDebugHelpers.h"

#include "Components/SphereComponent.h"
#include "Interface/Interactable.h"

AFLCharacterPlayer::AFLCharacterPlayer()
{
	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComponent->SetupAttachment(GetRootComponent());
	SpringArmComponent->SetRelativeLocation(FVector(0.f, 0.f, 50.f)); // 머리 높이

	SpringArmComponent->TargetArmLength = 300.f;
	SpringArmComponent->bUsePawnControlRotation = true;
	SpringArmComponent->bDoCollisionTest = false;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComponent->SetupAttachment(SpringArmComponent);
	CameraComponent->bUsePawnControlRotation = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	/*
	* Overlap 감지 Component
	*/
	OverlapComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Overlap"));

	OverlapComponent->SetupAttachment(GetRootComponent());
	OverlapComponent->SetRelativeLocation(FVector::ZeroVector);
	OverlapComponent->InitSphereRadius(150.f);
	OverlapComponent->SetGenerateOverlapEvents(true);
	OverlapComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	OverlapComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	OverlapComponent->SetCollisionResponseToChannel(
		ECC_WorldDynamic, ECR_Overlap);

	OverlapComponent->OnComponentBeginOverlap.AddDynamic(
		this,
		&AFLCharacterPlayer::OnOverlapBegin
	);

	OverlapComponent->OnComponentEndOverlap.AddDynamic(
		this,
		&AFLCharacterPlayer::OnOverlapEnd
	);
}

void AFLCharacterPlayer::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	AFLPlayerState* FLPlayerState = GetPlayerState<AFLPlayerState>();

	if (!FLPlayerState) return;

	/*
	* Possese 이후, AvartarActor로 연결 요청
	*/
	FLPlayerState->InitAbilityActor(this);
}

void AFLCharacterPlayer::BeginPlay()
{
	Super::BeginPlay();

	PlaySpawnAnimation();
}

void AFLCharacterPlayer::Look(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AFLCharacterPlayer::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();

	const FRotator YawRot(0.f, GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	const FVector MoveDirection =
		(Forward * Axis.Y + Right * Axis.X).GetSafeNormal();

	if (!MoveDirection.IsNearlyZero())
	{
		LastMoveInputWorldDirection = MoveDirection;
	}

	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void AFLCharacterPlayer::UpdateAttackTarget()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	APlayerCameraManager* Camera = PC->PlayerCameraManager;
	if (!Camera) return;

	// 카메라 위치
	//FVector Start = Camera->GetCameraLocation();
	FVector Start = GetActorLocation();

	// 카메라가 바라보는 방향
	FVector Direction = Camera->GetCameraRotation().Vector();

	// 5000cm 거리
	FVector End = Start + Direction * 500.0f;

	AttackTargetLocation =
		GetMesh()->GetComponentTransform().InverseTransformPosition(End);

	FHitResult Hit;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);

	DrawDebugLine(
		GetWorld(),
		Start,
		bHit ? Hit.ImpactPoint : End,
		bHit ? FColor::Green : FColor::Red,
		false,
		2.0f,
		0,
		2.0f
	);
}

void AFLCharacterPlayer::OnOverlapBegin(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	UE_LOG(LogTemp, Log, TEXT("Overlap! %s"), *OtherActor->GetName());

	/*
	* 상호작용이 가능한 객체인 경우 = IInteractable을 상속한 경우
	*/
	if (IInteractable* InteractableActor = Cast<IInteractable>(OtherActor))
	{
		CurrentOverlapActor = OtherActor;

		FText InteractMessage = InteractableActor->GetInteractMessage();

		RequestViewInteractMessage(InteractMessage);
	}
}

void AFLCharacterPlayer::OnOverlapEnd(
	UPrimitiveComponent* OverlappedComponent, 
	AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, 
	int32 OtherBodyIndex)
{
	CurrentOverlapActor = nullptr;

	RequestHideInteractMessage();
}

void AFLCharacterPlayer::RequestViewInteractMessage(FText InteractMessege)
{
	if (AFLPlayerController* PC = Cast<AFLPlayerController>(GetController()))
	{
		PC->ShowInteractMessage(InteractMessege);
	}
}

void AFLCharacterPlayer::RequestHideInteractMessage()
{
	if (AFLPlayerController* PC = Cast<AFLPlayerController>(GetController()))
	{
		PC->HideInteractMessage();
	}
}

void AFLCharacterPlayer::Interact()
{
	if (CurrentOverlapActor.IsValid())
	{
		if (IInteractable* InteractableActor = Cast<IInteractable>(CurrentOverlapActor))
		{
			InteractableActor->Interact(this);
		}
	}
} 