// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "FLBTService_UpdateDistance.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTFL_API UFLBTService_UpdateDistance : public UBTService_BlackboardBase
{
	GENERATED_BODY()
	
public:
	UFLBTService_UpdateDistance();

public:
	virtual void TickNode(
		UBehaviorTreeComponent& OwnerComp,
		uint8* NodeMemory,
		float DeltaSeconds
	) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector TargetKey;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector DistanceKey;
};
