// Floors are drawn with instanced meshes: a material without that usage works in the editor (it turns the usage on by
// itself, unsaved), a packaged game draws the default material instead.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "Materials/Material.h"

namespace LevelTilesFloorMaterialsTest
{
	/** Materials of the prefab's own instanced meshes. */
	void AddOwn(UClass* Prefab, TSet<UMaterialInterface*>& Materials)
	{
		AActor::ForEachComponentOfActorClassDefault<UInstancedStaticMeshComponent>(Prefab, [&Materials](const UInstancedStaticMeshComponent* Mesh)
		{
			Materials.Append(Mesh->GetMaterials());
			return true;
		});
	}

	/** What the run's themes and styles put on a floor. */
	void AddRun(TSet<UMaterialInterface*>& Materials)
	{
		const URunDefinition* Run = RunContentTest::LoadRun();
		for (const bool bFinale : {false, true})
		{
			for (const ULevelBiome* Biome : Run ? RunContentTest::GetBiomes(*Run, bFinale) : TArray<const ULevelBiome*>())
			{
				for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
				{
					Materials.Add(LevelRoomStyles::GetMaterial(Biome->Theme, Style, ELevelTileRole::Floor).LoadSynchronous());
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesFloorMaterialsTest, "TypicalShooter.LevelTiles.FloorMaterials",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesFloorMaterialsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesFloorMaterialsTest;
	TSet<UMaterialInterface*> Materials;
	for (UClass* Prefab : RunContentTest::GetPrefabs(ELevelTileRole::Floor))
	{
		AddOwn(Prefab, Materials);
	}
	TestFalse(TEXT("Floors have instanced meshes"), Materials.IsEmpty());
	AddRun(Materials);
	Materials.Remove(nullptr);
	for (const UMaterialInterface* Material : Materials)
	{
		const UMaterial* Base = Material->GetMaterial();
		TestTrue(FString::Printf(TEXT("%s (%s) may be used with instanced static meshes"), *Material->GetName(), *Base->GetName()),
			Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes));
	}
	return true;
}

#endif
