#include "ItemEditor/ItemEditorSettings.h"

const FText& UItemEditorSettings::GetText(const EItemEditorText Text)
{
	const FText* Found = Get().Texts.Find(Text);
	return Found ? *Found : FText::GetEmpty();
}
