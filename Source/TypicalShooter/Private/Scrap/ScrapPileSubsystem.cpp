#include "Scrap/ScrapPileSubsystem.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapSettings.h"

AScrapPile* UScrapPileSubsystem::Leave(const TSubclassOf<AScrapPile> Class, const FVector& From, const double Yaw)
{
	UWorld& World = GetWorldRef();
	const UScrapSettings& Settings = *GetDefault<UScrapSettings>();
	FHitResult Floor;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(ScrapFloor), false);
	const FVector Under = From - Settings.FloorReach * FVector::UpVector;
	if (!Class || Settings.MaxPiles <= 0 || World.GetNetMode() == NM_Client
		|| !World.LineTraceSingleByObjectType(Floor, From, Under, FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Floor.bStartPenetrating)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Lies along a slope, its front where the robot's was.
	const FRotator Lying = FRotationMatrix::MakeFromZX(Floor.ImpactNormal, FRotator(0.0, Yaw, 0.0).Vector()).Rotator();
	AScrapPile* Pile = World.SpawnActor<AScrapPile>(Class, Floor.ImpactPoint, Lying, Params);
	if (Pile)
	{
		Piles.Add(Pile);
		RemoveOldest(Settings.MaxPiles);
	}
	return Pile;
}

TArray<AScrapPile*> UScrapPileSubsystem::GetPiles() const
{
	TArray<AScrapPile*> Lying;
	for (AScrapPile* Pile : Piles)
	{
		if (IsValid(Pile))
		{
			Lying.Add(Pile);
		}
	}
	return Lying;
}

void UScrapPileSubsystem::RemoveOldest(const int32 MaxPiles)
{
	Piles.RemoveAll([](const AScrapPile* Pile) { return !IsValid(Pile); });
	while (Piles.Num() > MaxPiles)
	{
		Piles[0]->Destroy();
		Piles.RemoveAt(0);
	}
}
