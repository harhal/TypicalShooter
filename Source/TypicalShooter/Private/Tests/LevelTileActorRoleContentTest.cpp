// The prefab of every tile set entry says itself that it is of the group's role (TileActor R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelTileActorRoleContentTest
{
	/** An offer stands in a shop's slot, it is no tile (TileActor R13). */
	bool IsTileRole(const ELevelTileRole Role)
	{
		return Role != ELevelTileRole::ShopOffer;
	}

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
	TSet<const UClass*> Checked;
	for (const FAssetData& Asset : Sets)
	{
		const ULevelTileSet* Set = Cast<ULevelTileSet>(Asset.GetAsset());
		for (const FLevelTileSetRole& Group : Set ? Set->Roles : TArray<FLevelTileSetRole>())
		{
			for (const FLevelTileSetEntry& Entry : IsTileRole(Group.Role) ? Group.Entries : TArray<FLevelTileSetEntry>())
			{
				const UClass* Class = Entry.Tile ? Entry.Tile->Prefab.LoadSynchronous() : nullptr;
				if (!Class || Checked.Contains(Class))
				{
					continue;
				}
				Checked.Add(Class);
				const ALevelTileActor* Actor = Cast<ALevelTileActor>(Class->GetDefaultObject());
				if (!Actor)
				{
					AddError(FString::Printf(TEXT("%s: %s is no tile actor"), *Asset.AssetName.ToString(), *Class->GetName()));
				}
				else if (Actor->TileRole != Group.Role)
				{
					AddError(FString::Printf(TEXT("%s: %s is a %s in the group of %s"), *Asset.AssetName.ToString(), *Class->GetName(),
						*GetRoleName(Actor->TileRole), *GetRoleName(Group.Role)));
				}
			}
		}
	}
	return true;
}

#endif
