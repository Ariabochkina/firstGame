#include "AI/BTTask_FindSuspicionLocation.h"

#include "AI/AIBlackboardKeys.h"
#include "AI/EnemyCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Campfire.h"
#include "NavigationSystem.h"

UBTTask_FindSuspicionLocation::UBTTask_FindSuspicionLocation()
{
	NodeName = TEXT("Find Suspicion Location");
	SuspectActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindSuspicionLocation, SuspectActorKey), AActor::StaticClass());
	MoveLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindSuspicionLocation, MoveLocationKey));
	SuspectActorKey.SelectedKeyName = AIBlackboard::SuspectActor;
	MoveLocationKey.SelectedKeyName = AIBlackboard::MoveLocation;
}

EBTNodeResult::Type UBTTask_FindSuspicionLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* Controller = OwnerComp.GetAIOwner();
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	APawn* Self = Controller ? Controller->GetPawn() : nullptr;
	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	UNavigationSystemV1* NavSys = World ? UNavigationSystemV1::GetCurrent(World) : nullptr;
	if (!Self || !BlackboardComp || !NavSys)
	{
		return EBTNodeResult::Failed;
	}

	const AActor* Suspect = Cast<AActor>(BlackboardComp->GetValueAsObject(SuspectActorKey.SelectedKeyName));
	if (!Suspect)
	{
		return EBTNodeResult::Failed;
	}

	if (ACampfire::IsLocationInAnySafeLight(World, Suspect->GetActorLocation()))
	{
		return EBTNodeResult::Failed;
	}

	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(Self);
	const float MinDistance = Enemy ? Enemy->SuspicionMinDistance : 1200.0f;
	const float SuspicionRange = Enemy ? Enemy->SuspicionRange : 2000.0f;
	const float MinRadius = Enemy ? Enemy->SuspicionMinRadius : 300.0f;
	const float MaxRadius = Enemy ? Enemy->SuspicionMaxRadius : 1000.0f;

	const float Distance = static_cast<float>(FVector::Dist(Self->GetActorLocation(), Suspect->GetActorLocation()));
	const float Radius = FMath::GetMappedRangeValueClamped(
		FVector2f(MinDistance, SuspicionRange),
		FVector2f(MinRadius, MaxRadius),
		Distance);

	FVector SafeLocation;
	if (ACampfire::FindSafeNavPointNear(World, Suspect->GetActorLocation(), FMath::Max(Radius, 100.0f), SafeLocation))
	{
		BlackboardComp->SetValueAsVector(MoveLocationKey.SelectedKeyName, SafeLocation);
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
