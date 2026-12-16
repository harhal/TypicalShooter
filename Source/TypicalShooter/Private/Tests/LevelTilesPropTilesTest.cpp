// Puzzle triggers and lamps, mechanisms, shop offers and containers are tiles of the room's set (BiomeSettings R13). Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelRewardRarity.h"

namespace LevelTilesPropTilesTest
{
	/** Every style's tiles of the props are the test classes. */
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
		for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
		{
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::PuzzleButton, ALevelTileTestButton::StaticClass());
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::PuzzleLamps, ALevelTileTestLamps::StaticClass());
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::Mechanism, ALevelTileTestMechanism::StaticClass());
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::ShopOffer, ALevelTileTestOffer::StaticClass());
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::Container, ALevelTileTestContainer::StaticClass());
		}
		return Biome;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome& Biome, const int32 Seed)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = &Biome;
		Builder->Seed = Seed;
		Builder->Rooms.BypassCount = 2;
		Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.Puzzles.UpgradedReward.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** All of Actors (but the empty places) are T, and there are some. */
	template <typename T, typename TActors>
	void TestAll(FAutomationTestBase& Test, const TCHAR* What, const TActors& Actors)
	{
		int32 Count = 0;
		for (const AActor* Actor : Actors)
		{
			if (Actor)
			{
				++Count;
				Test.TestTrue(FString::Printf(TEXT("%s %d is the set's"), What, Count), Actor->IsA<T>());
			}
		}
		Test.TestTrue(FString::Printf(TEXT("There are %ss"), What), Count > 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPropTilesTest, "TypicalShooter.LevelTiles.PropTiles", RunBuildTest::Flags)
bool FLevelTilesPropTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPropTilesTest;
	ShootingTest::FWorldFixture Fixture(true);
	// A seed with mechanisms (a bypass needs room for it).
	const ULevelBiome* Biome = MakeBiome();
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, 1);
	for (int32 Seed = 2; Seed <= 40 && Builder->GetMechanisms().IsEmpty(); ++Seed)
	{
		Builder->Destroy();
		Builder = Build(*Fixture.World, *Biome, Seed);
	}
	TestAll<ALevelTileTestOffer>(*this, TEXT("offer"), Builder->GetShopOffers());
	TestAll<ALevelTileTestMechanism>(*this, TEXT("mechanism"), Builder->GetMechanisms());
	TestAll<ALevelTileTestContainer>(*this, TEXT("key container"), Builder->GetKeyContainers());
	TestAll<ALevelTileTestLamps>(*this, TEXT("puzzle"), Builder->GetPuzzles());
	TArray<const AActor*> Buttons;
	for (const AArenaPuzzle* Puzzle : Builder->GetPuzzles())
	{
		for (const AArenaPuzzleTrigger* Trigger : Puzzle ? Puzzle->Triggers : TArray<TObjectPtr<AArenaPuzzleTrigger>>())
		{
			if (Trigger->GetKind() == EArenaTriggerKind::Button)
			{
				Buttons.Add(Trigger);
			}
		}
	}
	TestAll<ALevelTileTestButton>(*this, TEXT("button"), Buttons);

	// A mechanism door's step in the rewards' rarity is by what the set's mechanism takes.
	FLevelRoomLayout Expected = Builder->GetLayout();
	for (FLevelMechanismSpot& Spot : Expected.Mechanisms)
	{
		TestTrue(TEXT("The spot knows what its tile takes"), Spot.Resource == EPowerSourceRefill::Battery);
		Spot.Resource.Reset();
	}
	LevelRewardRarity::Apply(Expected, Builder->Rooms, EPowerSourceRefill::Battery);
	for (int32 Index = 0; Index < Expected.Rewards.Num(); ++Index)
	{
		TestEqual(FString::Printf(TEXT("Reward %d: rarity by the set's mechanism"), Index), Builder->GetLayout().Rewards[Index].Quality, Expected.Rewards[Index].Quality);
	}
	return true;
}

#endif
