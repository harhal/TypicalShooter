#include "EditorLook/EditorLook.h"

float EditorLook::Space(const EEditorSpace Space)
{
	const float* Pixels = UEditorLookSettings::Get().Spaces.Find(Space);
	return Pixels ? *Pixels : 0.f;
}

FMargin EditorLook::Padding(const EEditorSpace All)
{
	return FMargin(Space(All));
}

FMargin EditorLook::Padding(const EEditorSpace Horizontal, const EEditorSpace Vertical)
{
	return FMargin(Space(Horizontal), Space(Vertical));
}

FMargin EditorLook::Padding(const EEditorSpace Left, const EEditorSpace Top, const EEditorSpace Right, const EEditorSpace Bottom)
{
	return FMargin(Space(Left), Space(Top), Space(Right), Space(Bottom));
}
