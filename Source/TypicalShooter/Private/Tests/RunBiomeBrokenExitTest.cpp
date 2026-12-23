// Broken lifts (RunBiomes R9): with one unvisited biome left the main exit takes it, the bonus elevators' exits get none —
// their boss and reward as usual, but they never leave the level (Broken), in the lift style of their own biome.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Run/RunDefinition.h"
#include "Tests/TestEnemies.h"

namespace RunBiomeBrokenExitTest
{
	FRunLevel MakeLevel(const TArray<const ULevelBiome*>& Biomes, const int32 Level)
	{
		FRunLevel Result;
		Result.Level = Level;
		for (const ULevelBiome* Biome : Biomes)
		{
			Result.Biomes.Add({Biome, 1.f});
		}
		return Result;
	}

	/** Level 1 in Own only, level 2 in Own and Next: Own is visited, Next the only biome left. */
	URunDefinition* MakeRun(const ULevelBiome& Own, const ULevelBiome& Next)
	{
		URunDefinition* Run = NewObject<URunDefinition>();
		Run->Levels = {MakeLevel({&Own}, 1), MakeLevel({&Own, &Next}, 10)};
		return Run;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const URunDefinition* Run, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Run = Run;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	void CheckBonusElevators(FAutomationTestBase& Test, const ALevelRoomsBuilder& Builder, const ULevelBiome& Own)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		for (int32 Index = 0; Index < Layout.BonusElevators.Num(); ++Index)
		{
			const FString What = FString::Printf(TEXT("Bonus exit %d"), Index);
			const ALevelExit* Exit = Builder.GetExits().IsValidIndex(Index + 1) ? Builder.GetExits()[Index + 1].Get() : nullptr;
			if (!Test.TestNotNull(What, Exit))
			{
				continue;
			}
			Test.TestNull(What + TEXT(": leads nowhere"), Exit->GetNextParams().Biome.Get());
			Test.TestEqual(What + TEXT(": broken"), Exit->GetStates()->GetState(), ETileState::Broken);
			Test.TestFalse(What + TEXT(": cannot be used"), Exit->GetStates()->CanUse());
			Test.TestTrue(What + TEXT(": its lift in its own biome's style"), Builder.GetRoomStyle(Layout.BonusElevators[Index].Block) == Own.Rooms.ElevatorStyle);
			const ALevelBonusElevator* Elevator = Builder.GetBonusElevators().IsValidIndex(Index) ? Builder.GetBonusElevators()[Index].Get() : nullptr;
			Test.TestTrue(What + TEXT(": its boss fight as usual"), Elevator && Elevator->BossClass && Elevator->Exit == Exit);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeBrokenExitTest, "TypicalShooter.RunBiomes.BrokenExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunBiomeBrokenExitTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeBrokenExitTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Own = LevelBiomeTest::MakeBiome();
	const ULevelBiome* Next = LevelBiomeTest::MakeBiome();
	LevelBiomeTest::GetElevatorStyle(*Own).BossClass = ATestEnemy::StaticClass();
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, MakeRun(*Own, *Next), true);
	if (!TestTrue(TEXT("The run's first level in its only biome"), Builder->Biome == Own)
		|| !TestTrue(TEXT("A level with bonus elevators"), Builder->GetLayout().BonusElevators.Num() > 0))
	{
		return false;
	}
	const ALevelExit* Main = Builder->GetExits().IsEmpty() ? nullptr : Builder->GetExits()[0].Get();
	TestTrue(TEXT("The main exit takes the biome left"), Main && Main->GetNextParams().Biome == Next);
	TestTrue(TEXT("The main exit is not broken"), Main && Main->GetStates()->GetState() != ETileState::Broken);
	CheckBonusElevators(*this, *Builder, *Own);

	ALevelRoomsBuilder* Client = SpawnBuilder(*Fixture.World, nullptr, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	for (const FLevelBonusElevator& Spot : Builder->GetLayout().BonusElevators)
	{
		TestTrue(TEXT("Client: a broken lift in its own biome's style"), Client->GetRoomStyle(Spot.Block) == Own->Rooms.ElevatorStyle);
	}
	Client->Destroy();
	return true;
}

#endif
