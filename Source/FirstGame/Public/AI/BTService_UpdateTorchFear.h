#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_UpdateTorchFear.generated.h"

UCLASS()
class FIRSTGAME_API UBTService_UpdateTorchFear : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_UpdateTorchFear();

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector AfraidOfTorchKey;

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
