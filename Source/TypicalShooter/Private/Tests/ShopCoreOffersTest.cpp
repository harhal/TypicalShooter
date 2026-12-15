// Shop offers stand at the reward points of the shop's core, the counter (LevelGenerationRules B7); past its points, on the
// shop's other cells as before.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Shop/LevelShopOffer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopCoreOffersTest, "TypicalShooter.Shop.CoreOffers", RunBuildTest::Flags)
bool FShopCoreOffersTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTileSet* Tiles = NewObject<ULevelTileSet>(Biome);
	// A one cell counter with one reward point.
	ULevelCoreTile* Counter = NewObject<ULevelCoreTile>(Tiles);
	Counter->RoomKinds = {ELevelRoomKind::Shop};
	Counter->Prefab = ALevelGreyRewardPodium::StaticClass();
	Counter->bAllowsDoorCells = true;
	Tiles->AddTile(Counter);
	LevelBiomeTest::UseTileSet(*Biome, Tiles);
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Seed = 7;
	Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
	Builder->FinishSpawning(FTransform::Identity);

	const FLevelCorePlacement* Core = Builder->GetCorePlacements().FindByPredicate([Builder](const FLevelCorePlacement& Placement)
	{
		return Builder->GetLayout().Blocks[Placement.Block].Kind == ELevelRoomKind::Shop;
	});
	const TArray<TObjectPtr<ALevelShopOffer>>& Offers = Builder->GetShopOffers();
	if (!TestNotNull(TEXT("The shop has its counter"), Core) || !TestTrue(TEXT("More offers than the counter's points"), Offers.Num() > 1))
	{
		return false;
	}
	const FVector Point = Builder->GetGeometry().GetCellLocation(Core->Anchor) + FVector(0.0, 0.0, ALevelGreyRewardPodium::Height);
	TestTrue(TEXT("The first offer stands at the counter's point"), Offers[0]->GetActorLocation().Equals(Point, 1.0));
	for (int32 Index = 1; Index < Offers.Num(); ++Index)
	{
		const FLevelCell Cell = Builder->GetGeometry().FindCell(Offers[Index]->GetActorLocation() + FVector(0.0, 0.0, 1.0));
		TestEqual(FString::Printf(TEXT("Offer %d: in the shop"), Index), Builder->GetLayout().GetBlockAt(Cell), Core->Block);
		const bool bRoomLeft = Builder->GetLayout().Blocks[Core->Block].Cells.Num() > Core->Cells.Num();
		TestFalse(FString::Printf(TEXT("Offer %d: past the points, off the counter's cells"), Index), bRoomLeft && Core->Cells.Contains(Cell));
	}
	return true;
}

#endif
