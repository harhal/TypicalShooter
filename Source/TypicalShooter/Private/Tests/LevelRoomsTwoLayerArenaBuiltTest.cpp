// A two layer arena in the world (LevelGenerationRules A5): its ramp is built, nothing else stands on the ramp.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyRamp.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomsTwoLayerArenaBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Biome->Rooms.Wall = Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Biome->Rooms.DoorStripe = Biome->Rooms.Chamfer = Piece;
		Biome->Rooms.Ramp = TSoftClassPtr<AActor>(ALevelGreyRamp::StaticClass());
		return Biome;
	}

	/** The first two layer arena of the level and its builder; nullptr if this seed has none. */
	ALevelRoomsBuilder* Build(UWorld& World, const int32 Seed)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = MakeBiome();
		Builder->Seed = Seed;
		Builder->Rooms.TwoLayerArenaShare = 1.f;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	bool HasRamp(const FLevelRoomLayout& Layout)
	{
		return Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return !Block.Ramps.IsEmpty(); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTwoLayerArenaBuiltTest, "TypicalShooter.LevelRooms.TwoLayerArena.Built", LevelRoomsTest::Flags)
bool FLevelRoomsTwoLayerArenaBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsTwoLayerArenaBuiltTest;
	TestTrue(TEXT("Levels have two layer arenas by default"), FLevelRoomsParams().TwoLayerArenaShare > 0.f);
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		if (!HasRamp(Layout))
		{
			continue;
		}
		const TArray<FLevelCell> WallCells = Builder->GetArenaWallCells();
		for (const TObjectPtr<ALevelArena>& Arena : Builder->GetArenas())
		{
			const int32 Block = Layout.GetBlockAt(Arena->Cells[0]);
			for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
			{
				const FVector At = Builder->GetGeometry().GetCellLocation(Ramp.Cell);
				bool bRampPiece = false;
				for (TActorIterator<ALevelGreyRamp> It(Fixture.World); It; ++It)
				{
					bRampPiece |= FVector::Dist2D(It->GetActorLocation(), At) < 1.0 && FMath::IsNearlyEqual(It->GetActorLocation().Z, At.Z, 1.0);
				}
				TestTrue(TEXT("The ramp is built"), bRampPiece);
				TestFalse(TEXT("No enemies appear on the ramp"), Arena->GetSpawnCells().Contains(Ramp.Cell));
				TestTrue(TEXT("Enemies appear on the terrace too"), Arena->GetSpawnCells().Contains(LevelRooms::GetRampTop(Ramp)));
				for (const FLevelArenaReward& Reward : Arena->Rewards)
				{
					TestFalse(TEXT("No reward on the ramp"), Builder->GetGeometry().FindCell(Reward.Location) == Ramp.Cell);
				}
				for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
				{
					TestFalse(TEXT("No mechanism on the ramp"), Mechanism.Cell == Ramp.Cell);
				}
				TestFalse(TEXT("No decor / trigger wall on the ramp"), WallCells.Contains(Ramp.Cell));
			}
		}
		return true;
	}
	AddError(TEXT("No seed of 1..10 has a two layer arena"));
	return true;
}

#endif
