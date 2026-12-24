#include "EditorLook/EditorLook.h"

#include "Styling/AppStyle.h"

float EditorLook::Space(const EEditorSpace Space)
{
	const float* Pixels = UEditorLookSettings::Get().Spaces.Find(Space);
	return Pixels ? *Pixels : 0.f;
}

const FSlateBrush* EditorLook::GetBrush(const EEditorIcon Icon)
{
	return FAppStyle::GetBrush(UEditorLookSettings::Get().Icons.FindRef(Icon));
}

FSlateIcon EditorLook::GetIcon(const EEditorIcon Icon)
{
	return FSlateIcon(FAppStyle::GetAppStyleSetName(), UEditorLookSettings::Get().Icons.FindRef(Icon));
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
