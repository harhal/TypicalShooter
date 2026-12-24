// The chamfers of a built level: a chamfer tile in every cut corner (LevelStructures R1a; niches were removed, BiomeSettings T2b).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelBiomeTestFixture.h"
#include "ChamferTestContent.h"

namespace LevelRoomsCorridorDecorBuiltTest
{
	/** Grey chamfer tiles; niches are no longer spawned as separate props. */
	ULevelBiome* MakeBiome()
	{
		return LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::ChamferCorner, TSoftClassPtr<ALevelTileActor>(ChamferTestContent::GetPlain())}, {ELevelTileRole::ChamferHalf, TSoftClassPtr<ALevelTileActor>(ChamferTestContent::GetPlain())}}));
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	int32 Count(UWorld& World, UClass* Class)
	{
		int32 Result = 0;
		for (TActorIterator<AActor> It(&World, Class); It; ++It)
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
	int32 Chamfers = 0;
	for (const FLevelRoomPiece& Piece : Pieces)
	{
		// A chamfer of N layers is a stack of N prefabs (ChamferKinds R4).
		Chamfers += Piece.Kind == ELevelRoomPieceKind::Chamfer ? Piece.Layers : 0;
	}
	TestEqual(TEXT("Chamfer tiles directly form each cut corner, a prefab per layer"), Count(World, ChamferTestContent::GetPlain()), Chamfers);
	for (TActorIterator<AActor> It(&World, ChamferTestContent::GetPlain()); It; ++It)
	{
		// Every prefab stands in its own scale (ChamferKinds R9).
		TestTrue(It->GetName() + TEXT(" is not scaled"), It->GetActorScale3D().Equals(FVector::OneVector));
	}
	return true;
}

#endif
