#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Campfire.generated.h"

class AMyCharacter;
class USphereComponent;
class UCapsuleComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class FIRSTGAME_API ACampfire : public AActor
{
	GENERATED_BODY()

public:
	ACampfire();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<USphereComponent> SafeZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UCapsuleComponent> NavBlock;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UPointLightComponent> FireLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire", meta = (ClampMin = "50.0"))
	float SafeLightRadius = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire", meta = (ClampMin = "50.0"))
	float InteractRadius = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire", meta = (ClampMin = "0.0"))
	float FuelRefillAmount = 100.0f;

	static constexpr float AIAvoidMargin = 200.0f;

	static bool IsLocationInAnySafeLight(const UWorld* World, const FVector& Location, float Margin = 0.0f);
	static bool IsActorInAnyInteractRange(const UWorld* World, const AActor* Actor);
	static bool FindSafeNavPointNear(
		UWorld* World,
		const FVector& Origin,
		float SearchRadius,
		FVector& OutLocation,
		float Margin = AIAvoidMargin);
	static bool FindEscapeFromSafeLight(UWorld* World, const FVector& FromLocation, FVector& OutLocation);

protected:
	UFUNCTION()
	void HandlePlayerInteract();

	void BindToPlayer();
	void UnbindFromPlayer();
	void ApplySafeRadiusToComponents();

	UPROPERTY()
	TWeakObjectPtr<AMyCharacter> BoundPlayer;

	static TArray<TWeakObjectPtr<ACampfire>> ActiveCampfires;
};
