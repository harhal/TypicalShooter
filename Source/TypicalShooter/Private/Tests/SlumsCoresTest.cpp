// Tests of the generated slums room cores (SlumsBiome R5): run after -run=ApplyLevelGenContent.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace SlumsCoresTest
{
	const TCHAR* SetPath = TEXT("/Game/LevelGen/Slums/Tiles/DA_TileSet_Slums.DA_TileSet_Slums");

	/** A slums core: its tile name, the grey core it dresses (points, slots, footprint) and its room. */
	struct FExpected
	{
		const TCHAR* Tile;
		const TCHAR* Grey;
		ELevelRoomKind Kind;
	};

	const FExpected Cores[] = {
		{TEXT("DA_Tile_Slums_Core_Kiosk"), TEXT("Counter"), ELevelRoomKind::Shop},
		{TEXT("DA_Tile_Slums_Core_Garage"), TEXT("Safe"), ELevelRoomKind::Secret},
		{TEXT("DA_Tile_Slums_Core_Workshop"), TEXT("Conference"), ELevelRoomKind::BigArena},
		{TEXT("DA_Tile_Slums_Core_Junkyard"), TEXT("Ritual"), ELevelRoomKind::BigArena},
		{TEXT("DA_Tile_Slums_Core_Sewer"), TEXT("Accounting"), ELevelRoomKind::SmallArena},
	};

	const FLevelGreyCoreEntry* FindGrey(const TArray<FLevelGreyCoreEntry>& Catalogue, const TCHAR* Name)
	{
		return Catalogue.FindByPredicate([Name](const FLevelGreyCoreEntry& Entry) { return FCString::Strcmp(Entry.Name, Name) == 0; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsCoresTest, "TypicalShooter.LevelTiles.SlumsCores",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSlumsCoresTest::RunTest(const FString& Parameters)
{
	using namespace SlumsCoresTest;
	const ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, SetPath);
	if (!TestNotNull(TEXT("The slums set exists"), Set))
	{
		return false;
	}
	const TArray<FLevelGreyCoreEntry> Catalogue = LevelGreyCores::GetCatalogue();
	for (const FExpected& Expected : Cores)
	{
		const TArray<TObjectPtr<const ULevelTile>> Tiles = Set->GetTiles();
		const TObjectPtr<const ULevelTile>* Found = Tiles.FindByPredicate([&Expected](const ULevelTile* Tile)
		{
			return Tile && Tile->GetName() == Expected.Tile;
		});
		const ULevelCoreTile* Core = Found ? Cast<ULevelCoreTile>(Found->Get()) : nullptr;
		const FLevelGreyCoreEntry* Grey = FindGrey(Catalogue, Expected.Grey);
		if (!TestNotNull(FString::Printf(TEXT("%s: a core tile in the set"), Expected.Tile), Core) || !TestNotNull(TEXT("Its grey core"), Grey))
		{
			continue;
		}
		UClass* Prefab = Core->Prefab.LoadSynchronous();
		const ALevelGreyBox* Default = Prefab ? Cast<ALevelGreyBox>(Prefab->GetDefaultObject()) : nullptr;
		TestTrue(FString::Printf(TEXT("%s: dresses the grey %s"), Expected.Tile, Expected.Grey), Prefab && Prefab->IsChildOf(Grey->Class));
		TestTrue(FString::Printf(TEXT("%s: kit parts"), Expected.Tile), Default && !Default->KitParts.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s: its room kind"), Expected.Tile), Core->RoomKinds == TArray<ELevelRoomKind>{Expected.Kind});
		TestTrue(FString::Printf(TEXT("%s: the grey footprint"), Expected.Tile), Core->Footprint == Grey->Footprint
			&& Core->bAllowsDoorCells == Grey->bAllowsDoorCells);
	}
	return true;
}

#endif
