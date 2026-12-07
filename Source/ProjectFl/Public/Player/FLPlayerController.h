// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AbilitySystemComponent.h"
#include "InputActionValue.h"
#include "FLPlayerController.generated.h"

class UInputComponent;
class UFLInputConfigDataAsset;
class UInputMappingContext;

class UFLPlayerHUDWidget;
class UFLBossHealthBarWidget;
class UAbilitySystemComponent;
class UFLAttributeSet;
class UFLInventoryWidget;
class UInputAction;
class USoundBase;
class UAudioComponent;

class UFLInventoryWidget_TileView;

class UInteractMessageWidget;

UCLASS()
class PROJECTFL_API AFLPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:
	virtual void BeginPlay() override;

	virtual void OnPossess(APawn* InPawn) override;

// ===== Input 설정 =====
public:
    void InputMove(const FInputActionValue& Value);

    void InputLook(const FInputActionValue& Value);

protected:
    virtual void SetupInputComponent() override;

private:
    UPROPERTY(EditAnywhere, Category = "Input")
    TObjectPtr<UInputMappingContext>  IMC;

    UPROPERTY(EditAnywhere, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditAnywhere, Category = "Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditAnywhere, Category = "Input")
    TObjectPtr<UInputAction> InventoryAction;

    UPROPERTY(EditAnywhere, Category = "Interact")
    TObjectPtr<UInputAction> InteractAction;

// ===== GAS Input 설정 =====
public:
    void AbilityInputPressed(FGameplayTag InputTag);

private:
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UFLInputConfigDataAsset> InputConfig;

// ===== Widget =====
private:
    // HUD Widget
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UFLPlayerHUDWidget> HUDWidgetClass;

	UPROPERTY()
	TObjectPtr<UFLPlayerHUDWidget> HUDWidget;

    // Boss HP Bar Widget
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UFLBossHealthBarWidget> BossHealthBarWidgetClass;

    UPROPERTY()
    TObjectPtr<UFLBossHealthBarWidget> BossHealthBarWidget;

    // Inventory Widget
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UFLInventoryWidget> InventoryWidgetClass;

    UPROPERTY()
    TObjectPtr<UFLInventoryWidget> InventoryWidget;

public:
    // UI 생성 템플릿 함수
    template<typename T>
    T* CreateUI(const TSubclassOf<T>& inWidgetClass);

protected:
    UPROPERTY()
    TObjectPtr<UAbilitySystemComponent> CurrentBossASC;

    FDelegateHandle BossHealthChangedHandle;
    FDelegateHandle BossMaxHealthChangedHandle;

public:
    void ShowBossHealthBar(AActor* BossActor);
    void HideBossHealthBar();

private:
    void BindBossAttributes(UAbilitySystemComponent* BossASC);
    void UnbindBossAttributes();
    void UpdateBossHealthBar();

    void OnBossHealthChanged(const FOnAttributeChangeData& Data);
    void OnBossMaxHealthChanged(const FOnAttributeChangeData& Data);
	
public:
    void ToggleInventory();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UFLInventoryWidget_TileView> InventoryWidgetClass_TileView;

    UPROPERTY()
    TObjectPtr<UFLInventoryWidget_TileView> InventoryWidget_TileView;

public:
    void PlayBossBGM(USoundBase* InBossBGM, float FadeInTime = 1.f, float Volume = 1.f);
    void StopBossBGM(float FadeOutTime = 1.f);

protected:
    UPROPERTY()
    TObjectPtr<UAudioComponent> BossBGMComponent;

public:
    void ShowGameEndWidget();

protected:
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UUserWidget> GameEndWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> GameEndWidget;

    void DelayShowGameEndWidget();

    /*
    * Interact UI 부분
    */
private:
    UPROPERTY(EditAnywhere, Category = "Interact")
    TSubclassOf<UInteractMessageWidget> InteractMessageWidgetClass;

    UPROPERTY()
    TObjectPtr<UInteractMessageWidget> InteractMessageWidget;

public:
    void ShowInteractMessage(const FText& InteractMessage) const;

    void HideInteractMessage() const;

};
