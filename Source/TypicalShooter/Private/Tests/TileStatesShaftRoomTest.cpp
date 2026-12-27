// Test for the shaft's room (TileStates R22): a fight in the room behind a lift's door seals its exit.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelParamsTestDefaults.h"
#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/States/LevelStateComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesShaftRoomTest, "TypicalShooter.TileStates.ShaftRoom", ShootingTest::Flags)
bool FTileStatesShaftRoomTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	int32 Checked = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->FinishSpawning(FTransform::Identity);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Builder->GetExits().Num(); ++Index)
		{
			const ALevelExit* Exit = Builder->GetExits()[Index];
			const int32 Shaft = Index == 0 ? Layout.MainExit : Layout.BonusElevators[Index - 1].Block;
			const FLevelDoor& Door = Layout.Doors[Layout.GetDoorsOf(Shaft)[0]];
			const TArray<FLevelCell>& Room = Layout.Blocks[Door.BlockA == Shaft ? Door.BlockB : Door.BlockA].Cells;
			for (const ALevelArena* Arena : Builder->GetArenas())
			{
				const bool bItsRoom = Arena->Cells == Room;
				Checked += bItsRoom ? 1 : 0;
				TestEqual(TEXT("A fight in the room of the shaft's door seals the exit (R22)"), Arena->Objects.Contains(Exit->GetStates()), bItsRoom);
			}
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Shafts at arenas seen"), Checked > 0);
	return true;
}

#endif
