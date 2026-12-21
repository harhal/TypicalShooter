#include "LevelGen/States/LevelPowerBeam.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"
#include "UObject/ConstructorHelpers.h"

ALevelPowerBeam::ALevelPowerBeam()
{
	PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Bar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	RootComponent = Bar;
	Bar->SetStaticMesh(Cube.Object);
	Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bar->SetCanEverAffectNavigation(false);
	Bar->SetCastShadow(false);
}

void ALevelPowerBeam::Show(const FVector& InStart, const FVector& InEnd, const bool bPowering)
{
	Start = InStart;
	End = InEnd;
	Color = bPowering ? EHudColor::Player : EHudColor::Interactive;
	if (!Material)
	{
		Material = Bar->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit")));
	}
	if (Material)
	{
		const FLinearColor Tint = HudStyle::Color(Color);
		Material->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Tint);
		Material->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, Tint * Glow);
	}
	// The engine cube is 100 cm, centred.
	const FVector Span = End - Start;
	SetActorLocationAndRotation(0.5 * (Start + End), Span.Rotation());
	SetActorScale3D(FVector(Span.Size() / 100.0, Width / 100.0, Width / 100.0));
}
