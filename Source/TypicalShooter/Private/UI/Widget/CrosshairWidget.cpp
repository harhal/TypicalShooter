#include "UI/Widget/CrosshairWidget.h"

#include "Shooting/HitMarkerComponent.h"
#include "UI/Style/HudStyle.h"

FLinearColor UCrosshairWidget::GetColor() const
{
	return HudStyle::Color(EHudColor::Player);
}

void UCrosshairWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	HandlePawnChanged(nullptr);
	Crosshair.Reset();
}

TSharedRef<SWidget> UCrosshairWidget::RebuildWidget()
{
	Crosshair = SNew(SPixelCrosshair)
		.Shape(Shape)
		.Color(GetColor());
	FollowOwningPawn();
	return Crosshair.ToSharedRef();
}

void UCrosshairWidget::HandlePawnChanged(APawn* Pawn)
{
	if (UHitMarkerComponent* Old = FollowedMarkers.Get())
	{
		Old->GetHitMarkerDelegate().Remove(MarkerHandle);
	}
	FollowedMarkers = UHitMarkerComponent::FindFor(Pawn);
	if (UHitMarkerComponent* New = FollowedMarkers.Get())
	{
		MarkerHandle = New->GetHitMarkerDelegate().AddUObject(this, &UCrosshairWidget::ShowHitMarker);
	}
}

void UCrosshairWidget::ShowHitMarker(const FHitMarker& Marker) const
{
	if (Crosshair.IsValid())
	{
		Crosshair->ShowHitMarker(Marker, FPlatformTime::Seconds());
	}
}
