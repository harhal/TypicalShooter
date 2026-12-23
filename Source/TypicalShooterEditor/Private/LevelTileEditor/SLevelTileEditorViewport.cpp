#include "SLevelTileEditorViewport.h"

#include "EditorViewportClient.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"

void SLevelTileEditorViewport::Construct(const FArguments& InArgs, const TSharedRef<FLevelTileEditorScene>& InScene)
{
	Scene = InScene;
	SEditorViewport::Construct(SEditorViewport::FArguments());
}

TSharedRef<FEditorViewportClient> SLevelTileEditorViewport::MakeEditorViewportClient()
{
	Client = MakeShared<FEditorViewportClient>(nullptr, Scene.Get(), SharedThis(this));
	Client->SetRealtime(true);
	Client->SetViewMode(VMI_Lit);
	Client->EngineShowFlags.SetGrid(true);
	// Auto exposure never settles in the small preview scene: frames jumped between dark and bright.
	Client->ExposureSettings.bFixed = true;
	Client->ExposureSettings.FixedEV100 = 0.f;
	return Client.ToSharedRef();
}

void SLevelTileEditorViewport::Frame(const FBox& Bounds)
{
	if (!Client || !Bounds.IsValid)
	{
		return;
	}
	const ULevelTileEditorSettings& Settings = ULevelTileEditorSettings::Get();
	const FVector Center = Bounds.GetCenter();
	const double Radius = FMath::Max(Bounds.GetExtent().Size(), Settings.MinViewRadius);
	const FVector Eye = Center + Settings.ViewFrom.GetSafeNormal() * Radius * Settings.ViewDistance;
	Client->SetViewLocation(Eye);
	Client->SetViewRotation((Center - Eye).Rotation());
	Client->SetLookAtLocation(Center);
	Client->Invalidate();
}
