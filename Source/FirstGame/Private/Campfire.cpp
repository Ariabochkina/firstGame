#include "Campfire.h"

#include "MyCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "NavAreas/NavArea_Obstacle.h"
#include "NavModifierComponent.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

TArray<TWeakObjectPtr<ACampfire>> ACampfire::ActiveCampfires;

ACampfire::ACampfire()
{
	PrimaryActorTick.bCanEverTick = false;

	SafeZone = CreateDefaultSubobject<USphereComponent>(TEXT("SafeZone"));
	SetRootComponent(SafeZone);
	SafeZone->InitSphereRadius(SafeLightRadius);
	SafeZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SafeZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	SafeZone->SetGenerateOverlapEvents(false);
	SafeZone->ShapeColor = FColor(255, 140, 40);
	SafeZone->SetLineThickness(2.0f);
	SafeZone->bDrawOnlyIfSelected = true;
	SafeZone->SetCanEverAffectNavigation(true);

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(SafeZone);
	FireLight->SetIntensity(0.0f);
	FireLight->SetAttenuationRadius(SafeLightRadius);
	FireLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.15f));
	FireLight->SetMobility(EComponentMobility::Movable);
	FireLight->SetVisibility(false);

	NavModifier = CreateDefaultSubobject<UNavModifierComponent>(TEXT("NavModifier"));
	NavModifier->SetAreaClass(UNavArea_Obstacle::StaticClass());
	NavModifier->FailsafeExtent = FVector(SafeLightRadius);
}

void ACampfire::ApplySafeRadiusToComponents()
{
	const float Radius = FMath::Max(SafeLightRadius, 50.0f);

	if (SafeZone)
	{
		SafeZone->SetSphereRadius(Radius);
	}

	if (FireLight)
	{
		FireLight->SetAttenuationRadius(Radius);
	}

	if (NavModifier)
	{
		NavModifier->FailsafeExtent = FVector(Radius);
		NavModifier->SetAreaClass(UNavArea_Obstacle::StaticClass());
	}
}

void ACampfire::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySafeRadiusToComponents();
}

#if WITH_EDITOR
void ACampfire::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ACampfire, SafeLightRadius))
	{
		ApplySafeRadiusToComponents();
	}
}
#endif

void ACampfire::BeginPlay()
{
	Super::BeginPlay();

	ApplySafeRadiusToComponents();

	ActiveCampfires.AddUnique(this);
	BindToPlayer();

	if (UWorld* World = GetWorld())
	{
		FTimerHandle BindRetryHandle;
		World->GetTimerManager().SetTimer(
			BindRetryHandle,
			this,
			&ACampfire::BindToPlayer,
			0.5f,
			false);
	}
}

void ACampfire::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromPlayer();
	ActiveCampfires.RemoveAll([this](const TWeakObjectPtr<ACampfire>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == this;
	});
	Super::EndPlay(EndPlayReason);
}

void ACampfire::BindToPlayer()
{
	UnbindFromPlayer();

	if (AMyCharacter* Player = Cast<AMyCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		BoundPlayer = Player;
		Player->OnInteract.AddDynamic(this, &ACampfire::HandlePlayerInteract);
	}
}

void ACampfire::UnbindFromPlayer()
{
	if (AMyCharacter* Player = BoundPlayer.Get())
	{
		Player->OnInteract.RemoveDynamic(this, &ACampfire::HandlePlayerInteract);
	}
	BoundPlayer.Reset();
}

void ACampfire::HandlePlayerInteract()
{
	AMyCharacter* Player = BoundPlayer.Get();
	if (!Player)
	{
		BindToPlayer();
		Player = BoundPlayer.Get();
		if (!Player)
		{
			return;
		}
	}

	const float Distance = FVector::Dist(Player->GetActorLocation(), GetActorLocation());
	if (Distance > InteractRadius)
	{
		return;
	}

	Player->RefillTorchFuel(FuelRefillAmount);
}

bool ACampfire::IsLocationInAnySafeLight(const UWorld* World, const FVector& Location, float Margin)
{
	if (!World)
	{
		return false;
	}

	for (const TWeakObjectPtr<ACampfire>& WeakCampfire : ActiveCampfires)
	{
		const ACampfire* Campfire = WeakCampfire.Get();
		if (!Campfire || Campfire->GetWorld() != World)
		{
			continue;
		}

		const float Radius = FMath::Max(Campfire->SafeLightRadius + Margin, 1.0f);
		if (FVector::DistSquared(Location, Campfire->GetActorLocation()) <= FMath::Square(Radius))
		{
			return true;
		}
	}

	return false;
}

bool ACampfire::IsActorInAnyInteractRange(const UWorld* World, const AActor* Actor)
{
	if (!World || !Actor)
	{
		return false;
	}

	const FVector Location = Actor->GetActorLocation();
	for (const TWeakObjectPtr<ACampfire>& WeakCampfire : ActiveCampfires)
	{
		const ACampfire* Campfire = WeakCampfire.Get();
		if (!Campfire || Campfire->GetWorld() != World)
		{
			continue;
		}

		const float Radius = FMath::Max(Campfire->InteractRadius, 1.0f);
		if (FVector::DistSquared(Location, Campfire->GetActorLocation()) <= FMath::Square(Radius))
		{
			return true;
		}
	}

	return false;
}

bool ACampfire::FindSafeNavPointNear(
	UWorld* World,
	const FVector& Origin,
	float SearchRadius,
	FVector& OutLocation,
	float Margin)
{
	UNavigationSystemV1* NavSys = World ? UNavigationSystemV1::GetCurrent(World) : nullptr;
	if (!NavSys)
	{
		return false;
	}

	for (int32 Attempt = 0; Attempt < 24; ++Attempt)
	{
		FNavLocation Result;
		if (!NavSys->GetRandomReachablePointInRadius(Origin, FMath::Max(SearchRadius, 100.0f), Result))
		{
			continue;
		}

		if (!IsLocationInAnySafeLight(World, Result.Location, Margin))
		{
			OutLocation = Result.Location;
			return true;
		}
	}

	return false;
}
