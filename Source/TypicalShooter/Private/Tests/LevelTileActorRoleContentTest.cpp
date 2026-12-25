// Every tile set entry names a tile actor whose own role is the group's (TileActor R3, R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelTileActorRoleContentTest
{
	FString GetRoleName(const ELevelTileRole Role)
	{
		return StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileActorRoleContentTest, "TypicalShooter.LevelTiles.ActorRoleContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelTileActorRoleContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileActorRoleContentTest;
	TArray<FAssetData> Sets;
	IAssetRegistry::GetChecked().GetAssetsByClass(ULevelTileSet::StaticClass()->GetClassPathName(), Sets, true);
	TestFalse(TEXT("There are tile sets"), Sets.IsEmpty());
	for (const FAssetData& Asset : Sets)
	{
		const ULevelTileSet* Set = Cast<ULevelTileSet>(Asset.GetAsset());
		for (const FLevelTileSetRole& Group : Set ? Set->Roles : TArray<FLevelTileSetRole>())
		{
			for (const FLevelTileSetEntry& Entry : Group.Entries)
			{
				const ALevelTileActor* Tile = Entry.LoadTile();
				if (!Tile)
				{
					AddError(FString::Printf(TEXT("%s: no tile actor %s"), *Asset.AssetName.ToString(), *Entry.TileClass.ToString()));
				}
				else if (Tile->TileRole != Group.Role)
				{
					AddError(FString::Printf(TEXT("%s: %s is a %s in the group of %s"), *Asset.AssetName.ToString(), *Tile->GetClass()->GetName(),
						*GetRoleName(Tile->TileRole), *GetRoleName(Group.Role)));
				}
			}
		}
	}
	return true;
}

#endif
