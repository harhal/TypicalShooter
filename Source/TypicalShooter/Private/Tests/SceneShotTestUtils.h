// An unlit scene capture saved as a PNG under Saved/Screenshots (visual checks of level content in a rendering editor).

#pragma once

#include "CoreMinimal.h"
#include "AssetCompilingManager.h"
#include "ContentStreaming.h"
#include "ImageUtils.h"
#include "ShaderCompiler.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

namespace SceneShotTest
{
	/** An unlit shot from Eye at Target, saved as Name.png. */
	inline void SaveShot(UWorld& World, FAutomationTestBase& Test, const FVector& Eye, const FVector& Target, const TCHAR* Name)
	{
		// New materials compile and big textures stream in the background: a shot before they finish shows stand-ins.
		FAssetCompilingManager::Get().FinishAllCompilation();
		if (GShaderCompilingManager)
		{
			GShaderCompilingManager->FinishAllCompilation();
		}
		IStreamingManager::Get().StreamAllResources(10.f);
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
