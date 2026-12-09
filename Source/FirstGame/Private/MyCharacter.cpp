#include "MyCharacter.h"
#include "Campfire.h"
#include "InputAction.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "Engine/Engine.h"

namespace
{
	constexpr int32 ToastMessageKey = 0;
	constexpr int32 StaminaMessageKey = 1;
	constexpr int32 FuelMessageKey = 2;
}

AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	TorchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchMesh"));
	TorchMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
	TorchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TorchMesh->SetCastShadow(false);
	TorchMesh->SetRelativeLocation(FVector(8.0f, 4.0f, 0.0f));
	TorchMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 90.0f));
	TorchMesh->SetRelativeScale3D(FVector(0.55f));

	TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
	TorchLight->SetupAttachment(TorchMesh);
	TorchLight->SetRelativeLocation(FVector(0.0f, 0.0f, 25.0f));
	TorchLight->SetIntensity(TorchLightIntensity);
	TorchLight->SetAttenuationRadius(TorchLightRadius);
	TorchLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.12f));
	TorchLight->SetCastShadows(true);
	TorchLight->SetVisibility(false);
	TorchLight->SetMobility(EComponentMobility::Movable);

	TorchFire = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TorchFire"));
	TorchFire->SetupAttachment(TorchMesh);
	TorchFire->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
	TorchFire->SetAutoActivate(false);
	TorchFire->SetVisibility(false);
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();
	WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	Stamina = MaxStamina;
	TorchFuel = MaxTorchFuel;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(false);
	}

	SetTorchOn(false);
}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const bool bIsMoving = GetVelocity().SizeSquared2D() > 1.0f;

	if (bIsSprinting && bIsMoving)
	{
		Stamina = FMath::Max(0.0f, Stamina - StaminaDrainRate * DeltaTime);

		if (Stamina <= 0.0f)
		{
			StopSprint();
		}
	}
	else
	{
		Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenRate * DeltaTime);
	}

	if (bTorchOn)
	{
		TorchFuel = FMath::Max(0.0f, TorchFuel - TorchFuelDrainRate * DeltaTime);
		UpdateTorchVisualsFromFuel();

		if (TorchFuel <= 0.0f)
		{
			SetTorchOn(false);
			ShowToast(TEXT("Torch is out of fuel"), FColor(255, 90, 160));
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(StaminaMessageKey, 0.0f, FColor::Yellow,
			FString::Printf(TEXT("Stamina: %.0f / %.0f"), Stamina, MaxStamina));
		GEngine->AddOnScreenDebugMessage(FuelMessageKey, 0.0f, FColor::Orange,
			FString::Printf(TEXT("Torch Fuel: %.0f / %.0f"), TorchFuel, MaxTorchFuel));
	}
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInput)
	{
		if (SprintAction)
		{
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AMyCharacter::StartSprint);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMyCharacter::StopSprint);
		}
		if (InteractAction)
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AMyCharacter::Interact);
		}
		if (TorchAction)
		{
			EnhancedInput->BindAction(TorchAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleTorch);
		}
	}
}

void AMyCharacter::StartSprint()
{
	if (Stamina < MinStaminaToSprint)
	{
		return;
	}
	bIsSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AMyCharacter::StopSprint()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AMyCharacter::ShowToast(const FString& Message, const FColor& Color)
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(ToastMessageKey, 2.0f, Color, Message);
	}
}

float AMyCharacter::GetTorchAffectRadius() const
{
	if (!bTorchOn || !TorchLight)
	{
		return 0.0f;
	}

	return FMath::Max(TorchLight->AttenuationRadius, 1.0f);
}

void AMyCharacter::Interact()
{
	OnInteract.Broadcast();

	if (!ACampfire::IsActorInAnyInteractRange(GetWorld(), this))
	{
		ShowToast(TEXT("Get closer to a campfire to refuel"), FColor(120, 220, 255));
	}
}

void AMyCharacter::ToggleTorch()
{
	if (!bTorchOn && TorchFuel <= 0.0f)
	{
		ShowToast(TEXT("Torch is out of fuel"), FColor(255, 90, 160));
		return;
	}

	SetTorchOn(!bTorchOn);
}

void AMyCharacter::SetTorchOn(bool bOn)
{
	bTorchOn = bOn && TorchFuel > 0.0f;

	if (TorchLight)
	{
		TorchLight->SetVisibility(bTorchOn);
	}

	if (TorchFire)
	{
		TorchFire->SetHiddenInGame(!bTorchOn);
		TorchFire->SetVisibility(bTorchOn, true);
		if (bTorchOn)
		{
			TorchFire->Activate(true);
			TorchFire->SetActive(true, true);
		}
		else
		{
			TorchFire->Deactivate();
			TorchFire->SetActive(false, true);
		}
	}

	UpdateTorchVisualsFromFuel();
}

void AMyCharacter::RefillTorchFuel(float Amount)
{
	TorchFuel = FMath::Clamp(TorchFuel + Amount, 0.0f, MaxTorchFuel);
	UpdateTorchVisualsFromFuel();
	ShowToast(TEXT("Torch refueled at campfire"), FColor(120, 255, 140));
}

void AMyCharacter::UpdateTorchVisualsFromFuel()
{
	const float FuelAlpha = MaxTorchFuel > 0.0f ? (TorchFuel / MaxTorchFuel) : 0.0f;
	const float Shaped = FMath::Pow(FuelAlpha, 2.2f);
	const float VisualScale = FMath::Lerp(MinTorchFuelVisualScale, 1.0f, Shaped);

	if (TorchLight)
	{
		if (bTorchOn)
		{
			TorchLight->SetIntensity(TorchLightIntensity * VisualScale);
			TorchLight->SetAttenuationRadius(TorchLightRadius * FMath::Lerp(0.28f, 1.0f, Shaped));
			TorchLight->SetLightColor(FLinearColor::LerpUsingHSV(
				FLinearColor(1.0f, 0.12f, 0.02f),
				FLinearColor(1.0f, 0.45f, 0.12f),
				Shaped));
		}
		else
		{
			TorchLight->SetIntensity(0.0f);
		}
	}

	if (TorchFire)
	{
		const float FlameScale = bTorchOn ? FMath::Lerp(0.2f, 1.0f, Shaped) : 1.0f;
		TorchFire->SetRelativeScale3D(FVector(FlameScale));
	}
}
