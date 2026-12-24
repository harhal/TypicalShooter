// Every tile set entry names its tile's class, the one its tile asset places (TileActor R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesSetClassesTest, "TypicalShooter.LevelTiles.SetClasses",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelTilesSetClassesTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Sets;
	IAssetRegistry::GetChecked().GetAssetsByClass(ULevelTileSet::StaticClass()->GetClassPathName(), Sets, true);
	TestFalse(TEXT("There are tile sets"), Sets.IsEmpty());
	for (const FAssetData& Asset : Sets)
	{
		const ULevelTileSet* Set = Cast<ULevelTileSet>(Asset.GetAsset());
		int32 Wrong = 0;
		for (const FLevelTileSetRole& Group : Set ? Set->Roles : TArray<FLevelTileSetRole>())
		{
			// An offer stands in a shop's slot, it is no tile (TileActor R13).
			for (const FLevelTileSetEntry& Entry : Group.Role == ELevelTileRole::ShopOffer ? TArray<FLevelTileSetEntry>() : Group.Entries)
			{
				Wrong += Entry.Tile && Entry.TileClass.ToSoftObjectPath() != Entry.Tile->Prefab.ToSoftObjectPath() ? 1 : 0;
			}
		}
		TestEqual(Asset.AssetName.ToString() + TEXT(": entries whose class is not their tile's prefab"), Wrong, 0);
	}
	return true;
}

#endif
