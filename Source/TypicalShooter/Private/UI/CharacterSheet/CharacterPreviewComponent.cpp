#include "UI/CharacterSheet/CharacterPreviewComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Character.h"
#include "UI/Style/HudStyle.h"

namespace CharacterPreview
{
	/** Vertical extent the picture has to hold: a person with a margin, cm. */
	constexpr float VisibleHeight = 210.f;

	float GetHorizontalFov(const FIntPoint& Size)
	{
		const float Width = VisibleHeight * Size.X / Size.Y;
		return FMath::RadiansToDegrees(2.f * FMath::Atan(0.5f * Width / UCharacterPreviewComponent::Distance));
	}
}

UCharacterPreviewComponent::UCharacterPreviewComponent()
{
	PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	bCaptureEveryFrame = true;
	bCaptureOnMovement = false;
	ShowFlags.SetAtmosphere(false);
	ShowFlags.SetFog(false);
	ShowFlags.SetSkyLighting(false);
	ShowFlags.SetMotionBlur(false);
	ShowFlags.SetBloom(false);
	ShowFlags.SetEyeAdaptation(false);
	// The level's light changes from room to room: a fixed exposure for the preview's own lights.
	PostProcessBlendWeight = 1.f;
	PostProcessSettings.bOverride_AutoExposureMethod = true;
	PostProcessSettings.AutoExposureMethod = AEM_Manual;
	PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
}

UCharacterPreviewComponent* UCharacterPreviewComponent::Open(ACharacter& Character, const FIntPoint& TargetSize)
{
	UCharacterPreviewComponent* Preview = NewObject<UCharacterPreviewComponent>(&Character);
	Preview->SetupAttachment(Character.GetRootComponent());
	Preview->SetRelativeLocationAndRotation(FVector(Distance, 0.f, 0.f), FRotator(0.f, 180.f, 0.f));
	Preview->FOVAngle = CharacterPreview::GetHorizontalFov(TargetSize);

	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Preview);
	Target->RenderTargetFormat = RTF_RGBA16f; // 8 bits turn the tonemapper's dithering into visible noise on black
	Target->ClearColor = FLinearColor::Black;
	Target->Filter = TF_Nearest;
	Target->InitAutoFormat(TargetSize.X, TargetSize.Y);
	Preview->TextureTarget = Target;

	// Bodies of the owner only; the first person arms are for the owner's eyes and stay out of a capture.
	Preview->ShowOnlyActorComponents(&Character, true);
	Preview->RegisterComponent();
	Preview->AddLight(FVector(-60.f, 110.f, 90.f), 60.f, FLinearColor::White);
	Preview->AddLight(FVector(380.f, -120.f, 80.f), 120.f, HudStyle::Color(EHudColor::Player));
	Preview->SetBodyLit(true);
	return Preview;
}

void UCharacterPreviewComponent::Close()
{
	SetBodyLit(false);
	for (UPointLightComponent* Light : Lights)
	{
		Light->DestroyComponent();
	}
	Lights.Reset();
	DestroyComponent();
}

void UCharacterPreviewComponent::AddLight(const FVector& Offset, const float Intensity, const FLinearColor& Color)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(GetOwner());
	Light->SetupAttachment(this);
	Light->SetRelativeLocation(Offset);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(600.f);
	Light->SetCastShadows(false);
	Light->SetLightingChannels(false, false, true);
	Light->RegisterComponent();
	Lights.Add(Light);
}

void UCharacterPreviewComponent::SetBodyLit(const bool bLit) const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	if (!Body)
	{
		return;
	}
	TArray<USceneComponent*> Parts;
	Body->GetChildrenComponents(true, Parts);
	Parts.Add(Body);
	for (USceneComponent* Part : Parts)
	{
		if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Part); Primitive && !Primitive->bOnlyOwnerSee)
		{
			const FLightingChannels& Old = Primitive->LightingChannels;
			Primitive->SetLightingChannels(Old.bChannel0, Old.bChannel1, bLit);
		}
	}
}
