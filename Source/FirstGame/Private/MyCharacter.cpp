// Fill out your copyright notice in the Description page of Project Settings.


#include "MyCharacter.h"
#include "InputAction.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "Engine/Engine.h"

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
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Yellow,
			FString::Printf(TEXT("Stamina: %.0f / %.0f"), Stamina, MaxStamina));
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

void AMyCharacter::Interact()
{
	OnInteract.Broadcast();
}

void AMyCharacter::ToggleTorch()
{
	SetTorchOn(!bTorchOn);
}

void AMyCharacter::SetTorchOn(bool bOn)
{
	bTorchOn = bOn;

	if (TorchLight)
	{
		TorchLight->SetVisibility(bTorchOn);
		TorchLight->SetIntensity(bTorchOn ? TorchLightIntensity : 0.0f);
		TorchLight->SetAttenuationRadius(TorchLightRadius);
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
}
