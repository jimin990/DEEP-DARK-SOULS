// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/FLCharacterPlayer.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Player/FLPlayerController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Input/FLInputConfigDataAsset.h"
#include "Player/FLPlayerState.h"
#include "Items/FLInventoryComponent.h"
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

void AFLCharacterPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!IMC || !MoveAction || !LookAction || !InventoryAction)
	{
		UE_LOG(LogTemp, Warning, TEXT("InputAsset is null!"));
		return;
	}

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (!EIC)
	{
		return;
	}
	
	EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFLCharacterPlayer::Move);
	EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFLCharacterPlayer::Look);
	EIC->BindAction(InventoryAction, ETriggerEvent::Started, this, &AFLCharacterPlayer::ToggleInventory);
	EIC->BindAction(InteracterAction, ETriggerEvent::Started, this, &AFLCharacterPlayer::Interact);

	// InputConfig를 읽고 태그를 인자로 사용하는 함수로 바인딩
	if (InputConfig)
	{
		for (const FFLInputActionTag& InputActionTag : InputConfig->AbilityInputActions)
		{
			if (!InputActionTag.InputAction || !InputActionTag.InputTag.IsValid())
			{
				continue;
			}

			EIC->BindAction(
				InputActionTag.InputAction,
				ETriggerEvent::Started,
				this,
				&AFLCharacterPlayer::AbilityInputPressed,
				InputActionTag.InputTag
			);
		}
	}
}

void AFLCharacterPlayer::BeginPlay()
{
	Super::BeginPlay();

	AFLPlayerController* PC = Cast<AFLPlayerController>(GetController());
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerController is null!"));
		return;
	}

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(LogTemp, Warning, TEXT("LocalPlayer is null!"));
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		Subsystem->AddMappingContext(IMC, 0);
	}

	AFLPlayerState* FLPlayerState = GetPlayerState<AFLPlayerState>();

	/*if (FLPlayerState)
	{
		if (UFLInventoryComponent* InventoryComponent = FLPlayerState->GetInventoryComponent())
		{
			InventoryComponent->ApplyEquippedWeaponToCharacter(this);
		}
	}*/

	PlaySpawnAnimation();

	/*
	* 상호작용
	*/
	
}

void AFLCharacterPlayer::Look(const FInputActionValue& Value)
{
	FVector2D Axis = Value.Get<FVector2D>();

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);

	//UpdateAttackTarget();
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

// 인풋 액션이랑 연결
void AFLCharacterPlayer::AbilityInputPressed(FGameplayTag InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (!Spec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			continue;
		}

		const bool bActivated = ASC->TryActivateAbility(Spec.Handle);

		if (!bActivated && InputTag.MatchesTagExact(FGameplayTag::RequestGameplayTag(TEXT("Input.Attack"))))
		{
			const FGameplayTag ComboInputTag =
				FGameplayTag::RequestGameplayTag(TEXT("Event.Attack.Input"));

			FGameplayEventData EventData;
			EventData.EventTag = ComboInputTag;
			EventData.Instigator = this;
			EventData.Target = this;

			ASC->HandleGameplayEvent(ComboInputTag, &EventData);
		}

		return;
	}
}

void AFLCharacterPlayer::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	AFLPlayerState* FLPlayerState = GetPlayerState<AFLPlayerState>();

	if (!FLPlayerState)
	{
		return;
	}

	UFLInventoryComponent* InventoryComponent = FLPlayerState->GetInventoryComponent();

	if (!InventoryComponent)
	{
		return;
	}

	//InventoryComponent->ApplyEquippedWeaponToCharacter(this);
}

void AFLCharacterPlayer::ToggleInventory()
{
	AFLPlayerController* FLPlayerController =
		Cast<AFLPlayerController>(GetController());

	if (!FLPlayerController)
	{
		return;
	}

	FLPlayerController->ToggleInventory();
}

void AFLCharacterPlayer::Die()
{
	Super::Die();

	if (AFLPlayerController* FLPlayerController =
		Cast<AFLPlayerController>(GetController()))
	{
		FLPlayerController->HideBossHealthBar();
		FLPlayerController->StopBossBGM(1.f);
	}

	AController* OwnerController = GetController();

	if (!OwnerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("OwnerController is null"));
		return;
	}

	TWeakObjectPtr<AController> WeakController = OwnerController;
	TWeakObjectPtr<APawn> WeakDeadPawn = this;

	FTimerHandle RespawnTimerHandle;

	GetWorldTimerManager().SetTimer(
		RespawnTimerHandle,
		FTimerDelegate::CreateLambda(
			[WeakController, WeakDeadPawn]()
			{
				if (!WeakController.IsValid())
				{
					UE_LOG(LogTemp, Warning, TEXT("WeakController is invalid"));
					return;
				}

				AController* Controller = WeakController.Get();
				UWorld* World = Controller->GetWorld();

				if (!World)
				{
					UE_LOG(LogTemp, Warning, TEXT("World is null"));
					return;
				}

				AFLGameMode* FLGameMode =
					World->GetAuthGameMode<AFLGameMode>();

				if (!FLGameMode)
				{
					UE_LOG(LogTemp, Warning, TEXT("FLGameMode is null"));
					return;
				}

				APawn* DeadPawn = WeakDeadPawn.Get();

				if (Controller->GetPawn() == DeadPawn)
				{
					Controller->UnPossess();
				}

				if (DeadPawn)
				{
					DeadPawn->Destroy();
				}

				UE_LOG(LogTemp, Warning, TEXT("RespawnPlayer Called"));

				FLGameMode->RespawnPlayer(Controller);
			}
		),
		RespawnDelay,
		false
	);
}

void AFLCharacterPlayer::UpdateAttackTarget()
{
	/*APlayerController* PC =
		Cast<APlayerController>(GetController());

	if (!PC)
		return;

	FHitResult Hit;

	if (PC->GetHitResultUnderCursor(
		ECC_Visibility,
		false,
		Hit))
	{
		AttackTargetLocation = Hit.ImpactPoint;
	}

	UE_LOG(LogTemp, Warning, TEXT("%s"), *AttackTargetLocation.ToString());*/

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