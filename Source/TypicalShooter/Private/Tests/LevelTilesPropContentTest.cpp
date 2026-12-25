// The covers, pillars, shop offers, elevator cabs and exits of the run's styles (NoConstantsInCode R1-R3, R7e-R7h): put
// together in the blueprint, whose graph shows every kind of cover, a broken one, a sold offer, a ride and a sealed exit.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelExitTestContent.h"
#include "InventoryComponent.h"
#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "Misc/DataValidation.h"
#include "Shop/JunkItems.h"
#include "LevelGen/Rooms/LevelShopOffer.h"

namespace LevelTilesPropContentTest
{
	bool IsValidPrefab(UClass* Prefab)
	{
		FDataValidationContext Context;
		return Prefab->GetDefaultObject()->IsDataValid(Context) != EDataValidationResult::Invalid;
	}

	/** What is seen of it and stops a pawn. */
	FBox GetSolidBox(const AActor& Actor)
	{
		FBox Box(ForceInit);
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			if (Mesh->IsVisible() && Mesh->IsCollisionEnabled() && Mesh->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
			{
				Box += Mesh->Bounds.GetBox();
			}
		}
		return Box;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCoverContentTest, "TypicalShooter.LevelTiles.CoverContent", ShootingTest::Flags)
bool FLevelTilesCoverContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPropContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Cover);
	TestTrue(TEXT("The run's styles have covers"), Prefabs.Num() > 1);
	Prefabs.Append(RunContentTest::GetPrefabs(ELevelTileRole::Pillar));
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
		{
			continue;
		}
		TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
		for (const ELevelCoverKind Kind : {ELevelCoverKind::Full, ELevelCoverKind::DestructibleHalf, ELevelCoverKind::Pillar, ELevelCoverKind::Corner})
		{
			const FString Where = FString::Printf(TEXT("%s, kind %d"), *Name, static_cast<int32>(Kind));
			ALevelCover* Cover = Fixture.World->SpawnActorDeferred<ALevelCover>(Prefab, FTransform::Identity);
			Cover->SetKind(Kind);
			Cover->FinishSpawning(FTransform::Identity);
			const FBox Box = GetSolidBox(*Cover);
			TestTrue(Where + TEXT(": from the floor to its height"), FMath::IsNearlyZero(Box.Min.Z, 1.0) && FMath::IsNearlyEqual(Box.Max.Z, double(Cover->GetHeight()), 1.0));
			if (Cover->IsDestructible())
			{
				TestTrue(Where + TEXT(": broken, nothing is left"), Cover->Break() && !GetSolidBox(*Cover).IsValid);
			}
			Cover->Destroy();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesShopOfferContentTest, "TypicalShooter.LevelTiles.ShopOfferContent", ShootingTest::Flags)
bool FLevelTilesShopOfferContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPropContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<UClass*> Prefabs = RunContentTest::GetSlotPrefabs(ELevelSlotKind::ShopOffer);
	TestFalse(TEXT("The run's shops have offers"), Prefabs.IsEmpty());
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
		{
			continue;
		}
		TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
		ALevelShopOffer* Offer = Fixture.World->SpawnActorDeferred<ALevelShopOffer>(Prefab, FTransform::Identity);
		Offer->SetOffer(GameItems::MakeSoul(), {{EJunkKind::Scrap, 1}});
		Offer->FinishSpawning(FTransform::Identity);
		TestTrue(Name + TEXT(" stands on the floor"), FMath::IsNearlyZero(GetSolidBox(*Offer).Min.Z, 1.0));
		TestFalse(Name + TEXT(": lamps of its state"), LevelObjectLamps::GetStateRows(*Offer).IsEmpty());
		const UMaterialInterface* Waiting = TileTestContent::GetBody(*Offer)->GetMaterial(0);
		Offer->InventoryComponent->AddItem(GameItems::MakeJunk(EJunkKind::Scrap), FHhAxialCoord(0, 0));
		TestTrue(Name + TEXT(": sold, it looks so"), Offer->IsSold() && TileTestContent::GetBody(*Offer)->GetMaterial(0) != Waiting);
		Offer->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCabContentTest, "TypicalShooter.LevelTiles.CabContent", ShootingTest::Flags)
bool FLevelTilesCabContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPropContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::ElevatorCab);
	TestFalse(TEXT("The run's lifts have cabs"), Prefabs.IsEmpty());
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
		{
			continue;
		}
		TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
		for (int32 Face = 0; Face < 6; ++Face)
		{
			ALevelElevatorCab* Cab = Fixture.World->SpawnActorDeferred<ALevelElevatorCab>(Prefab, FTransform::Identity);
			Cab->DoorFace = Face;
			Cab->FinishSpawning(FTransform::Identity);
			// From the middle of the cab out through its doorway, at the height of a player.
			auto IsShut = [&Fixture, Face]()
			{
				FHitResult Hit;
				const FVector From(0.0, 0.0, 150.0);
				return Fixture.World->LineTraceSingleByChannel(Hit, From, From + FRotator(0.0, 60.0 * Face, 0.0).Vector() * 500.0, ECC_Pawn);
			};
			TestTrue(Name + TEXT(": its floor is at the door's floor"), FMath::IsNearlyZero(GetSolidBox(*Cab).Max.Z, 1.0));
			TestFalse(Name + TEXT(": resting, the way out is open"), IsShut());
			Cab->StartRide(600.f, 0.f);
			TestTrue(Name + TEXT(": riding, it is shut"), IsShut());
			Fixture.Tick(Cab->GetRideDuration() + 0.1f);
			TestFalse(Name + TEXT(": there, it opens"), IsShut());
			Cab->Destroy();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesExitContentTest, "TypicalShooter.LevelTiles.ExitContent", ShootingTest::Flags)
bool FLevelTilesExitContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPropContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Exit);
	TestFalse(TEXT("The run's lifts have exits"), Prefabs.IsEmpty());
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
		{
			continue;
		}
		TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
		ALevelExit* Exit = Fixture.World->SpawnActor<ALevelExit>(Prefab);
		TestTrue(Name + TEXT(" stands on the floor"), FMath::IsNearlyZero(GetSolidBox(*Exit).Min.Z, 1.0));
		TestTrue(Name + TEXT(": a sign, holograms and lamps"), LevelExitTest::GetSign(*Exit) && LevelExitTest::GetHologram(*Exit)
			&& LevelExitTest::GetBiomeIcon(*Exit) && LevelExitTest::GetLamps(*Exit));
		const UMaterialInterface* Ready = TileTestContent::GetBody(*Exit)->GetMaterial(0);
		const FString ReadySign = LevelExitTest::GetSignText(*Exit);
		Exit->GetStates()->SetFight(true);
		TestTrue(Name + TEXT(": sealed, its door and sign say so"), TileTestContent::GetBody(*Exit)->GetMaterial(0) != Ready && LevelExitTest::GetSignText(*Exit) != ReadySign);
		TestNotNull(Name + TEXT(" gives a boss's reward out"), Exit->GiveReward(FLevelRewardSettings()));
		Exit->Destroy();
	}
	return true;
}

#endif
