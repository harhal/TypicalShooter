// Tests for the asset editor window of a level tile style (LevelTiles R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileStyleAssetEditor.h"
#include "Materials/Material.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorStyleEditorTest, "TypicalShooter.LevelTileEditor.StyleEditor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorStyleEditorTest::RunTest(const FString& Parameters)
{
	UPackage* Package = CreatePackage(TEXT("/Temp/LevelTileStyleEditorTest/DA_TileStyle_Test"));
	ULevelTileStyle* Style = NewObject<ULevelTileStyle>(Package, TEXT("DA_TileStyle_Test"), RF_Public | RF_Standalone | RF_Transactional);
	Style->Theme.WallMaterial = NewObject<UMaterial>();

	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Style);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Style, false);
	const bool bOurs = Instance && Instance->GetEditorName() == FLevelTileStyleAssetEditor::ToolkitName;
	TestTrue(TEXT("The style opens in the style editor"), bOurs);
	if (bOurs)
	{
		FLevelTileStyleAssetEditor* Editor = static_cast<FLevelTileStyleAssetEditor*>(Instance);
		const ALevelStylePreview* Preview = Editor->GetScene().GetStylePreview();
		TestTrue(TEXT("The mini layout is built from the template set in the style"),
			Preview && Preview->Style == Style && Preview->GetPieces().Num() > 50);
		TestTrue(TEXT("No colours: no issues"), Editor->GetIssues().IsEmpty());

		FProperty* Property = ULevelTileStyle::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ULevelTileStyle, Theme));
		Style->PreEditChange(Property);
		Style->Theme.bBaseColor = true;
		FPropertyChangedEvent Event(Property, EPropertyChangeType::ValueSet);
		Style->PostEditChangeProperty(Event);
		TestEqual(TEXT("An edit rebuilds the style's issues"), Editor->GetIssues().Num(), LevelTileValidation::CheckStyle(*Style).Num());
		TestTrue(TEXT("... a colour its wall material cannot take"), Editor->GetIssues().Num() > 0);
		TestTrue(TEXT("... and the layout again"), Editor->GetScene().GetStylePreview() && Editor->GetScene().GetStylePreview()->GetPieces().Num() > 50);
	}
	Editors->CloseAllEditorsForAsset(Style);
	Style->ClearFlags(RF_Public | RF_Standalone);
	Style->MarkAsGarbage();
	return true;
}

#endif
