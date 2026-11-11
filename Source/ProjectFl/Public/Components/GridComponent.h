// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GridComponent.generated.h"

struct FGridCell
{
	FIntPoint GridCoord;       // Grid상의 위치
	FVector WorldLocation; // 실제 월드 위치
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECTFL_API UGridComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UGridComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    static constexpr int32 GridSize = 55;

    UPROPERTY(EditAnywhere)
    float CellSize = 100.f;

    TArray<FGridCell> Cells;

	UPROPERTY(EditAnywhere, Category = "Grid")
	int32 GridX = 55;

	UPROPERTY(EditAnywhere, Category = "Grid")
	int32 GridY = 55;

private:
	void InitGrid();
	void DrawGrid() const;

	FIntPoint WorldToGrid(const FVector& WorldLocation) const;
	FVector GridToWorld(const FIntPoint& GridCoord, float Z) const;
};
