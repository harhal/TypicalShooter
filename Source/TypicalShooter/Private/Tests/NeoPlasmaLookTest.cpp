// The look of NeoPlasma as authored (NeoPlasma R1, R14): a material that lost a texture, or that a Nanite mesh may not use, is
// drawn as the grey default one in the game, and nothing else tells about it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaLookTest, "TypicalShooter.NeoPlasma.Look.MaterialsAreWhole", ShootingTest::Flags)
bool FNeoPlasmaLookTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	FAssetRegistryModule::GetRegistry().GetAssetsByPath(TEXT("/Game/NeoPlasma"), Assets, true);
	int32 Checked = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UStaticMesh* Mesh = Cast<UStaticMesh>(Asset.GetAsset());
		if (!Mesh)
		{
			continue;
		}
		const UMaterialInterface* Material = Mesh->GetMaterial(0);
		if (!TestNotNull(FString::Printf(TEXT("%s has a material"), *Mesh->GetName()), Material))
		{
			continue;
		}
		++Checked;
		TestTrue(FString::Printf(TEXT("%s: its material works on Nanite if it is one"), *Mesh->GetName()),
			!Mesh->IsNaniteEnabled() || Material->GetMaterial()->GetUsageByFlag(MATUSAGE_Nanite));
		TArray<FMaterialParameterInfo> Infos;
		TArray<FGuid> Ids;
		Material->GetAllTextureParameterInfo(Infos, Ids);
		for (const FMaterialParameterInfo& Info : Infos)
		{
			UTexture* Texture = nullptr;
			TestTrue(FString::Printf(TEXT("%s: %s has its texture %s"), *Mesh->GetName(), *Material->GetName(), *Info.Name.ToString()),
				Material->GetTextureParameterValue(Info, Texture) && Texture);
		}
	}
	TestTrue(TEXT("There are meshes to look at"), Checked > 1);
	return true;
}

#endif
