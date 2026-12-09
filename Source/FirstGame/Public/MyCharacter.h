#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class UInputAction;
class UStaticMeshComponent;
class UPointLightComponent;
class UNiagaraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractSignature);

UCLASS()
class FIRSTGAME_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* SprintAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* InteractAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* TorchAction = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
	TObjectPtr<UStaticMeshComponent> TorchMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
	TObjectPtr<UPointLightComponent> TorchLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
	TObjectPtr<UNiagaraComponent> TorchFire;

	UPROPERTY(BlueprintReadOnly, Category = "Torch")
	bool bTorchOn = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch", meta = (ClampMin = "0.0"))
	float TorchLightIntensity = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch", meta = (ClampMin = "0.0"))
	float TorchLightRadius = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch|Fuel", meta = (ClampMin = "1.0"))
	float MaxTorchFuel = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Torch|Fuel")
	float TorchFuel = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch|Fuel", meta = (ClampMin = "0.0"))
	float TorchFuelDrainRate = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Torch|Fuel", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float MinTorchFuelVisualScale = 0.25f;

	UPROPERTY(BlueprintReadOnly)
	bool bIsSprinting = false;

	void StartSprint();
	void StopSprint();
	void Interact();
	void ToggleTorch();
	void SetTorchOn(bool bOn);
	void RefillTorchFuel(float Amount);
	void UpdateTorchVisualsFromFuel();
	void ShowToast(const FString& Message, const FColor& Color);
	float GetTorchAffectRadius() const;

	UPROPERTY(BlueprintAssignable)
	FOnInteractSignature OnInteract;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float SprintSpeed = 1000.0f;

	float WalkSpeed = 500.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stamina")
	float Stamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float MaxStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float StaminaDrainRate = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float StaminaRegenRate = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float MinStaminaToSprint = 10.0f;
};
