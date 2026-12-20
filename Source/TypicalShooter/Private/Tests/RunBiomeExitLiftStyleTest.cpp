// Exit lifts in the lift style of their destination biome (RunBiomes R8): the main exit's and bonus elevators' blocks take
// the next biome's elevator style, the entrance its own biome's; a client building from the replicated info the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "ShootingTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace RunBiomeExitLiftStyleTest
{
	/** A biome of the fixture with an elevator style of its own. */
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
		return Biome;
	}

	FLevelParams MakeOption(const ULevelBiome& Biome)
	{
		FLevelParams Params;
		Params.Biome = &Biome;
		return Params;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const TArray<FLevelParams>& Options, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->NextLevelOptions = Options;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** The exit blocks in the order of the exits: the main exit, then the bonus elevators. */
	TArray<int32> GetExitBlocks(const FLevelRoomLayout& Layout)
	{
		TArray<int32> Blocks = {Layout.MainExit};
		for (const FLevelBonusElevator& Spot : Layout.BonusElevators)
		{
			Blocks.Add(Spot.Block);
		}
		return Blocks;
	}

	void CheckStyles(FAutomationTestBase& Test, const FString& Who, const ALevelRoomsBuilder& Builder, const ALevelRoomsBuilder& Server,
		const ULevelBiome& Own)
	{
		const FLevelRoomLayout& Layout = Server.GetLayout();
		Test.TestTrue(Who + TEXT(": the entrance in its own biome's lift style"), Builder.GetRoomStyle(Layout.Entrance) == Own.Rooms.ElevatorStyle);
		const TArray<int32> Blocks = GetExitBlocks(Layout);
		for (int32 Index = 0; Index < Blocks.Num(); ++Index)
		{
			const ALevelExit* Exit = Server.GetExits().IsValidIndex(Index) ? Server.GetExits()[Index].Get() : nullptr;
			const ULevelBiome* Next = Exit ? Exit->GetNextParams().Biome.Get() : nullptr;
			const FString What = FString::Printf(TEXT("%s: exit %d in its destination's lift style"), *Who, Index);
			Test.TestTrue(What, Next && Next != &Own && Builder.GetRoomStyle(Blocks[Index]) == Next->Rooms.ElevatorStyle);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeExitLiftStyleTest, "TypicalShooter.RunBiomes.ExitLiftStyle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunBiomeExitLiftStyleTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeExitLiftStyleTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Own = MakeBiome();
	const ULevelBiome* NextA = MakeBiome();
	const ULevelBiome* NextB = MakeBiome();
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, Own, {MakeOption(*NextA), MakeOption(*NextB)}, true);
	if (!TestTrue(TEXT("A level with bonus elevators"), Builder->GetLayout().BonusElevators.Num() > 0))
	{
		return false;
	}
	CheckStyles(*this, TEXT("Server"), *Builder, *Builder, *Own);

	ALevelRoomsBuilder* Client = SpawnBuilder(*Fixture.World, nullptr, {}, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	CheckStyles(*this, TEXT("Client"), *Client, *Builder, *Own);
	Client->Destroy();
	return true;
}

#endif
