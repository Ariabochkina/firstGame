#include "AI/EnemyCharacter.h"

#include "AI/EnemyAIController.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MyCharacter.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 200.0f;

	StateText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StateText"));
	StateText->SetupAttachment(GetCapsuleComponent());
	StateText->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	StateText->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
	StateText->SetHorizontalAlignment(EHTA_Center);
	StateText->SetVerticalAlignment(EVRTA_TextCenter);
	StateText->SetWorldSize(56.0f);
	StateText->SetTextRenderColor(FColor::Yellow);
	StateText->SetText(FText::GetEmpty());
	StateText->SetHiddenInGame(true);
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	HurtAmount = 0.0f;
	DissolveAmount = 0.0f;
	bIsDissolving = false;
	DissolveElapsed = 0.0f;

	GhostMIDs.Reset();

	auto AddMIDsFromMesh = [this](UMeshComponent* MeshComp)
	{
		if (!MeshComp)
		{
			return;
		}

		const int32 NumMaterials = MeshComp->GetNumMaterials();
		for (int32 Index = 0; Index < NumMaterials; ++Index)
		{
			UMaterialInstanceDynamic* MID = nullptr;
			if (GhostMaterial && MeshComp == GetMesh())
			{
				MID = MeshComp->CreateDynamicMaterialInstance(Index, GhostMaterial);
			}
			else
			{
				MID = MeshComp->CreateAndSetMaterialInstanceDynamic(Index);
			}

			if (MID)
			{
				GhostMIDs.Add(MID);
			}
		}
	};

	AddMIDsFromMesh(GetMesh());

	TArray<UStaticMeshComponent*> StaticMeshes;
	GetComponents<UStaticMeshComponent>(StaticMeshes);
	for (UStaticMeshComponent* StaticMesh : StaticMeshes)
	{
		if (StaticMesh && StaticMesh->GetFName() == TEXT("AuraMesh"))
		{
			StaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			AddMIDsFromMesh(StaticMesh);
			break;
		}
	}

	ApplyGhostMaterialParams();
	RefreshOverheadText();
}

void AEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GhostMIDs.Reset();
	Super::EndPlay(EndPlayReason);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDissolving)
	{
		DissolveElapsed += DeltaTime;
		const float Duration = FMath::Max(DissolveDuration, 0.1f);
		DissolveAmount = FMath::Clamp(DissolveElapsed / Duration, 0.0f, 1.0f);
		ApplyGhostMaterialParams();

		if (DissolveAmount >= 1.0f)
		{
			Destroy();
		}
		return;
	}

	UpdateExileFromTorch(DeltaTime);
	UpdateGhostLightExposure(DeltaTime);
	ApplyGhostMaterialParams();
	RefreshOverheadText();
}

void AEnemyCharacter::SetStateText(const FString& Text)
{
	CachedStateLabel = Text;
	RefreshOverheadText();
}

void AEnemyCharacter::RefreshOverheadText()
{
	if (!StateText)
	{
		return;
	}

	FString Display;
	if (bShowStateText && !CachedStateLabel.IsEmpty())
	{
		Display = CachedStateLabel;
	}
	if (bShowHealthText)
	{
		if (!Display.IsEmpty())
		{
			Display += TEXT(" ");
		}
		Display += FString::Printf(TEXT("HP:%.0f"), Health);
	}

	StateText->SetText(FText::FromString(Display));
	StateText->SetHiddenInGame(Display.IsEmpty());

	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector ToCamera = ViewLocation - StateText->GetComponentLocation();
		StateText->SetWorldRotation(FRotationMatrix::MakeFromX(ToCamera).Rotator());
	}
}

void AEnemyCharacter::ApplyGhostMaterialParams() const
{
	for (const TWeakObjectPtr<UMaterialInstanceDynamic>& WeakMID : GhostMIDs)
	{
		if (UMaterialInstanceDynamic* MID = WeakMID.Get())
		{
			MID->SetScalarParameterValue(TEXT("LightExposure"), LightExposure);
			MID->SetScalarParameterValue(TEXT("HurtAmount"), HurtAmount);
			MID->SetScalarParameterValue(TEXT("DissolveAmount"), DissolveAmount);
		}
	}
}

void AEnemyCharacter::UpdateGhostLightExposure(float DeltaTime)
{
	float TargetExposure = 0.0f;

	if (const AMyCharacter* Player = Cast<AMyCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (Player->bTorchOn)
		{
			FVector LightLocation = Player->GetActorLocation();
			if (Player->TorchLight)
			{
				LightLocation = Player->TorchLight->GetComponentLocation();
			}

			const float Distance = FVector::Dist(GetActorLocation(), LightLocation);
			const float Radius = Player->GetTorchAffectRadius();

			if (Radius > 0.0f && Distance < Radius)
			{
				const float Normalized = 1.0f - (Distance / Radius);
				TargetExposure = FMath::Clamp(Normalized, 0.0f, 1.0f);
			}
		}
	}

	TargetExposure *= FMath::Clamp(1.0f - HurtAmount, 0.0f, 1.0f);

	const float InterpSpeed = (TargetExposure > LightExposure) ? LightExposureWarmSpeed : LightExposureCoolSpeed;
	LightExposure = FMath::FInterpTo(LightExposure, TargetExposure, DeltaTime, InterpSpeed);
}

void AEnemyCharacter::UpdateExileFromTorch(float DeltaTime)
{
	if (Health <= 0.0f)
	{
		return;
	}

	const AMyCharacter* Player = Cast<AMyCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player || !Player->bTorchOn)
	{
		return;
	}

	FVector LightLocation = Player->GetActorLocation();
	if (Player->TorchLight)
	{
		LightLocation = Player->TorchLight->GetComponentLocation();
	}

	const float Distance = FVector::Dist(GetActorLocation(), LightLocation);
	if (Distance >= ExileDamageRadius)
	{
		return;
	}

	const float Falloff = 1.0f - (Distance / FMath::Max(ExileDamageRadius, 1.0f));
	const float Damage = TorchDamagePerSecond * FMath::Clamp(Falloff, 0.35f, 1.0f) * DeltaTime;
	Health = FMath::Max(0.0f, Health - Damage);

	HurtAmount = 1.0f - (Health / FMath::Max(MaxHealth, 1.0f));

	if (Health <= 0.0f)
	{
		StartDissolve();
	}
}

void AEnemyCharacter::StartDissolve()
{
	if (bIsDissolving)
	{
		return;
	}

	bIsDissolving = true;
	DissolveElapsed = 0.0f;
	DissolveAmount = 0.0f;
	HurtAmount = 1.0f;
	Health = 0.0f;

	CachedStateLabel.Reset();
	if (StateText)
	{
		StateText->SetText(FText::GetEmpty());
		StateText->SetHiddenInGame(true);
	}

	TArray<UStaticMeshComponent*> StaticMeshes;
	GetComponents<UStaticMeshComponent>(StaticMeshes);
	for (UStaticMeshComponent* StaticMesh : StaticMeshes)
	{
		if (StaticMesh && StaticMesh->GetFName() == TEXT("AuraMesh"))
		{
			StaticMesh->SetVisibility(false, true);
			StaticMesh->SetHiddenInGame(true, true);
			break;
		}
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Exiled by torch"));
		}
	}

	if (ExileBurstEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			ExileBurstEffect,
			GetActorLocation() + FVector(0.0f, 0.0f, 50.0f),
			GetActorRotation());
	}

	ApplyGhostMaterialParams();
}
