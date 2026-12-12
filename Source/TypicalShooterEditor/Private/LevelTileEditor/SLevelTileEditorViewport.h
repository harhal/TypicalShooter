// The viewport of the level tile asset editors: an orbiting camera on the editor's preview scene.

#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"

class FLevelTileEditorScene;

class SLevelTileEditorViewport : public SEditorViewport
{
public:
	SLATE_BEGIN_ARGS(SLevelTileEditorViewport) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FLevelTileEditorScene>& InScene);

	/** Puts the camera where Bounds fit in view. */
	void Frame(const FBox& Bounds);

protected:
	virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;

private:
	TSharedPtr<FLevelTileEditorScene> Scene;
	TSharedPtr<FEditorViewportClient> Client;
};
