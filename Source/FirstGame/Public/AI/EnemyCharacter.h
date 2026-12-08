#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

class UBehaviorTree;
class UTextRenderComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UNiagaraSystem;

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	bool bShowHealthText = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material", meta = (ClampMin = "0.1"))
	float LightExposureWarmSpeed = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Material", meta = (ClampMin = "0.1"))
	float LightExposureCoolSpeed = 0.9f;

	UPROPERTY(BlueprintReadOnly, Category = "Ghost|Material")
	float LightExposure = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ghost|Material")
	float HurtAmount = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ghost|Material")
	float DissolveAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Exile", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ghost|Exile")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Exile", meta = (ClampMin = "50.0"))
	float ExileDamageRadius = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Exile", meta = (ClampMin = "0.0"))
	float TorchDamagePerSecond = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Exile", meta = (ClampMin = "0.1"))
	float DissolveDuration = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ghost|Exile")
	TObjectPtr<UNiagaraSystem> ExileBurstEffect;

	void SetStateText(const FString& Text);

protected:
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> GhostMIDs;

	bool bIsDissolving = false;
	float DissolveElapsed = 0.0f;
	FString CachedStateLabel;

	void UpdateGhostLightExposure(float DeltaTime);
	void UpdateExileFromTorch(float DeltaTime);
	void StartDissolve();
	void ApplyGhostMaterialParams() const;
	void RefreshOverheadText();
};
