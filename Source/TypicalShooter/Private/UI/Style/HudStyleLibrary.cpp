#include "UI/Style/HudStyleLibrary.h"

#include "UI/Style/HudStyle.h"

FLinearColor UHudStyleLibrary::GetHudColor(const EHudColor Color)
{
	return HudStyle::Color(Color);
}
