#include "Blood/BloodPuddleSubsystem.h"

#include "Blood/BloodPuddle.h"
#include "Blood/BloodRules.h"
#include "Blood/BloodSettings.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Floor/FloorPouring.h"
#include "Floor/FloorSearch.h"

namespace BloodPuddleSubsystemPrivate
{
	/** The floor somewhere around, not behind a wall; the floor right under From if there is none. */
	FHitResult FindFloorAround(const UWorld& World, const FVector& From, const UBloodRules& Rules, const FHitResult& Under)
	{
		FHitResult Floor;
		return FloorSearch::FindAside(World, From, FVector(FMath::RandPointInCircle(Rules.ScatterDistance), 0.0), Rules.FloorReach, Floor) ? Floor : Under;
	}
}

bool UBloodPuddleSubsystem::Spill(const FVector& From, const float Portions)
{
	using namespace BloodPuddleSubsystemPrivate;
	const UWorld& World = GetWorldRef();
	const UBloodRules* Rules = UBloodSettings::GetRules();
	FHitResult Under;
	if (!Rules || !Rules->PuddleClass || World.GetNetMode() == NM_Client || !FloorSearch::Find(World, From, Rules->FloorReach, Under))
	{
		return false;
	}
	bool bPuddleNear = false;
	float Left = PourIntoPuddles(Under.ImpactPoint, Portions, Rules->MergeDistance, bPuddleNear);
	while (Left > UE_KINDA_SMALL_NUMBER)
	{
		const float Amount = FMath::Min(Left, 1.f);
		AddPuddle(bPuddleNear ? FindFloorAround(World, From, *Rules, Under) : Under, Amount, *Rules);
		bPuddleNear = true;
		Left -= Amount;
	}
	RemoveOldest(Rules->MaxPuddles);
	return true;
}

TArray<ABloodPuddle*> UBloodPuddleSubsystem::GetPuddles() const
{
	TArray<ABloodPuddle*> Lying;
	for (ABloodPuddle* Puddle : Puddles)
	{
		if (IsValid(Puddle))
		{
			Lying.Add(Puddle);
		}
	}
	return Lying;
}

float UBloodPuddleSubsystem::PourIntoPuddles(const FVector& At, const float Portions, const float MergeDistance, bool& bOutPuddleNear) const
{
	const TArray<ABloodPuddle*> Lying = GetPuddles();
	TArray<FloorPouring::FLying> Known;
	for (const ABloodPuddle* Puddle : Lying)
	{
		Known.Add({Puddle->GetActorLocation(), Puddle->GetPortions()});
	}
	const FloorPouring::FResult Poured = FloorPouring::Pour(Known, At, Portions, MergeDistance);
	for (int32 Index = 0; Index < Lying.Num(); ++Index)
	{
		if (Poured.Added[Index] > 0.f)
		{
			Lying[Index]->SetPortions(Lying[Index]->GetPortions() + Poured.Added[Index]);
		}
	}
	bOutPuddleNear = Poured.bSomeNear;
	return Poured.Left;
}

void UBloodPuddleSubsystem::AddPuddle(const FHitResult& Floor, const float Portions, const UBloodRules& Rules)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FRotator Lying = FRotationMatrix::MakeFromZ(Floor.ImpactNormal).Rotator();
	if (ABloodPuddle* Puddle = GetWorldRef().SpawnActor<ABloodPuddle>(Rules.PuddleClass, Floor.ImpactPoint, Lying, Params))
	{
		Puddle->SetPortions(Portions);
		Puddles.Add(Puddle);
	}
}

void UBloodPuddleSubsystem::RemoveOldest(const int32 MaxPuddles)
{
	Puddles.RemoveAll([](const ABloodPuddle* Puddle) { return !IsValid(Puddle); });
	while (Puddles.Num() > FMath::Max(0, MaxPuddles))
	{
		Puddles[0]->Destroy();
		Puddles.RemoveAt(0);
	}
}
