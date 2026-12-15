// The chamfers of a built level: a chamfer tile in every cut corner (LevelStructures R1a; niches were removed, BiomeSettings T2b).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelBiomeTestFixture.h"

namespace LevelRoomsCorridorDecorBuiltTest
{
	/** Grey chamfer tiles; niches are no longer spawned as separate props. */
	ULevelBiome* MakeBiome()
	{
		return LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::Chamfer, TSoftClassPtr<AActor>(ALevelGreyChamfer::StaticClass())}}));
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	template <typename T>
	int32 Count(UWorld& World)
	{
		int32 Result = 0;
		for (TActorIterator<T> It(&World); It; ++It)
		{
			Result += IsValid(*It) ? 1 : 0;
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorDecorBuiltTest, "TypicalShooter.LevelRooms.CorridorDecorBuilt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsCorridorDecorBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCorridorDecorBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const ULevelBiome* Biome = MakeBiome();
	ALevelRoomsBuilder* Builder = Build(World, Biome);
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Builder->GetLayout());
	const int32 Chamfers = Pieces.FilterByPredicate([](const FLevelRoomPiece& Piece) { return Piece.Kind == ELevelRoomPieceKind::Chamfer; }).Num();
	TestEqual(TEXT("Chamfer tiles directly form each cut corner"), Count<ALevelGreyChamfer>(World), Chamfers);
	return true;
}

#endif
