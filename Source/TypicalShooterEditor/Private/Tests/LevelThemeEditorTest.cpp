// Tests for the asset editor window of a level theme (LevelTiles R13, BiomeSettings R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelThemeAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Materials/Material.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorThemeEditorTest, "TypicalShooter.LevelTileEditor.ThemeEditor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorThemeEditorTest::RunTest(const FString& Parameters)
{
	UPackage* Package = CreatePackage(TEXT("/Temp/LevelThemeEditorTest/DA_Theme_Test"));
	ULevelTheme* Theme = NewObject<ULevelTheme>(Package, TEXT("DA_Theme_Test"), RF_Public | RF_Standalone | RF_Transactional);
	Theme->ThemeMaterial = NewObject<UMaterial>();

	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Theme);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Theme, false);
	const bool bOurs = Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Theme).Toolkit;
	TestTrue(TEXT("The theme opens in the theme editor"), bOurs);
	if (bOurs)
	{
		FLevelThemeAssetEditor* Editor = static_cast<FLevelThemeAssetEditor*>(Instance);
		const ALevelStylePreview* Preview = Editor->GetScene().GetStylePreview();
		TestTrue(TEXT("The mini layout is built from the template set in the theme"),
			Preview && Preview->Theme == Theme && Preview->GetPieces().Num() > 50);
		TestTrue(TEXT("No colours: no issues"), Editor->GetIssues().IsEmpty());

		FProperty* Property = ULevelTheme::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ULevelTheme, Colors));
		Theme->PreEditChange(Property);
		Theme->Colors.bBaseColor = true;
		FPropertyChangedEvent Event(Property, EPropertyChangeType::ValueSet);
		Theme->PostEditChangeProperty(Event);
		TestEqual(TEXT("An edit rebuilds the theme's issues"), Editor->GetIssues().Num(), LevelTileValidation::CheckTheme(*Theme).Num());
		TestTrue(TEXT("... a colour its master material cannot take"), Editor->GetIssues().Num() > 0);
		TestTrue(TEXT("... and the layout again"), Editor->GetScene().GetStylePreview() && Editor->GetScene().GetStylePreview()->GetPieces().Num() > 50);
	}
	Editors->CloseAllEditorsForAsset(Theme);
	Theme->ClearFlags(RF_Public | RF_Standalone);
	Theme->MarkAsGarbage();
	return true;
}

#endif
