// The tile editor viewport keeps a steady image (LevelTiles R10): auto exposure made frames jump between dark and
// bright in the small preview scene. Orbits the camera, holds it and compares frames; needs a rendering editor.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "EditorViewportClient.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"
#include "../LevelTileEditor/SLevelTileEditorViewport.h"
#include "Slate/SceneViewport.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tests/TileTestContent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorStableExposureTest, "TypicalShooter.LevelTileEditor.StableExposure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorStableExposureTest::RunTest(const FString& Parameters)
{
	ULevelTileSet* Set = GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Set);
	FLevelTileSetAssetEditor* Editor = static_cast<FLevelTileSetAssetEditor*>(Editors->FindEditorForAsset(Set, false));
	if (!TestNotNull(TEXT("The grey set opens in its editor"), Editor))
	{
		return false;
	}
	Editor->SelectTile(TileTestContent::GetPrefab(ELevelTileRole::Elevator));
	if (!FApp::CanEverRender())
	{
		Editors->CloseAllEditorsForAsset(Set);
		return true;
	}
	struct FState { int32 Frame = 0; TArray<FColor> Prev; FVector Center; double Radius = 0; double Yaw = 0; double MaxHoldDiff = 0; double MinLum = 255; double MaxLum = 0; };
	TSharedRef<FState> State = MakeShared<FState>();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Editor, State, Set]
	{
		const TSharedPtr<SLevelTileEditorViewport> View = Editor->GetViewport();
		FEditorViewportClient* Client = View->GetViewportClient().Get();
		FSceneViewport* Scene = View->GetSceneViewport().Get();
		if (State->Frame == 0)
		{
			State->Center = Client->GetLookAtLocation();
			State->Radius = (Client->GetViewLocation() - State->Center).Size();
			State->Yaw = (Client->GetViewLocation() - State->Center).Rotation().Yaw;
		}
		TArray<FColor> Pixels;
		if (State->Frame > 30 && Scene->ReadPixels(Pixels))
		{
			double Lum = 0, Diff = 0;
			for (int32 i = 0; i < Pixels.Num(); ++i)
			{
				Lum += Pixels[i].R * 0.3 + Pixels[i].G * 0.59 + Pixels[i].B * 0.11;
				if (State->Prev.Num() == Pixels.Num())
				{
					Diff += FMath::Abs(int32(Pixels[i].R) - State->Prev[i].R) + FMath::Abs(int32(Pixels[i].G) - State->Prev[i].G);
				}
			}
			if (State->Frame > 120 && State->Prev.Num() == Pixels.Num())
			{
				State->MaxHoldDiff = FMath::Max(State->MaxHoldDiff, Diff / Pixels.Num());
			}
			State->MinLum = FMath::Min(State->MinLum, Lum / Pixels.Num());
			State->MaxLum = FMath::Max(State->MaxLum, Lum / Pixels.Num());
			State->Prev = Pixels;
		}
		// Frames 30..110: orbit 1 degree per frame; 110..150: hold still.
		if (State->Frame >= 30 && State->Frame < 110)
		{
			State->Yaw += 1.0;
			const FVector Dir = FRotator(35.0, State->Yaw, 0.0).Vector();
			const FVector Eye = State->Center + Dir * State->Radius;
			Client->SetViewLocation(Eye);
			Client->SetViewRotation((State->Center - Eye).Rotation());
		}
		Client->Invalidate();
		if (++State->Frame < 150)
		{
			return false;
		}
		AddInfo(FString::Printf(TEXT("Brightness %.1f..%.1f, still frames differ by %.3f"), State->MinLum, State->MaxLum, State->MaxHoldDiff));
		TestTrue(TEXT("A still camera keeps a still image"), State->MaxHoldDiff < 2.0);
		TestTrue(TEXT("Brightness stays steady while orbiting"), State->MaxLum - State->MinLum < 30.0);
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Set);
		return true;
	}));
	return true;
}

#endif
