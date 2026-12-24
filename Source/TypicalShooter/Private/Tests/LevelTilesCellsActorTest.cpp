// Cores and structures are tile actors whose class holds the cells and parts (TileActor R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelTilesCellsActorTest
{
	/** The class of every entry of Role in the project's sets. */
	TSet<const UClass*> GetClasses(const ELevelTileRole Role)
	{
		TArray<FAssetData> Sets;
		IAssetRegistry::GetChecked().GetAssetsByClass(ULevelTileSet::StaticClass()->GetClassPathName(), Sets, true);
		TSet<const UClass*> Classes;
		for (const FAssetData& Asset : Sets)
		{
			const ULevelTileSet* Set = Cast<ULevelTileSet>(Asset.GetAsset());
			const FLevelTileSetRole* Group = Set ? Set->FindRole(Role) : nullptr;
			for (const FLevelTileSetEntry& Entry : Group ? Group->Entries : TArray<FLevelTileSetEntry>())
			{
				Classes.Add(Entry.Tile ? Entry.Tile->Prefab.LoadSynchronous() : nullptr);
			}
		}
		return Classes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesCellsActorTest, "TypicalShooter.LevelTiles.CellsActor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesCellsActorTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesCellsActorTest;
	ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>();
	TestEqual(TEXT("A core's role"), Core->TileRole, ELevelTileRole::Core);
	TestEqual(TEXT("No cells: the anchor alone"), Core->GetCells(FLevelCell(2, 3, 1), 4), TArray<FLevelCell>({FLevelCell(2, 3, 1)}));
	Core->Cells = {{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid}, {FHhAxialCoord(1, 0), ELevelTileCellRole::Free}};
	const TArray<FLevelPlacedTileCell> Placed = Core->GetPlacedCells(FLevelCell(2, 3, 1), 1);
	TestTrue(TEXT("The cells turn with their roles"), Placed.Num() == 2 && Placed[1].Cell == FLevelCell(2, 4, 1) && Placed[1].Role == ELevelTileCellRole::Free);

	ALevelStructureTileActor* Structure = NewObject<ALevelStructureTileActor>();
	TestEqual(TEXT("A structure's role"), Structure->TileRole, ELevelTileRole::Structure);
	FLevelStructurePart Part;
	Part.Offset = FHhAxialCoord(2, 0);
	Part.Facing = 3;
	Structure->Parts = {Part};
	const TArray<FLevelStructurePartPlacement> Parts = Structure->PlaceParts(FLevelCell(4, -2, 1), 2);
	const FHhAxialCoord Offset = LevelCoreFootprint::Rotate(FHhAxialCoord(2, 0), 2);
	TestTrue(TEXT("Its parts turn along"), Parts.Num() == 1 && Parts[0].Face == HexFaces::FromIndex(5)
		&& Parts[0].Cell == FLevelCell(4 + Offset.CellCoord.X, -2 + Offset.CellCoord.Y, 1));

	const TSet<const UClass*> Cores = GetClasses(ELevelTileRole::Core);
	TestFalse(TEXT("The sets have cores"), Cores.IsEmpty());
	for (const UClass* Class : Cores)
	{
		TestTrue(FString::Printf(TEXT("%s is a core actor"), *GetNameSafe(Class)), Class && Class->IsChildOf<ALevelCoreTileActor>());
	}
	const TSet<const UClass*> Structures = GetClasses(ELevelTileRole::Structure);
	TestFalse(TEXT("The sets have structures"), Structures.IsEmpty());
	for (const UClass* Class : Structures)
	{
		TestTrue(FString::Printf(TEXT("%s is a structure actor with parts"), *GetNameSafe(Class)), Class && Class->IsChildOf<ALevelStructureTileActor>()
			&& !GetDefault<ALevelStructureTileActor>(Class)->Parts.IsEmpty());
	}
	return true;
}

#endif
