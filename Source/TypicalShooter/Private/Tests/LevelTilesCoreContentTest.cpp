// The room cores of the run's styles (NoConstantsInCode R1-R3): put together in the blueprint, their rewards and offers can
// be taken - nothing solid is where they stand.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTilePoints.h"

namespace LevelTilesCoreContentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Core prefabs of the shops and reward rooms of the run's biomes. */
	TArray<UClass*> GetRoomCores()
	{
		TArray<UClass*> Prefabs;
		const URunDefinition* Run = RunContentTest::LoadRun();
		for (const ULevelBiome* Biome : Run ? RunContentTest::GetBiomes(*Run, false) : TArray<const ULevelBiome*>())
		{
			for (const ULevelRoomStyle* Style : {static_cast<const ULevelRoomStyle*>(Biome->Rooms.ShopStyle.Get()), Biome->Rooms.RewardRoomStyle.Get()})
			{
				RunContentTest::AddPrefabs(Style ? Style->TileSet.Get() : nullptr, ELevelTileRole::Core, Prefabs);
			}
		}
		return Prefabs;
	}

	bool IsFree(const UWorld& World, const FVector& Point)
	{
		return !World.OverlapBlockingTestByChannel(Point + FVector(0.0, 0.0, 20.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(10.f));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesRoomCoreContentTest, "TypicalShooter.LevelTiles.RoomCoreContent", LevelTilesCoreContentTest::Flags)
bool FLevelTilesRoomCoreContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesCoreContentTest;
	const TArray<UClass*> Prefabs = GetRoomCores();
	TestTrue(TEXT("Shops and reward rooms have cores"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		TestFalse(Name + TEXT(" is put together in the blueprint"), Prefab->IsChildOf<ALevelGreyBox>());
		TestTrue(Name + TEXT(" is seen"), LevelTileMeasure::Measure(*Fixture.World, *Prefab).Bounds.IsValid != 0);
		const TArray<FTransform> Rewards = LevelTilePoints::Collect(Prefab).Rewards;
		TestFalse(Name + TEXT(" has reward points"), Rewards.IsEmpty());
		AActor* Core = Fixture.World->SpawnActor<AActor>(Prefab, FTransform::Identity);
		for (const FTransform& Reward : Rewards)
		{
			TestTrue(Name + TEXT(": nothing solid at the reward ") + Reward.GetLocation().ToCompactString(), IsFree(*Fixture.World, Reward.GetLocation()));
		}
		Core->Destroy();
	}
	return true;
}

#endif
