// Content test of the run's room style assets (RunBiomes R3, ContentLayout R2; edited by hand): every style of the run's
// biomes has its own tile set with floors, its own tiles, prefabs and slot objects in its scope (cores / structures are
// shared), and what its kind of room needs (arena: encounter + spawn point; lift: boss + exit; shop: offer).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Blueprint.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Tests/RunContentTestFixture.h"

namespace RunBiomeStyleAssetsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The object is the style's own asset: in the style's scope (its tier / biome / room folders). */
	bool IsOwn(const UObject* Object, const ULevelRoomStyle& Style)
	{
		return Object && RunContentTest::GetScope(Object) == RunContentTest::GetScope(&Style);
	}

	void CheckSet(FAutomationTestBase& Test, const ULevelRoomStyle& Style, const ULevelTileSet& Set)
	{
		const FString What = Style.GetName();
		for (const ULevelTile* Tile : Set.GetTiles())
		{
			if (!Tile || Tile->IsA<ULevelCoreTile>() || Tile->IsA<ULevelStructureTile>())
			{
				continue;
			}
			Test.TestTrue(What + TEXT(": own tile ") + Tile->GetName(), IsOwn(Tile, Style));
			const UClass* Prefab = Tile->Prefab.LoadSynchronous();
			const bool bOwnPrefab = Prefab && Cast<UBlueprint>(Prefab->ClassGeneratedBy) && IsOwn(Prefab->ClassGeneratedBy, Style);
			Test.TestTrue(What + TEXT(": own prefab of ") + Tile->GetName(), bOwnPrefab);
		}
		for (const FLevelSlotObjectEntry& Entry : Set.SlotObjects)
		{
			Test.TestTrue(What + TEXT(": own slot object"), IsOwn(Entry.Object, Style));
		}
	}

	void CheckKind(FAutomationTestBase& Test, const ULevelRoomStyle& Style)
	{
		const FString What = Style.GetName();
		const ULevelTileSet* Set = Style.TileSet;
		if (const ULevelArenaStyle* Arena = Cast<ULevelArenaStyle>(&Style))
		{
			Test.TestNotNull(What + TEXT(": encounter"), Arena->Encounter.Get());
			Test.TestNotNull(What + TEXT(": spawn point tile"), Set ? Set->FindRole(ELevelTileRole::SpawnPoint) : nullptr);
		}
		if (const ULevelElevatorStyle* Elevator = Cast<ULevelElevatorStyle>(&Style))
		{
			Test.TestFalse(What + TEXT(": boss"), Elevator->BossClass.IsNull());
			Test.TestNotNull(What + TEXT(": exit tile"), Set ? Set->FindRole(ELevelTileRole::Exit) : nullptr);
		}
		if (Style.IsA<ULevelShopStyle>())
		{
			Test.TestTrue(What + TEXT(": shop offer"), Set && LevelSlotObjects::HasObject(*Set, ELevelSlotKind::ShopOffer));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeStyleAssetsTest, "TypicalShooter.RunBiomes.StyleAssets", RunBiomeStyleAssetsTest::Flags)
bool FRunBiomeStyleAssetsTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeStyleAssetsTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	TArray<const ULevelRoomStyle*> Styles;
	for (const bool bFinale : {false, true})
	{
		for (const ULevelBiome* Biome : RunContentTest::GetBiomes(*Run, bFinale))
		{
			for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
			{
				Styles.AddUnique(Style);
			}
		}
	}
	TestFalse(TEXT("The run has room styles"), Styles.IsEmpty());
	for (const ULevelRoomStyle* Style : Styles)
	{
		const ULevelTileSet* Set = Style->TileSet;
		if (TestTrue(Style->GetName() + TEXT(": its own tile set"), IsOwn(Set, *Style)))
		{
			TestTrue(Style->GetName() + TEXT(": floors"), Set->FindRole(ELevelTileRole::Floor) != nullptr);
			CheckSet(*this, *Style, *Set);
		}
		CheckKind(*this, *Style);
	}
	return true;
}

#endif
