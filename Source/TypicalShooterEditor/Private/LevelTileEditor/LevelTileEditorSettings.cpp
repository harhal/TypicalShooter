#include "LevelTileEditor/LevelTileEditorSettings.h"

const FLevelTileEditorWindow& LevelTileEditorWindows::Get(const ELevelTileEditorWindow Window)
{
	static const FLevelTileEditorWindow Missing;
	const FLevelTileEditorWindow* Found = ULevelTileEditorSettings::Get().Windows.Find(Window);
	return Found ? *Found : Missing;
}
