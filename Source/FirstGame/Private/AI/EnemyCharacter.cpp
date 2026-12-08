#include "AI/EnemyCharacter.h"

#include "AI/EnemyAIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MyCharacter.h"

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
	StateText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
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

	// Optional aura sphere from BP_Enemy (component name AuraMesh) — same LightExposure as the body.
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
}

void AEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GhostMIDs.Reset();
	Super::EndPlay(EndPlayReason);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateGhostLightExposure(DeltaTime);
}

void AEnemyCharacter::SetStateText(const FString& Text)
{
	if (!StateText)
	{
		return;
	}

	StateText->SetText(FText::FromString(Text));
	StateText->SetHiddenInGame(!bShowStateText || Text.IsEmpty());
}

void AEnemyCharacter::ApplyGhostMaterialParams() const
{
	for (const TWeakObjectPtr<UMaterialInstanceDynamic>& WeakMID : GhostMIDs)
	{
		if (UMaterialInstanceDynamic* MID = WeakMID.Get())
		{
			MID->SetScalarParameterValue(TEXT("LightExposure"), LightExposure);
			MID->SetScalarParameterValue(TEXT("HurtAmount"), 0.0f);
			MID->SetScalarParameterValue(TEXT("DissolveAmount"), 0.0f);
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
			const float Radius = FMath::Max(Player->TorchLightRadius, 1.0f);

			if (Distance < Radius)
			{
				// Linear falloff so the effect reads clearly at mid-range (not only point-blank).
				const float Normalized = 1.0f - (Distance / Radius);
				TargetExposure = FMath::Clamp(Normalized, 0.0f, 1.0f);
			}
		}
	}

	const float InterpSpeed = (TargetExposure > LightExposure) ? LightExposureWarmSpeed : LightExposureCoolSpeed;
	LightExposure = FMath::FInterpTo(LightExposure, TargetExposure, DeltaTime, InterpSpeed);
	ApplyGhostMaterialParams();
}
