// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/FLBTService_UpdateDistance.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"

UFLBTService_UpdateDistance::UFLBTService_UpdateDistance()
{
	NodeName = TEXT("UpdateDistanceToTarget");
}

void UFLBTService_UpdateDistance::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();

	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();

	AActor* TargetActor =
		Cast<AActor>(BB->GetValueAsObject(TargetKey.SelectedKeyName));

	APawn* AIPawn = AIController ? AIController->GetPawn() : nullptr;

	const float Distance = FVector::Dist(
		AIPawn->GetActorLocation(),
		TargetActor->GetActorLocation()
	);

	BB->SetValueAsFloat(DistanceKey.SelectedKeyName, Distance);
}
