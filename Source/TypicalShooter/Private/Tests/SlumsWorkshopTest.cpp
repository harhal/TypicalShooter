// The slums workshop map in the editor (SlumsBiome R4): its style preview shows the mini layout, every tile preview its
// tile without issues. In a rendering editor it saves Saved/Screenshots/WindowsEditor/SlumsWorkshop_Style.png,
// _Tiles1..3.png and _Core1..5.png (the room cores' row). Loads Lvl_FirstPerson back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "SceneShotTestUtils.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace SlumsWorkshopTest
{
	const TCHAR* WorkshopMap = TEXT("/Game/LevelGen/Slums/Lvl_SlumsWorkshop");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");
	/** The tile row of the workshop (ApplySlumsWorkshop.cpp). */
	const FVector TileRowStart(-6000.0, -3000.0, 0.0);
	constexpr double TileStep = 1600.0;
	/** The room cores' row (ApplySlumsWorkshop.cpp). */
	const FVector CoreRowStart(-10000.0, -3000.0, 0.0);
	constexpr double CoreStep = 3200.0;
	constexpr int32 CoreCount = 5;

	/** A shot of tiles First.. (about five) from their inner side. */
	void ShootTiles(UWorld& World, FAutomationTestBase& Test, const int32 First, const TCHAR* Name)
	{
		const FVector Middle = TileRowStart + FVector(0.0, TileStep * (First + 2), 0.0);
		SceneShotTest::SaveShot(World, Test, Middle + FVector(-2600.0, 0.0, 1700.0), Middle + FVector(0.0, 0.0, 200.0), Name);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSlumsWorkshopFlowTest, "TypicalShooter.LevelTiles.SlumsWorkshopFlow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSlumsWorkshopFlowTest::RunTest(const FString& Parameters)
{
	using namespace SlumsWorkshopTest;
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(WorkshopMap));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		if (!TestNotNull(TEXT("Editor world"), World))
		{
			return true;
		}
		int32 StylePreviews = 0, TilePreviews = 0;
		for (TActorIterator<ALevelStylePreview> It(World); It; ++It)
		{
			++StylePreviews;
			TestTrue(TEXT("The style preview shows its mini layout"), It->GetPieces().Num() > 50);
		}
		for (TActorIterator<ALevelTilePreview> It(World); It; ++It)
		{
			++TilePreviews;
			TestTrue(FString::Printf(TEXT("%s shows its tile"), *It->GetActorLabel()), It->GetPrefabActor() != nullptr);
			TestTrue(FString::Printf(TEXT("%s has no issues: %s"), *It->GetActorLabel(), *FString::Join(It->Issues, TEXT("; "))), It->Issues.IsEmpty());
		}
		TestEqual(TEXT("One style preview"), StylePreviews, 1);
		TestTrue(TEXT("Tile previews"), TilePreviews > 0);
		if (FApp::CanEverRender())
		{
			SceneShotTest::SaveShot(*World, *this, FVector(-2500.0, -3500.0, 3200.0), FVector(1800.0, 600.0, 0.0), TEXT("SlumsWorkshop_Style"));
			ShootTiles(*World, *this, 0, TEXT("SlumsWorkshop_Tiles1"));
			ShootTiles(*World, *this, 5, TEXT("SlumsWorkshop_Tiles2"));
			ShootTiles(*World, *this, 10, TEXT("SlumsWorkshop_Tiles3"));
			for (int32 Index = 0; Index < CoreCount; ++Index)
			{
				const FVector Core = CoreRowStart + FVector(0.0, CoreStep * Index, 0.0);
				SceneShotTest::SaveShot(*World, *this, Core + FVector(-1500.0, -1300.0, 1900.0), Core + FVector(300.0, 300.0, 0.0),
					*FString::Printf(TEXT("SlumsWorkshop_Core%d"), Index + 1));
			}
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
