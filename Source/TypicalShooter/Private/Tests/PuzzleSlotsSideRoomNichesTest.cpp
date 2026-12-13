// Wall niches for the puzzle of a reward room opening from a corridor / normal room (LevelGenerationRules A7): walls of
// that block nearest the reward room's door, built from wall niche tiles, the triggers in their slots.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelSideRoomNiches.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace PuzzleSlotsSideRoomNichesTest
{
	/** Every reward room off a corridor / normal room, opened by pressing all buttons, nothing after it. */
	FLevelRoomsParams MakeParams()
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.RewardRoomCount = {3, 3};
		Params.SideRewardRoomShare = 1.f;
		Params.Puzzles.SecretRoom.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Params.Puzzles.SecretRoom.WaveChance = Params.Puzzles.SecretRoom.BossChance = 0.f;
		return Params;
	}

	bool IsSidePuzzle(const FLevelRoomLayout& Layout, const FLevelArenaPuzzle& Puzzle)
	{
		const ELevelRoomKind Kind = Layout.Blocks[Puzzle.Block].Kind;
		return Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal;
	}

	int32 Distance(const FLevelCell& A, const FLevelCell& B)
	{
		return UHhGridFunctions::GetHexDistance(A.Hex, B.Hex) + FMath::Abs(A.Layer - B.Layer);
	}

	/** The host's cell at the reward room's door. */
	FLevelCell GetDoorCell(const FLevelRoomLayout& Layout, const FLevelArenaPuzzle& Puzzle)
	{
		const FLevelDoor& Door = Layout.Doors[Layout.FindDoor(Layout.GetBlockAt(Layout.Rewards[Puzzle.Reward].Cell), Puzzle.Block)];
		return Layout.GetBlockAt(Door.Cell) == Puzzle.Block ? Door.Cell : Door.GetOtherCell();
	}

	/** Distance of every horizontal wall of Block (from its side) to Cell. */
	TArray<int32> WallDistances(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces, const int32 Block, const FLevelCell& Cell)
	{
		TArray<int32> Result;
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind != ELevelRoomPieceKind::Wall || LevelCells::IsVertical(Piece.Dir))
			{
				continue;
			}
			const FLevelCell Other = LevelCells::GetNeighbor(Piece.Cell, Piece.Dir);
			const bool bOwn = Layout.GetBlockAt(Piece.Cell) == Block;
			if (bOwn || Layout.GetBlockAt(Other) == Block)
			{
				Result.Add(Distance(bOwn ? Piece.Cell : Other, Cell));
			}
		}
		return Result;
	}

	/** Pure pick on one level; counts the side puzzles checked. */
	void CheckPick(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, int32& Checked)
	{
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		const TArray<FLevelWallNiche> Niches = LevelSideRoomNiches::Pick(Layout, Pieces, {});
		Test.TestEqual(TEXT("The same pick every time"), LevelSideRoomNiches::Pick(Layout, Pieces, {}).Num(), Niches.Num());
		TSet<int32> Used;
		for (const FLevelWallNiche& Niche : Niches)
		{
			bool bTwice = false;
			Used.Add(Niche.Piece, &bTwice);
			Test.TestFalse(TEXT("A wall is one niche"), bTwice);
			Test.TestEqual(TEXT("Opens into its block"), Layout.GetBlockAt(Niche.Cell), Niche.Block);
		}
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			if (!IsSidePuzzle(Layout, Puzzle))
			{
				continue;
			}
			// A host with several side puzzles shares its walls between them: checked by "A wall is one niche" only.
			if (Layout.Puzzles.FilterByPredicate([&Puzzle](const FLevelArenaPuzzle& Other) { return Other.Block == Puzzle.Block; }).Num() > 1)
			{
				continue;
			}
			++Checked;
			const FLevelCell DoorCell = GetDoorCell(Layout, Puzzle);
			TArray<int32> Chosen;
			for (const FLevelWallNiche& Niche : Niches)
			{
				if (Niche.Block == Puzzle.Block)
				{
					Chosen.Add(Distance(Niche.Cell, DoorCell));
				}
			}
			TArray<int32> All = WallDistances(Layout, Pieces, Puzzle.Block, DoorCell);
			Test.TestEqual(FString::Printf(TEXT("Seed %d: a niche per trigger"), Layout.Seed), Chosen.Num(), FMath::Min(Puzzle.Spec.TriggerCount, All.Num()));
			All.Sort();
			Chosen.Sort();
			Test.TestTrue(FString::Printf(TEXT("Seed %d: the nearest walls to the door"), Layout.Seed),
				Chosen.IsEmpty() || Chosen.Last() <= All[Chosen.Num() - 1]);
		}
		TArray<FLevelWallNiche> Taken = Niches;
		const TArray<FLevelWallNiche> Again = LevelSideRoomNiches::Pick(Layout, Pieces, Taken);
		Test.TestFalse(TEXT("Taken walls are skipped"), Again.ContainsByPredicate([&Used](const FLevelWallNiche& Niche) { return Used.Contains(Niche.Piece); }));
	}

	ALevelRoomsBuilder* Build(UWorld& World, const int32 Seed)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		ULevelTile* Tile = NewObject<ULevelTile>(Set);
		Tile->Role = ELevelTileRole::WallNiche;
		Tile->Prefab = APuzzleSlotsTestDecor::StaticClass();
		Set->Tiles.Add(Tile);
		Biome->Rooms.TileSet = Set;
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms = MakeParams();
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(Seed);
		return Builder;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsSideRoomNichesTest, "TypicalShooter.PuzzleSlots.SideRoomNiches", RunBuildTest::Flags)
bool FPuzzleSlotsSideRoomNichesTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsSideRoomNichesTest;
	int32 Checked = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRooms::Generate(MakeParams(), Seed, 20, Layout))
		{
			CheckPick(*this, Layout, Checked);
		}
	}
	TestTrue(TEXT("Side room puzzles checked"), Checked > 10);

	// Built: the side room puzzle's triggers stand in niche slots of its host.
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, 1);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	int32 Triggers = 0;
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
		const AArenaPuzzle* Puzzle = Builder->GetPuzzles().IsValidIndex(Index) ? Builder->GetPuzzles()[Index].Get() : nullptr;
		if (!IsSidePuzzle(Layout, Spot) || !TestNotNull(TEXT("A puzzle actor"), Puzzle))
		{
			continue;
		}
		TestEqual(TEXT("Every trigger found a niche slot"), Puzzle->Triggers.Num(), Spot.Spec.TriggerCount);
		for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
		{
			++Triggers;
			const FLevelCell Cell = Builder->GetGeometry().FindCell(Trigger->GetActorLocation() - FVector(0.0, 0.0, 70.0));
			TestEqual(TEXT("In its host"), Layout.GetBlockAt(Cell), Spot.Block);
		}
	}
	TestTrue(TEXT("Side room triggers built"), Triggers > 0);
	return true;
}

#endif
