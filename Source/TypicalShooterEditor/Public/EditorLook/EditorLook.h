// Distances between the parts of the project's own editor windows, by role (UEditorLookSettings).

#pragma once

#include "CoreMinimal.h"
#include "EditorLook/EditorLookSettings.h"
#include "Layout/Margin.h"

namespace EditorLook
{
	TYPICALSHOOTEREDITOR_API float Space(EEditorSpace Space);

	TYPICALSHOOTEREDITOR_API FMargin Padding(EEditorSpace All);
	TYPICALSHOOTEREDITOR_API FMargin Padding(EEditorSpace Horizontal, EEditorSpace Vertical);
	TYPICALSHOOTEREDITOR_API FMargin Padding(EEditorSpace Left, EEditorSpace Top, EEditorSpace Right, EEditorSpace Bottom);
}
