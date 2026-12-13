// Tests of the generated slums biome content (SlumsBiome): run after -run=ApplyLevelGenContent.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Materials/MaterialInstance.h"

namespace SlumsBiomeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* StylePath = TEXT("/Game/LevelGen/Slums/DA_TileStyle_Slums.DA_TileStyle_Slums");
	const TCHAR* TexturedPath = TEXT("/Game/LevelGen/Slums/M_LevelTheme_Textured.M_LevelTheme_Textured");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsStyleValidTest, "TypicalShooter.LevelTiles.SlumsStyleValid", SlumsBiomeTest::Flags)
bool FSlumsStyleValidTest::RunTest(const FString& Parameters)
{
	using namespace SlumsBiomeTest;
	const ULevelTileStyle* Style = LoadObject<ULevelTileStyle>(nullptr, StylePath);
	if (!TestNotNull(TEXT("The slums style exists"), Style))
	{
		return false;
	}
	TestEqual(TEXT("No style issues"), LevelTileValidation::CheckStyle(*Style).Num(), 0);
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Wall, ELevelTileRole::Ramp, ELevelTileRole::Stripe})
	{
		const UMaterialInstance* Instance = Cast<UMaterialInstance>(Style->Theme.GetMaterial(Role).LoadSynchronous());
		UTexture* Texture = nullptr;
		TestTrue(FString::Printf(TEXT("Role %d: a textured theme material with a kit texture"), static_cast<int32>(Role)),
			Instance && Instance->Parent && Instance->Parent->GetPathName() == TexturedPath
			&& Instance->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Kit.Diffuse")), Texture) && Texture
			&& Texture->GetPathName().StartsWith(TEXT("/Game/PA_UrbanCity/")));
	}
	return true;
}

#endif
