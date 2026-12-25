// The blueprint window of a level tile (TileActor R7, R8): every window that edits an ALevelTileActor blueprint gets the
// tile preview in its viewport and the tabs Issues and Cells (cores and structures).

#pragma once

#include "CoreMinimal.h"

class FLevelTileBlueprintPreview;
class UBlueprint;

namespace LevelTileBlueprintEditor
{
	/** Hooks into the engine's blueprint editor; of the module's startup and shutdown. */
	void Register();
	void Unregister();

	/** The preview of the window open for Blueprint; null without one. */
	TYPICALSHOOTEREDITOR_API TSharedPtr<FLevelTileBlueprintPreview> FindPreview(const UBlueprint& Blueprint);
}
