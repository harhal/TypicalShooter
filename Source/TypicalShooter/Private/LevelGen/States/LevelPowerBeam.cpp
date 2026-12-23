#include "LevelGen/States/LevelPowerBeam.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/LevelThemeSettings.h"
#include "LevelGen/States/LevelStateSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"

ALevelPowerBeam::ALevelPowerBeam()
{
	PrimaryActorTick.bCanEverTick = false;
	Bar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	RootComponent = Bar;
	Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bar->SetCanEverAffectNavigation(false);
	Bar->SetCastShadow(false);
}

void ALevelPowerBeam::Show(const FVector& InStart, const FVector& InEnd, const bool bPowering)
{
	Start = InStart;
	End = InEnd;
	Color = bPowering ? EHudColor::Player : EHudColor::Interactive;
	const ULevelStateSettings& Settings = ULevelStateSettings::Get();
	if (!Material)
	{
		Bar->SetStaticMesh(Settings.BeamMesh.LoadSynchronous());
		Material = Bar->CreateDynamicMaterialInstance(0, Settings.BeamMaterial.LoadSynchronous());
	}
	if (Material)
	{
		const FLinearColor Tint = HudStyle::Color(Color);
		Material->SetVectorParameterValue(ULevelThemeSettings::Get().AccentParameter, Tint);
		Material->SetVectorParameterValue(ULevelThemeSettings::Get().EmissiveParameter, Tint * Settings.BeamGlow);
	}
	const UStaticMesh* Mesh = Bar->GetStaticMesh();
	const FVector MeshSize = Mesh ? Mesh->GetBoundingBox().GetSize() : FVector::OneVector;
	const FVector Span = End - Start;
	SetActorLocationAndRotation(0.5 * (Start + End), Span.Rotation());
	SetActorScale3D(FVector(Span.Size(), Settings.BeamWidth, Settings.BeamWidth) / MeshSize);
}
