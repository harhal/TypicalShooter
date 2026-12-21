// Content test for the run's room style assets at their places in the content layout (RunBiomes R3, ContentLayout R2): needs -run=ApplyLevelGenContent [-BiomesOnly] first.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Blueprint.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Run/BiomeContent.h"

namespace RunBiomeStyleAssetsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace RunBiomeCatalogue;

	/** The object is the style's own asset: at its place in the style's scope. */
	bool IsOwn(const UObject* Object, const FStyle& Style)
	{
		return Object && Object->GetPackage()->GetName() == BiomeContent::GetStyleAssetPath(Style, Object->GetName());
	}

	UClass* GetExpectedClass(const EStyleKind Kind)
	{
		switch (Kind)
		{
		case EStyleKind::Corridor: return ULevelCorridorStyle::StaticClass();
		case EStyleKind::BigArena:
		case EStyleKind::SmallArena: return ULevelArenaStyle::StaticClass();
		case EStyleKind::Shop: return ULevelShopStyle::StaticClass();
		case EStyleKind::Elevator: return ULevelElevatorStyle::StaticClass();
		default: return ULevelRoomStyle::StaticClass();
		}
	}

	/** The style's own tiles (not the shared cores / structures) and their prefabs are in its scope. */
	void CheckSet(FAutomationTestBase& Test, const FStyle& Style, const ULevelTileSet& Set)
	{
		for (const ULevelTile* Tile : Set.GetTiles())
		{
			if (!Tile || Tile->IsA<ULevelCoreTile>() || Tile->IsA<ULevelStructureTile>())
			{
				continue;
			}
			Test.TestTrue(Style.Name + TEXT(": own tile ") + Tile->GetName(), IsOwn(Tile, Style));
			const UClass* Prefab = Tile->Prefab.LoadSynchronous();
			const bool bOwnPrefab = Prefab && Cast<UBlueprint>(Prefab->ClassGeneratedBy) && IsOwn(Prefab->ClassGeneratedBy, Style);
			Test.TestTrue(Style.Name + TEXT(": own prefab of ") + Tile->GetName(), bOwnPrefab);
		}
		for (const FLevelSlotObjectEntry& Entry : Set.SlotObjects)
		{
			Test.TestTrue(Style.Name + TEXT(": own slot object"), IsOwn(Entry.Object, Style));
		}
	}

	void CheckKind(FAutomationTestBase& Test, const FStyle& Style, const ULevelRoomStyle& Asset)
	{
		const ULevelTileSet* Set = Asset.TileSet;
		if (const ULevelArenaStyle* Arena = Cast<ULevelArenaStyle>(&Asset))
		{
			Test.TestNotNull(Style.Name + TEXT(": encounter"), Arena->Encounter.Get());
			Test.TestTrue(Style.Name + TEXT(": height"), Style.Kind != EStyleKind::BigArena || Arena->Height == Style.Height);
			Test.TestNotNull(Style.Name + TEXT(": spawn point tile"), Set ? Set->FindRole(ELevelTileRole::SpawnPoint) : nullptr);
		}
		if (const ULevelElevatorStyle* Elevator = Cast<ULevelElevatorStyle>(&Asset))
		{
			Test.TestFalse(Style.Name + TEXT(": boss"), Elevator->BossClass.IsNull());
			Test.TestNotNull(Style.Name + TEXT(": exit tile"), Set ? Set->FindRole(ELevelTileRole::Exit) : nullptr);
		}
		if (Style.Kind == EStyleKind::Shop)
		{
			Test.TestNotNull(Style.Name + TEXT(": shop offer tile"), Set ? Set->FindRole(ELevelTileRole::ShopOffer) : nullptr);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeStyleAssetsTest, "TypicalShooter.RunBiomes.StyleAssets", RunBiomeStyleAssetsTest::Flags)
bool FRunBiomeStyleAssetsTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeStyleAssetsTest;
	for (const FStyle& Style : GetStyles())
	{
		const FString Path = BiomeContent::GetStylePath(Style);
		const ULevelRoomStyle* Asset = LoadObject<ULevelRoomStyle>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
		if (!TestNotNull(Style.Name + TEXT(": style asset ") + Path, Asset))
		{
			continue;
		}
		TestTrue(Style.Name + TEXT(": style class"), Asset->GetClass() == GetExpectedClass(Style.Kind));
		const ULevelTileSet* Set = Asset->TileSet;
		if (TestTrue(Style.Name + TEXT(": its own tile set"), IsOwn(Set, Style)))
		{
			TestTrue(Style.Name + TEXT(": floors"), Set->FindRole(ELevelTileRole::Floor) != nullptr);
			CheckSet(*this, Style, *Set);
		}
		CheckKind(*this, Style, *Asset);
	}
	return true;
}

#endif
