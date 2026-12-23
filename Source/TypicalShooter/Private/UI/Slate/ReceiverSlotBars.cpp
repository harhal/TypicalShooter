#include "UI/Slate/ReceiverSlotBars.h"

#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SReceiverSlotBars::Construct(const FArguments& InArgs)
{
	BarStyle.Init();
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[BuildRow(EReceiverSlot::Weapon, InArgs)]
		+ SVerticalBox::Slot().AutoHeight()[BuildRow(EReceiverSlot::Grenade, InArgs)]
		+ SVerticalBox::Slot().AutoHeight()[BuildRow(EReceiverSlot::Shield, InArgs)]
	];
}

TSharedRef<SWidget> SReceiverSlotBars::BuildRow(const EReceiverSlot Slot, const FArguments& InArgs)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	const float Line = HudStyle::Space(EHudSpace::Line);
	const FMargin ColumnPadding(0.f, Line, HudStyle::Space(EHudSpace::Group), Line);
	return SNew(SHorizontalBox)
		.Visibility(this, &SReceiverSlotBars::GetRowVisibility, Slot)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(ColumnPadding)
		[
			SNew(SBox)
			.MinDesiredWidth(Settings.SlotNameWidth)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(InArgs._FontRole))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
				.Text(Settings.SlotNames.FindRef(Slot))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(ColumnPadding)
		[
			SNew(SBox)
			.MinDesiredWidth(Settings.SlotStatusWidth)
			[
				SNew(STextBlock)
				.Font(HudStyle::Font(InArgs._FontRole))
				.ColorAndOpacity(this, &SReceiverSlotBars::GetColor, Slot)
				.Text(this, &SReceiverSlotBars::GetStatusText, Slot)
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			HudBar::Make(BarStyle, InArgs._BarSize, Settings.BarFrame,
				TAttribute<TOptional<float>>::CreateLambda([WeakThis = SharedThis(this).ToWeakPtr(), Slot]()
				{
					const TSharedPtr<SReceiverSlotBars> Pinned = StaticCastSharedPtr<SReceiverSlotBars>(WeakThis.Pin());
					return TOptional<float>(Pinned ? Pinned->GetDisplayedFraction(Slot, FPlatformTime::Seconds()) : 0.f);
				}),
				TAttribute<FSlateColor>::CreateSP(this, &SReceiverSlotBars::GetColor, Slot))
		];
}

void SReceiverSlotBars::SetSlot(const EReceiverSlot Slot, const FReceiverSlotStatus& Status)
{
	Slots.Add(Slot, { Status, FPlatformTime::Seconds() });
}

SReceiverSlotBars::FShownSlot SReceiverSlotBars::Find(const EReceiverSlot Slot) const
{
	const FShownSlot* Shown = Slots.Find(Slot);
	return Shown ? *Shown : FShownSlot();
}

float SReceiverSlotBars::GetDisplayedFraction(const EReceiverSlot Slot, const double Now) const
{
	const FShownSlot Shown = Find(Slot);
	const float Elapsed = static_cast<float>(FMath::Max(Now - Shown.PushTime, 0.0));
	return FMath::Clamp(Shown.Status.Fraction + Shown.Status.FillRate * Elapsed, 0.f, 1.f);
}

double SReceiverSlotBars::GetPushTime(const EReceiverSlot Slot) const
{
	return Find(Slot).PushTime;
}

FSlateColor SReceiverSlotBars::GetColor(const EReceiverSlot Slot) const
{
	return HudColors::ForReceiverSlot(Find(Slot).Status);
}

EVisibility SReceiverSlotBars::GetRowVisibility(const EReceiverSlot Slot) const
{
	return Find(Slot).Status.State == EReceiverSlotState::Hidden ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
}

FText SReceiverSlotBars::GetStatusText(const EReceiverSlot Slot) const
{
	const FReceiverSlotStatus Status = Find(Slot).Status;
	switch (Status.State)
	{
	case EReceiverSlotState::NoPower: return UCombatHudSettings::Get().NoPowerText;
	case EReceiverSlotState::Cooldown: return Slot == EReceiverSlot::Weapon ? UCombatHudSettings::Get().ReloadText : FText::GetEmpty();
	case EReceiverSlotState::Ready:
		return Slot == EReceiverSlot::Weapon ? FText::Format(UCombatHudSettings::Get().MagazineFormat, Status.Rounds, Status.Magazine) : FText::GetEmpty();
	default: return FText::GetEmpty();
	}
}
