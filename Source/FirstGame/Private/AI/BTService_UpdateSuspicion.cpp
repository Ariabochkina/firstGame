#include "AI/BTService_UpdateSuspicion.h"

#include "AI/AIBlackboardKeys.h"
#include "AI/EnemyCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Campfire.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"

UBTService_UpdateSuspicion::UBTService_UpdateSuspicion()
{
	NodeName = TEXT("Update Suspicion");
	Interval = 0.25f;
	RandomDeviation = 0.0f;
	bCallTickOnSearchStart = true;
	INIT_SERVICE_NODE_NOTIFY_FLAGS();

	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_UpdateSuspicion, TargetActorKey), AActor::StaticClass());
	SuspectActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_UpdateSuspicion, SuspectActorKey), AActor::StaticClass());
	TargetActorKey.SelectedKeyName = AIBlackboard::TargetActor;
	SuspectActorKey.SelectedKeyName = AIBlackboard::SuspectActor;
}

void UBTService_UpdateSuspicion::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	AAIController* Controller = OwnerComp.GetAIOwner();
	APawn* Self = Controller ? Controller->GetPawn() : nullptr;
	if (!BlackboardComp || !Controller || !Self)
	{
		return;
	}

	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(Self);
	APawn* Player = UGameplayStatics::GetPlayerPawn(Self, 0);
	UWorld* World = Self->GetWorld();

	auto ClearCombatKeys = [&]()
	{
		BlackboardComp->ClearValue(TargetActorKey.SelectedKeyName);
		BlackboardComp->ClearValue(SuspectActorKey.SelectedKeyName);
		if (Enemy)
		{
			Enemy->SetStateText(TEXT(""));
		}
	};

	if (!Player)
	{
		ClearCombatKeys();
		return;
	}

	if (ACampfire::IsLocationInAnySafeLight(World, Self->GetActorLocation()))
	{
		ClearCombatKeys();

		const FVector CurrentMove = BlackboardComp->GetValueAsVector(AIBlackboard::MoveLocation);
		const bool bHasValidEscape = !CurrentMove.IsNearlyZero()
			&& !ACampfire::IsLocationInAnySafeLight(World, CurrentMove, ACampfire::AIAvoidMargin);

		if (bHasValidEscape)
		{
			if (Controller->GetMoveStatus() != EPathFollowingStatus::Type::Moving)
			{
				Controller->MoveToLocation(CurrentMove, 80.0f);
			}
		}
		else
		{
			FVector EscapeLocation;
			if (ACampfire::FindSafeNavPointNear(World, Self->GetActorLocation(), 1500.0f, EscapeLocation))
			{
				BlackboardComp->SetValueAsVector(AIBlackboard::MoveLocation, EscapeLocation);
				Controller->MoveToLocation(EscapeLocation, 80.0f);
			}
			else
			{
				Controller->StopMovement();
			}
		}
		return;
	}

	if (ACampfire::IsLocationInAnySafeLight(World, Player->GetActorLocation()))
	{
		ClearCombatKeys();
		return;
	}

	const float Distance = static_cast<float>(FVector::Dist(Self->GetActorLocation(), Player->GetActorLocation()));
	const float SightRadius = Enemy ? Enemy->SightRadius : 1200.0f;
	const float SuspicionRange = Enemy ? Enemy->SuspicionRange : 2000.0f;
	constexpr float CloseSightDistance = 300.0f;

	const bool bCanSeePlayer = Distance <= SightRadius
		&& (Distance <= CloseSightDistance || Controller->LineOfSightTo(Player));

	if (bCanSeePlayer)
	{
		BlackboardComp->SetValueAsObject(TargetActorKey.SelectedKeyName, Player);
		BlackboardComp->ClearValue(SuspectActorKey.SelectedKeyName);
		if (Enemy)
		{
			Enemy->SetStateText(TEXT("!"));
		}
		return;
	}

	if (BlackboardComp->GetValueAsObject(TargetActorKey.SelectedKeyName) != nullptr)
	{
		BlackboardComp->ClearValue(SuspectActorKey.SelectedKeyName);
		if (Enemy)
		{
			Enemy->SetStateText(TEXT("!"));
		}
		return;
	}

	if (Distance <= SuspicionRange)
	{
		BlackboardComp->SetValueAsObject(SuspectActorKey.SelectedKeyName, Player);
		if (Enemy)
		{
			Enemy->SetStateText(TEXT("?"));
		}
		return;
	}

	BlackboardComp->ClearValue(SuspectActorKey.SelectedKeyName);
	if (Enemy)
	{
		Enemy->SetStateText(TEXT(""));
	}
}
