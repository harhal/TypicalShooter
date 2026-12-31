#include "SItemProblemList.h"

#include "EditorLook/EditorLook.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SItemProblemList::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		.Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SAssignNew(Rows, SVerticalBox)
		]
	];
	SetProblems({});
}

void SItemProblemList::SetProblems(const TArray<FString>& Problems)
{
	Rows->ClearChildren();
	RowCount = Problems.Num();
	for (const FString& Problem : Problems)
	{
		AddRow(EVisibility::Visible, FText::FromString(Problem));
	}
	if (Problems.IsEmpty())
	{
		AddRow(EVisibility::Collapsed, UItemEditorSettings::GetText(EItemEditorText::NoProblems));
	}
}

void SItemProblemList::AddRow(const EVisibility IconVisibility, const FText& Text)
{
	Rows->AddSlot()
	.AutoHeight()
	.Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::Tiny))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::None, EEditorSpace::Medium, EEditorSpace::None))
		[
			SNew(SImage).Image(EditorLook::GetBrush(EEditorIcon::Error)).Visibility(IconVisibility)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(STextBlock).Text(Text).AutoWrapText(true)
		]
	];
}
