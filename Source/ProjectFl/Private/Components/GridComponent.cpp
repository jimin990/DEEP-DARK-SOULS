// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/GridComponent.h"
#include "DrawDebugHelpers.h"

// Sets default values for this component's properties
UGridComponent::UGridComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UGridComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
    InitGrid();
}


// Called every frame
void UGridComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FVector3d CurCharacterLocation = GetOwner()->GetActorLocation();

    /*
    * 캐릭터 중심 
    */

    /*DrawDebugBox(
        GetWorld(),
        FVector(CurCharacterLocation.X, CurCharacterLocation.Y,0),
        FVector(5.0f, 5.0f,5.0f),
        FColor::Green,
        false,
        0.f
    );*/

    DrawGrid();
}

void UGridComponent::InitGrid()
{
    if (!GetOwner())
    {
        return;
    }

    // 55 × 55 = 3025개의 Cell
    Cells.SetNum(GridX * GridY);

    const FVector OwnerLocation = GetOwner()->GetActorLocation();

    // 캐릭터가 현재 들어있는 월드 Grid 좌표
    const FIntPoint CenterCoord = WorldToGrid(OwnerLocation);

    const int32 HalfX = GridX / 2;
    const int32 HalfY = GridY / 2;

    int32 Index = 0;

    for (int32 Y = -HalfY; Y <= HalfY; ++Y)
    {
        for (int32 X = -HalfX; X <= HalfX; ++X)
        {
            FGridCell& Cell = Cells[Index++];

            Cell.GridCoord =
                CenterCoord + FIntPoint(X, Y);

            Cell.WorldLocation =
                GridToWorld(Cell.GridCoord, OwnerLocation.Z);
        }
    }
}

void UGridComponent::DrawGrid() const
{   
    if (!GetWorld())
    {
        return;
    }

    for (const FGridCell& Cell : Cells)
    {
        DrawDebugPoint(
            GetWorld(),
            Cell.WorldLocation,
            10.f,
            FColor::Green,
            false,
            0.f
        );
    }
}

FIntPoint UGridComponent::WorldToGrid(const FVector& WorldLocation) const
{
    return FIntPoint(
        FMath::FloorToInt(WorldLocation.X / CellSize),
        FMath::FloorToInt(WorldLocation.Y / CellSize)
    );
}

FVector UGridComponent::GridToWorld(const FIntPoint& GridCoord, float Z) const
{
    return FVector(
        GridCoord.X * CellSize + CellSize * 0.5f,
        GridCoord.Y * CellSize + CellSize * 0.5f,
        0
    );
}

