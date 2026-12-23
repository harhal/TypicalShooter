#include "UI/Slate/PowerSourceList.h"

#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SPowerSourceList::Construct(const FArguments& InArgs)
{
	BarStyle.Init();
	FontRole = InArgs._FontRole;
	BarSize = InArgs._BarSize;
	ChildSlot
	[
		SAssignNew(Rows, SVerticalBox)
	];
}

void SPowerSourceList::SetSources(const TArray<FPowerSourceStatus>& Sources)
{
	const bool bCountChanged = Sources.Num() != Shown.Num();
	Shown = Sources;
	PushTime = FPlatformTime::Seconds();
	if (bCountChanged)
	{
		RebuildRows();
	}
}

void SPowerSourceList::RebuildRows()
{
	Rows->ClearChildren();
	for (int32 Index = 0; Index < Shown.Num(); ++Index)
	{
		Rows->AddSlot().AutoHeight()[BuildRow(Index)];
	}
}

TSharedRef<SWidget> SPowerSourceList::BuildRow(const int32 Index)
{
	const FSlateFontInfo Font = HudStyle::Font(FontRole);
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, HudStyle::Space(EHudSpace::Line), 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock)
				.Font(Font)
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
				.Text(this, &SPowerSourceList::GetName, Index)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(HudStyle::Space(EHudSpace::Group), 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Font(Font)
				.ColorAndOpacity(this, &SPowerSourceList::GetColor, Index)
				.Text(this, &SPowerSourceList::GetStatusText, Index)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, HudStyle::Space(EHudSpace::Line))
		[
			HudBar::Make(BarStyle, BarSize, UCombatHudSettings::Get().BarFrame,
				TAttribute<TOptional<float>>::CreateLambda([WeakThis = SharedThis(this).ToWeakPtr(), Index]()
				{
					const TSharedPtr<SPowerSourceList> Pinned = StaticCastSharedPtr<SPowerSourceList>(WeakThis.Pin());
					return TOptional<float>(Pinned ? Pinned->GetDisplayedFraction(Index, FPlatformTime::Seconds()) : 0.f);
				}),
				TAttribute<FSlateColor>::CreateSP(this, &SPowerSourceList::GetColor, Index))
		];
}

const FPowerSourceStatus* SPowerSourceList::Find(const int32 Index) const
{
	return Shown.IsValidIndex(Index) ? &Shown[Index] : nullptr;
}

FText SPowerSourceList::MakeStatusText(const FPowerSourceStatus& Status)
{
	switch (Status.State)
	{
	case EPowerSourceState::Refilling: return UCombatHudSettings::Get().RefillText;
	case EPowerSourceState::Waiting: return PowerSourceStatus::DescribeLack(Status.Refill);
	default: return FText::Format(UCombatHudSettings::Get().ChargesFormat, Status.Charge, Status.Capacity);
	}
}

FText SPowerSourceList::GetStatusText(const int32 Index) const
{
	const FPowerSourceStatus* Status = Find(Index);
	return Status ? MakeStatusText(*Status) : FText::GetEmpty();
}

FText SPowerSourceList::GetName(const int32 Index) const
{
	const FPowerSourceStatus* Status = Find(Index);
	return Status ? Status->Name.ToUpper() : FText::GetEmpty();
}

float SPowerSourceList::GetDisplayedFraction(const int32 Index, const double Now) const
{
	const FPowerSourceStatus* Status = Find(Index);
	const float Elapsed = static_cast<float>(FMath::Max(Now - PushTime, 0.0));
	return Status ? FMath::Clamp(Status->Fraction + Status->FillRate * Elapsed, 0.f, 1.f) : 0.f;
}

FSlateColor SPowerSourceList::GetColor(const int32 Index) const
{
	const FPowerSourceStatus* Status = Find(Index);
	return HudColors::ForPowerSource(Status ? Status->State : EPowerSourceState::Waiting);
}
