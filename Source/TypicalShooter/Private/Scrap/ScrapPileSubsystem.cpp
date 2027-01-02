#include "Scrap/ScrapPileSubsystem.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Floor/FloorPouring.h"
#include "Floor/FloorSearch.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapSettings.h"
#include "ServerClock.h"

namespace ScrapPileSubsystemPrivate
{
	/** Lies along a slope, its front where the robot's was. */
	FRotator LieOn(const FHitResult& Floor, const double Yaw)
	{
		return FRotationMatrix::MakeFromZX(Floor.ImpactNormal, FRotator(0.0, Yaw, 0.0).Vector()).Rotator();
	}
}

bool UScrapPileSubsystem::FindFloor(const UWorld& World, const FVector& From, FHitResult& OutFloor)
{
	return FloorSearch::Find(World, From, GetDefault<UScrapSettings>()->FloorReach, OutFloor);
}

bool UScrapPileSubsystem::Leave(const float Amount, const FVector& From, const double Yaw)
{
	return LeaveHeaps(Amount, {From}, Yaw);
}

bool UScrapPileSubsystem::LeaveHeaps(const float Amount, const TConstArrayView<FVector> Places, const double Yaw)
{
	const TArray<AScrapPile*> Before = GetPiles();
	TArray<AScrapPile*> Own;
	bool bLeft = false;
	for (const FVector& Place : Places)
	{
		bLeft |= LeaveHeap(Amount / Places.Num(), Place, Yaw, Own);
		Own = GetPiles().FilterByPredicate([&Before](AScrapPile* Pile) { return !Before.Contains(Pile); });
	}
	RemoveOldest(GetDefault<UScrapSettings>()->MaxPiles);
	return bLeft;
}

bool UScrapPileSubsystem::LeaveHeap(const float Amount, const FVector& From, const double Yaw, const TConstArrayView<AScrapPile*> Own)
{
	const UWorld& World = GetWorldRef();
	const UScrapSettings& Settings = *GetDefault<UScrapSettings>();
	UClass* Class = Settings.PileClass.LoadSynchronous();
	FHitResult Under;
	if (!Class || Amount <= 0.f || World.GetNetMode() == NM_Client || !FindFloor(World, From, Under))
	{
		return false;
	}
	FScrapSource Source;
	Source.Location = Under.ImpactPoint;
	Source.Rotation = ScrapPileSubsystemPrivate::LieOn(Under, Yaw);
	Source.Time = ServerClock::Now(&World);
	float Left = FillPiles(Amount, Source);
	while (Left > UE_KINDA_SMALL_NUMBER)
	{
		const float Part = FMath::Min(Left, 1.f);
		AddPile(Class, FindFreeFloor(From, Yaw, Under, Own), Yaw, Part, Source);
		Source.Skipped += Part;
		Left -= Part;
	}
	return true;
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

float UScrapPileSubsystem::FillPiles(const float Amount, FScrapSource& Source) const
{
	const TArray<AScrapPile*> Lying = GetPiles();
	TArray<FloorPouring::FLying> Known;
	for (const AScrapPile* Pile : Lying)
	{
		Known.Add({Pile->GetActorLocation(), Pile->GetAmount()});
	}
	const FloorPouring::FResult Poured = FloorPouring::Pour(Known, Source.Location, Amount, GetDefault<UScrapSettings>()->MergeDistance);
	for (int32 Index = 0; Index < Lying.Num(); ++Index)
	{
		if (Poured.Added[Index] > 0.f)
		{
			Lying[Index]->Add(Poured.Added[Index], Source);
			Source.Skipped += Poured.Added[Index];
		}
	}
	return Poured.Left;
}

double UScrapPileSubsystem::FindRoom(const FVector& Place, const TConstArrayView<AScrapPile*> Own) const
{
	double Room = TNumericLimits<double>::Max();
	for (AScrapPile* Pile : GetPiles())
	{
		Room = Own.Contains(Pile) ? Room : FMath::Min(Room, FVector::Dist(Pile->GetActorLocation(), Place));
	}
	return Room;
}

FHitResult UScrapPileSubsystem::FindFreeFloor(const FVector& From, const double Yaw, const FHitResult& Under, const TConstArrayView<AScrapPile*> Own) const
{
	const UScrapSettings& Settings = *GetDefault<UScrapSettings>();
	if (FindRoom(Under.ImpactPoint, Own) >= Settings.FreeDistance)
	{
		return Under;
	}
	FHitResult Best = Under;
	double BestRoom = 0.0;
	for (int32 Try = 0; Try < Settings.ScatterTries; ++Try)
	{
		const FRotator Turn(0.0, Yaw + 360.0 * Try / Settings.ScatterTries, 0.0);
		FHitResult Floor;
		if (!FloorSearch::FindAside(GetWorldRef(), From, Settings.ScatterDistance * Turn.Vector(), Settings.FloorReach, Floor))
		{
			continue;
		}
		const double Room = FindRoom(Floor.ImpactPoint, Own);
		if (Room > BestRoom + UE_KINDA_SMALL_NUMBER)
		{
			BestRoom = Room;
			Best = Floor;
		}
	}
	return Best;
}

void UScrapPileSubsystem::AddPile(UClass* Class, const FHitResult& Floor, const double Yaw, const float Amount, const FScrapSource& Source)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AScrapPile* Pile = GetWorldRef().SpawnActor<AScrapPile>(Class, Floor.ImpactPoint, ScrapPileSubsystemPrivate::LieOn(Floor, Yaw), Params))
	{
		Pile->Add(Amount, Source);
		Piles.Add(Pile);
	}
}

void UScrapPileSubsystem::RemoveOldest(const int32 MaxPiles)
{
	Piles.RemoveAll([](const AScrapPile* Pile) { return !IsValid(Pile); });
	while (Piles.Num() > FMath::Max(0, MaxPiles))
	{
		Piles[0]->Destroy();
		Piles.RemoveAt(0);
	}
}
