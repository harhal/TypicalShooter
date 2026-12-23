// The covers, pillars and shop offers of the run's styles (NoConstantsInCode R1-R3, R7e, R7f): put together in the
// blueprint, whose graph shows every kind of cover, a broken one and a sold offer.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelCover.h"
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
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::ShopOffer);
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

#endif
