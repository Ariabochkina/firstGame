#include "AI/BTService_UpdateTorchFear.h"

#include "AI/AIBlackboardKeys.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MyCharacter.h"

UBTService_UpdateTorchFear::UBTService_UpdateTorchFear()
{
	NodeName = TEXT("Update Torch Fear");
	Interval = 0.15f;
	RandomDeviation = 0.0f;
	bCallTickOnSearchStart = true;
	INIT_SERVICE_NODE_NOTIFY_FLAGS();

	AfraidOfTorchKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(UBTService_UpdateTorchFear, AfraidOfTorchKey));
	AfraidOfTorchKey.SelectedKeyName = AIBlackboard::AfraidOfTorch;
}

void UBTService_UpdateTorchFear::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	AAIController* Controller = OwnerComp.GetAIOwner();
	APawn* Self = Controller ? Controller->GetPawn() : nullptr;
	if (!BlackboardComp || !Self)
	{
		return;
	}

	bool bAfraid = false;

	if (const AMyCharacter* Player = Cast<AMyCharacter>(UGameplayStatics::GetPlayerCharacter(Self, 0)))
	{
		if (Player->bTorchOn)
		{
			FVector LightLocation = Player->GetActorLocation();
			if (Player->TorchLight)
			{
				LightLocation = Player->TorchLight->GetComponentLocation();
			}

			const float Distance = FVector::Dist(Self->GetActorLocation(), LightLocation);
			const float Radius = Player->GetTorchAffectRadius();
			bAfraid = Radius > 0.0f && Distance < Radius;
		}
	}

	BlackboardComp->SetValueAsBool(AfraidOfTorchKey.SelectedKeyName, bAfraid);
}
