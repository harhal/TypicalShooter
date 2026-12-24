// Shop offers stand in the slots of the shop's tile, in their order; goods without a slot are not sold (TileActor R13, R14).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelShopOffer.h"

namespace ShopTileSlotsTest
{
	ALevelRoomsBuilder* Build(UWorld& World, UClass* ShopTile)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetShopStyle(*Biome), ELevelTileRole::Shop, ShopTile);
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->Rooms.Cores = FLevelCoreChances::All(0.f);
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	const FLevelCorePlacement* FindShop(const ALevelRoomsBuilder& Builder)
	{
		return Builder.GetCorePlacements().FindByPredicate([&Builder](const FLevelCorePlacement& Placement)
		{
			return Builder.GetLayout().Blocks[Placement.Block].Kind == ELevelRoomKind::Shop;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopTileSlotsTest, "TypicalShooter.Shop.TileSlots", RunBuildTest::Flags)
bool FShopTileSlotsTest::RunTest(const FString& Parameters)
{
	using namespace ShopTileSlotsTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, ALevelTileTestShop::StaticClass());
	const FLevelCorePlacement* Shop = FindShop(*Builder);
	const TArray<TObjectPtr<ALevelShopOffer>>& Offers = Builder->GetShopOffers();
	if (!TestNotNull(TEXT("The shop always has its tile"), Shop) || !TestTrue(TEXT("Several offers"), Offers.Num() > 2))
	{
		return false;
	}
	TestTrue(TEXT("Its cell is the shop's"), Builder->GetOccupancy().GetRole(Shop->Anchor) == TOptional<ELevelTileRole>(ELevelTileRole::Shop));
	const FRotator Yaw(0.f, FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(Shop->Rotation)), 0.f);
	const FTransform Place(Yaw, Builder->GetGeometry().GetCellLocation(Shop->Anchor));
	for (int32 Index = 0; Index < Offers.Num(); ++Index)
	{
		const FTransform Expected = ALevelTileTestShopBase::GetSlot(Index) * Place;
		TestTrue(FString::Printf(TEXT("Offer %d stands in slot %d and faces its way"), Index, Index), Offers[Index]->GetActorTransform().Equals(Expected, 1.0));
	}

	const ALevelRoomsBuilder* Small = Build(*Fixture.World, ALevelTileTestSmallShop::StaticClass());
	TestEqual(TEXT("Two slots, two offers: no other places"), Small->GetShopOffers().Num(), 2);
	return true;
}

#endif
