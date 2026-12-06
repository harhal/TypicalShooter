#include "UI/Slate/AmmoReserveCounter.h"

#include "Shooting/AmmoDisplay.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Text/STextBlock.h"

void SAmmoReserveCounter::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(STextBlock)
		.Font(HudStyle::Font(InArgs._FontRole))
		.ColorAndOpacity(HudStyle::Color(EHudColor::Player))
		.ShadowOffset(FVector2D(1.f, 1.f))
		.Text(this, &SAmmoReserveCounter::GetText)
	];
}

void SAmmoReserveCounter::SetReserves(const TArray<FHudAmmoReserve>& Reserves)
{
	Text = AmmoDisplay::FormatReserves(Reserves);
}
