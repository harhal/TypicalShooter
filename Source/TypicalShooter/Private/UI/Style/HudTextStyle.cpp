#include "UI/Style/HudTextStyle.h"

#include "Components/TextBlock.h"
#include "UI/Style/HudStyle.h"

void HudTextStyle::Apply(UTextBlock& Text, const EHudFont Role, const EHudColor Color)
{
	Text.SetFont(HudStyle::Font(Role));
	Text.SetColorAndOpacity(FSlateColor(HudStyle::Color(Color)));
}
