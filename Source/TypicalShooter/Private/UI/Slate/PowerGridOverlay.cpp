#include "UI/Slate/PowerGridOverlay.h"

#include "HhGridFunctions.h"
#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"

namespace PowerGridOverlay
{
	FVector2D GetCellCenter(const FHhAxialCoord& Coord, const float HexSize, const FVector2D& LocalSize)
	{
		return LocalSize * 0.5f + UHhGridFunctions::HexAxialCoordToPoint(Coord, HexSize);
	}

	TPair<FVector2D, FVector2D> GetFaceSpoke(const FVector2D& Center, const float HexSize, const EHexFace Face)
	{
		// Pointy-top hex: face N looks N steps clockwise from the right (screen Y points down).
		const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * static_cast<int32>(Face));
		const float Apothem = HexSize * FMath::Sqrt(3.f) * 0.5f;
		return { Center, Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Apothem };
	}

	FText GetPowerLabel(const FPowerCellDisplay& Cell)
	{
		FText Label = Cell.Type == EPowerItemType::Receiver
			? FText::Format(UInventoryUISettings::Get().ReceiverLabelFormat, Cell.Power, Cell.RequiredPower)
			: FText::AsNumber(Cell.Power);
		if (Cell.Charge.IsSet())
		{
			Label = FText::Format(UInventoryUISettings::Get().SourceLabelFormat, Label, FText::AsNumber(Cell.Charge->X), FText::AsNumber(Cell.Charge->Y));
		}
		return Label;
	}

	FText GetSlotLabel(const FHhAxialCoord& Location)
	{
		const TOptional<EReceiverSlot> Slot = ReceiverSlots::GetSlotAt(Location);
		return Slot.IsSet() ? UInventoryUISettings::Get().SlotMarks.FindRef(Slot.GetValue()) : FText::GetEmpty();
	}
}

FLinearColor PowerGridOverlay::PoweredColor()
{
	return HudStyle::Color(EHudColor::Player);
}

FLinearColor PowerGridOverlay::UnpoweredColor()
{
	return HudStyle::Color(EHudColor::TextDim);
}

FLinearColor PowerGridOverlay::SlotColor()
{
	return HudStyle::Color(EHudColor::Interactive);
}
