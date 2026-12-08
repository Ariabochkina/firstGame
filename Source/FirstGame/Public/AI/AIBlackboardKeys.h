#pragma once

#include "CoreMinimal.h"

namespace AIBlackboard
{
	inline const FName TargetActor(TEXT("TargetActor"));
	inline const FName SuspectActor(TEXT("SuspectActor"));
	inline const FName HomeLocation(TEXT("HomeLocation"));
	inline const FName MoveLocation(TEXT("MoveLocation"));
	/** True while player torch is on and close — BT waits in place (see orange MID). */
	inline const FName AfraidOfTorch(TEXT("AfraidOfTorch"));
}
