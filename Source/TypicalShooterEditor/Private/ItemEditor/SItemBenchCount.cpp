#include "SItemBenchCount.h"

#include "EditorLook/EditorLook.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemBenchText.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SItemBenchCount::Construct(const FArguments& InArgs, UItemBench& InBench)
{
	Bench = &InBench;
	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SAssignNew(Rows, SVerticalBox)
		]
	];
	InBench.OnCounted.AddSP(this, &SItemBenchCount::Refresh);
	Refresh();
}

void SItemBenchCount::Refresh()
{
	Rows->ClearChildren();
	const int32 Count = Bench.IsValid() ? Bench->GetNodes().Num() : 0;
	for (int32 Node = 0; Node < Count; ++Node)
	{
		AddItem(Node);
	}
	if (Count == 0)
	{
		AddText(UItemEditorSettings::GetText(EItemEditorText::BenchEmpty), UItemEditorSettings::Get().BenchTextFont);
	}
}

void SItemBenchCount::AddItem(const int32 Node)
{
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	AddText(ItemBenchText::GetName(*Bench, Node), Look.BenchNameFont);
	for (const FItemBenchLine& Line : ItemBenchText::GetLines(*Bench, Node))
	{
		Rows->AddSlot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny, EEditorSpace::None, EEditorSpace::None))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(Look.BenchPropertyShare)[SNew(STextBlock).Text(Line.Property)]
			+ SHorizontalBox::Slot().FillWidth(Look.BenchValueShare)[SNew(STextBlock).Text(Line.Value)]
			+ SHorizontalBox::Slot().FillWidth(1.f - Look.BenchPropertyShare - Look.BenchValueShare)
			[
				SNew(STextBlock).Text(Line.Parts).AutoWrapText(true).ColorAndOpacity(FSlateColor::UseSubduedForeground())
			]
		];
	}
	const FText Traits = ItemBenchText::GetTraits(*Bench, Node);
	if (!Traits.IsEmpty())
	{
		AddText(Traits, Look.BenchTextFont);
	}
}

void SItemBenchCount::AddText(const FText& Text, const FName Style)
{
	Rows->AddSlot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::Small))
	[
		SNew(STextBlock).Text(Text).Font(FAppStyle::GetFontStyle(Style)).AutoWrapText(true)
	];
}
