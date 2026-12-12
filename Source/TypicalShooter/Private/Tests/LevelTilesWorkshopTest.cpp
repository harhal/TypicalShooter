// The tile workshop map in the editor (LevelTiles R7, R8, R9): opened, its style previews show both biomes' mini layouts
// and every tile preview shows its tile without issues. In a rendering editor it saves
// Saved/Screenshots/WindowsEditor/LevelTilesWorkshop_Style.png and _Tiles.png (unlit scene captures). Loads Lvl_FirstPerson back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "EngineUtils.h"
#include "ImageUtils.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace LevelTilesWorkshopTest
{
	const TCHAR* WorkshopMap = TEXT("/Game/LevelGen/Lvl_TileWorkshop");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");

	UWorld* GetEditorWorld()
	{
		return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	}

	/** An unlit shot from Eye at Target, saved as Name.png. */
	void SaveShot(UWorld& World, FAutomationTestBase& Test, const FVector& Eye, const FVector& Target, const TCHAR* Name)
	{
		UTextureRenderTarget2D* Image = NewObject<UTextureRenderTarget2D>();
		Image->InitAutoFormat(1600, 900);
		Image->UpdateResourceImmediate(true);
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		ASceneCapture2D* Capture = World.SpawnActor<ASceneCapture2D>(Eye, (Target - Eye).Rotation(), Params);
		USceneCaptureComponent2D* Component = Capture->GetCaptureComponent2D();
		Component->TextureTarget = Image;
		Component->FOVAngle = 70.f;
		Component->CaptureSource = SCS_FinalColorLDR;
		Component->bCaptureEveryFrame = false;
		// Editor show flags: the tile previews' lines are hidden in game. Unlit: the map has no baked sky for a capture.
		Component->ShowFlags = FEngineShowFlags(ESFIM_Editor);
		Component->ShowFlags.SetLighting(false);
		Component->ShowFlags.SetVolumes(false);
		Component->ShowFlags.SetBSP(false);
		Component->CaptureScene();
		const FString Dir = FPaths::ScreenShotDir();
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString File = Dir / FString(Name) + TEXT(".png");
		const TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*File));
		if (Writer && FImageUtils::ExportRenderTarget2DAsPNG(Image, *Writer))
		{
			Test.AddInfo(FString::Printf(TEXT("Saved %s"), *File));
		}
		World.DestroyActor(Capture);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesWorkshopTest, "TypicalShooter.LevelTiles.WorkshopFlow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLevelTilesWorkshopTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesWorkshopTest;
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(WorkshopMap));
	// Let the editor tick once: previews build after loading.
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = GetEditorWorld();
		if (!TestNotNull(TEXT("Editor world"), World))
		{
			return true;
		}
		int32 StylePreviews = 0, TilePreviews = 0;
		const ULevelTileSet* Set = nullptr;
		for (TActorIterator<ALevelStylePreview> It(World); It; ++It)
		{
			++StylePreviews;
			TestTrue(FString::Printf(TEXT("%s shows its mini layout"), *It->GetActorLabel()), It->GetPieces().Num() > 50);
		}
		for (TActorIterator<ALevelTilePreview> It(World); It; ++It)
		{
			++TilePreviews;
			Set = It->Set;
			TestTrue(FString::Printf(TEXT("%s shows its tile"), *It->GetActorLabel()), It->GetPrefabActor() != nullptr);
			TestTrue(FString::Printf(TEXT("%s has no issues: %s"), *It->GetActorLabel(), *FString::Join(It->Issues, TEXT("; "))), It->Issues.IsEmpty());
		}
		TestEqual(TEXT("Both biomes"), StylePreviews, 2);
		TestTrue(TEXT("A preview per tile of the set"), Set && TilePreviews == Set->Tiles.Num());
		if (FApp::CanEverRender())
		{
			SaveShot(*World, *this, FVector(-2500.0, -3500.0, 3200.0), FVector(1800.0, 600.0, 0.0), TEXT("LevelTilesWorkshop_Style"));
			SaveShot(*World, *this, FVector(-8800.0, 2000.0, 2600.0), FVector(-6000.0, 6000.0, 0.0), TEXT("LevelTilesWorkshop_Tiles"));
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
