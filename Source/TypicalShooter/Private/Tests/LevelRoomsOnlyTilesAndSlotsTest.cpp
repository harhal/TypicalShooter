// The rule of a level's content (BossArena R7f): everything the builder puts on a level is a tile or stands in a slot of a tile, on
// the run's own levels. Parts of a structure tile, parts of a thing that stands in a slot (a station's tray, which it owns) and rewards at a tile's reward point are fine; enemies and what fights leave, the sky and beams are no part of it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStructures.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "Tests/RunBuildTestFixture.h"
#include "Tests/RunContentTestFixture.h"

namespace LevelRoomsOnlyTilesAndSlotsTest
{
	/** It has something to be seen, even if it is hidden for now. */
	bool HasLook(const AActor& Actor)
	{
		for (const UMeshComponent* Mesh : TInlineComponentArray<UMeshComponent*>(&Actor))
		{
			const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Mesh);
			const USkeletalMeshComponent* Skeletal = Cast<USkeletalMeshComponent>(Mesh);
			if ((Static && Static->GetStaticMesh()) || (Skeletal && Skeletal->GetSkeletalMeshAsset()))
			{
				return true;
			}
		}
		return false;
	}

	/** Places of the T components of the level's tiles. */
	template <class T>
	TArray<FVector> FindPlaces(const UWorld& World)
	{
		TArray<FVector> Places;
		for (TActorIterator<ALevelTileActor> It(&World); It; ++It)
		{
			for (const T* Point : TInlineComponentArray<T*>(*It))
			{
				Places.Add(Point->GetComponentLocation());
			}
		}
		return Places;
	}

	/** Places of the parts of the structure tiles. */
	TArray<FVector> FindStructureParts(const ALevelRoomsBuilder& Builder)
	{
		TArray<FVector> Places;
		for (const FLevelStructurePlacement& Placement : Builder.GetStructurePlacements())
		{
			for (const FLevelStructurePartPlacement& Part : Builder.GetStructures()[Placement.Structure]->PlaceParts(Placement.Anchor, Placement.Rotation))
			{
				Places.Add(ALevelStructureTileActor::GetPartTransform(Part, Builder.GetGeometry()).GetLocation());
			}
		}
		return Places;
	}

	bool IsAtOne(const TArray<FVector>& Places, const AActor& Actor)
	{
		return Places.ContainsByPredicate([&Actor](const FVector& Place) { return Place.Equals(Actor.GetActorLocation(), 1.0); });
	}

	/** It stands in one of Slots itself or belongs to something that does. */
	bool IsInSlot(const TArray<FVector>& Slots, const AActor& Actor)
	{
		return IsAtOne(Slots, Actor) || (Actor.GetOwner() && IsAtOne(Slots, *Actor.GetOwner()));
	}

	/** What of the level is neither a tile nor in a place of one. */
	TArray<const AActor*> FindLoose(const ALevelRoomsBuilder& Builder)
	{
		const UWorld& World = *Builder.GetWorld();
		TArray<FVector> Slots = FindPlaces<ULevelSlotComponent>(World);
		Slots.Append(FindStructureParts(Builder));
		const TArray<FVector> Rewards = FindPlaces<ULevelRewardPointComponent>(World);
		TArray<const AActor*> Loose;
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			const bool bPartOfLevel = It->IsA<ALevelTileActor>() || *It == &Builder || IsInSlot(Slots, **It) || (It->IsA<AItemsContainer>() && IsAtOne(Rewards, **It));
			if (!bPartOfLevel && HasLook(**It))
			{
				Loose.Add(*It);
			}
		}
		return Loose;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsOnlyTilesAndSlotsTest, "TypicalShooter.LevelRooms.OnlyTilesAndSlots", RunBuildTest::Flags)
bool FLevelRoomsOnlyTilesAndSlotsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsOnlyTilesAndSlotsTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	for (const int32 Seed : {1, 2, 3, 4})
	{
		const ShootingTest::FWorldFixture Fixture(true);
		const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, Run, nullptr, Seed);
		if (!TestTrue(FString::Printf(TEXT("Seed %d: a level with slots"), Seed), Builder->GetPieces().Num() > 0 && !FindPlaces<ULevelSlotComponent>(*Fixture.World).IsEmpty()))
		{
			return false;
		}
		for (const AActor* Actor : FindLoose(*Builder))
		{
			AddError(FString::Printf(TEXT("Seed %d: %s stands on the level at %s, neither a tile nor in a slot of one"), Seed, *Actor->GetName(), *Actor->GetActorLocation().ToCompactString()));
		}
	}
	return true;
}

#endif
