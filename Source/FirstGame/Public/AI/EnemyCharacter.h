#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class UBehaviorTree;
class UTextRenderComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class FIRSTGAME_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0.0"))
	float SightRadius = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0.0"))
	float LoseSightRadius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SightAngleDegrees = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Suspicion", meta = (ClampMin = "0.0"))
	float SuspicionRange = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Suspicion", meta = (ClampMin = "0.0"))
	float SuspicionMinDistance = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Suspicion", meta = (ClampMin = "0.0"))
	float SuspicionMinRadius = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Suspicion", meta = (ClampMin = "0.0"))
	float SuspicionMaxRadius = 1000.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UTextRenderComponent> StateText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	bool bShowStateText = true;

	/** Optional override applied to every mesh material slot. If empty, MID is created from each slot's current material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	/** How fast the ghost warms when entering torch light (lower = longer fade-in). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material", meta = (ClampMin = "0.1"))
	float LightExposureWarmSpeed = 1.8f;

	/** How fast it cools back to blue after the torch is off / you leave (lower = longer fade-out). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material", meta = (ClampMin = "0.1"))
	float LightExposureCoolSpeed = 0.9f;

	/**
	 * 0 = calm in the dark, 1 = fully inside torch light.
	 * M_Ghost should use this to warm the color and raise transparency (ghost thins in firelight).
	 * Stage 5 will add HurtAmount / DissolveAmount on the same MID.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Ghost|Material")
	float LightExposure = 0.0f;

	void SetStateText(const FString& Text);

protected:
	/** Weak refs — avoid destructor crash when MIDs are already torn down with the mesh. */
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> GhostMIDs;

	void UpdateGhostLightExposure(float DeltaTime);
	void ApplyGhostMaterialParams() const;
};
