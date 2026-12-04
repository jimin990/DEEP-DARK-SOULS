// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/FLCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "GAS/FLAttributeSet.h"
#include "GameplayEffect.h"
#include "Abilities/GameplayAbility.h"
#include "Items/FLWeaponDataAsset.h"
#include "Combat/FLCombatComponent.h"
#include "Combat/FLAbilitySetPrimaryDataAsset.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "AIController.h"
#include "BrainComponent.h"

// Sets default values
AFLCharacterBase::AFLCharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 96.f);

	GetCharacterMovement()->MaxWalkSpeed = 550.f;
	GetCharacterMovement()->bOrientRotationToMovement = true;;

	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	RootComponent = GetCapsuleComponent();

	GetMesh()->SetupAttachment(RootComponent);

	// Combat
	CombatComponent = CreateDefaultSubobject<UFLCombatComponent>(TEXT("CombatComponent"));

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UFLAttributeSet>(TEXT("AttributeSet"));

	WeaponMeshComponent =
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));

	// 튀김 방지 - 추후 무기 클래스로 빼거나, 에셋설정으로 수정하자
	WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
}

// Called when the game starts or when spawned
void AFLCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("%s GiveDefaultAbilities Called"), *GetName());

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	// 어빌리티 부여
	GiveDefaultAbilities();

	// 이펙트 부여
	ApplyStartupEffects();
}

// Called to bind functionality to input
void AFLCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

UAbilitySystemComponent* AFLCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AFLCharacterBase::GiveDefaultAbilities()
{
	if (!AbilitySystemComponent || !AbilitySet)
	{
		return;
	}

	for (const FFLAbilitySetItem& AbilityItem : AbilitySet->Abilities)
	{
		if (!AbilityItem.AbilityClass)
		{
			continue;
		}

		FGameplayAbilitySpec AbilitySpec(
			AbilityItem.AbilityClass,
			AbilityItem.AbilityLevel
		);

		if (AbilityItem.ActivationTag.IsValid())
		{
			AbilitySpec.DynamicAbilityTags.AddTag(AbilityItem.ActivationTag);
		}

		AbilitySystemComponent->GiveAbility(AbilitySpec);
	}
}

void AFLCharacterBase::ApplyStartupEffects()
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	for (TSubclassOf<UGameplayEffect> EffectClass : StartupEffects)
	{
		if (!EffectClass)
		{
			continue;
		}

		FGameplayEffectContextHandle Context =
			AbilitySystemComponent->MakeEffectContext();

		Context.AddSourceObject(this);

		FGameplayEffectSpecHandle SpecHandle =
			AbilitySystemComponent->MakeOutgoingSpec(
				EffectClass,
				1.f,
				Context
			);

		if (SpecHandle.IsValid())
		{
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(
				*SpecHandle.Data.Get()
			);
		}
	}
}

UFLCombatComponent* AFLCharacterBase::GetCombatComponent() const
{
	return CombatComponent;
}

void AFLCharacterBase::Die()
{

	if (bIsDead)
	{
		return;
	}

	bIsDead = true;

	if (UCharacterMovementComponent* MovementComp = GetCharacterMovement())
	{
		MovementComp->StopMovementImmediately();
		MovementComp->DisableMovement();
	}

	if (AController* OwnerController = GetController())
	{
		OwnerController->StopMovement();
	}

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (WeaponMeshComponent)
	{
		WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	UE_LOG(LogTemp, Warning, TEXT("%s Die"), *GetName());
}

void AFLCharacterBase::PlaySpawnAnimation()
{
	UE_LOG(LogTemp, Warning, TEXT("%s Anime1"), *GetName());

	if (!SpawnMontage || !GetMesh())
	{
		FinishSpawnAnimation();
		return;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

	if (!AnimInstance)
	{
		FinishSpawnAnimation();
		return;
	}

	bPlayingSpawnAnimation = true;

	if (UCharacterMovementComponent* MovementComp =
		GetCharacterMovement())
	{
		MovementComp->DisableMovement();
	}

	if (AAIController* AIController =
		Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();

		if (UBrainComponent* BrainComponent =
			AIController->GetBrainComponent())
		{
			BrainComponent->PauseLogic(TEXT("Playing spawn animation"));
		}
	}

	FOnMontageEnded MontageEndedDelegate;
	MontageEndedDelegate.BindUObject(
		this,
		&AFLCharacterBase::OnSpawnMontageEnded
	);

	GetMesh()->SetVisibility(false, true);

	AnimInstance->Montage_Play(SpawnMontage);

	// 처음 Idle 애니메이션 나오는거 제거
	GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (USkeletalMeshComponent* MeshComponent = GetMesh())
				{
					MeshComponent->SetVisibility(true, true);
				}
			})
	);

	AnimInstance->Montage_SetEndDelegate(
		MontageEndedDelegate,
		SpawnMontage
	);
}

void AFLCharacterBase::OnSpawnMontageEnded(
	UAnimMontage* Montage,
	bool bInterrupted)
{
	FinishSpawnAnimation();
}

void AFLCharacterBase::FinishSpawnAnimation()
{
	bPlayingSpawnAnimation = false;

	if (UCharacterMovementComponent* MovementComp =
		GetCharacterMovement())
	{
		MovementComp->SetMovementMode(MOVE_Walking);
	}

	if (AAIController* AIController =
		Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* BrainComponent =
			AIController->GetBrainComponent())
		{
			BrainComponent->ResumeLogic(TEXT("Spawn animation finished"));
		}
	}
}
