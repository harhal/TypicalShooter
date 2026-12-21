#include "StateIndicators/StateIndicatorComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"
#include "UObject/ConstructorHelpers.h"

UStateIndicatorComponent::UStateIndicatorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	LampMesh = Cube.Object;
	LampMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit")));
}

void UStateIndicatorComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildLamps(GetVisibleLampCount());
	UpdateLamps();
}

void UStateIndicatorComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateLamps();
}

void UStateIndicatorComponent::SetState(const EStateIndicator InState)
{
	State = InState;
	bProgress = false;
	if (HasBegunPlay())
	{
		BuildLamps(GetVisibleLampCount());
	}
	UpdateLamps();
}

void UStateIndicatorComponent::SetProgress(const TConstArrayView<EArenaLampState> States, const TConstArrayView<float> Intervals)
{
	const bool bRelayout = !bProgress || ProgressStates.Num() != States.Num();
	bProgress = true;
	ProgressStates = TArray<EArenaLampState>(States);
	ProgressIntervals = TArray<float>(Intervals);
	ProgressIntervals.SetNumZeroed(ProgressStates.Num());
	if (bRelayout && HasBegunPlay())
	{
		BuildLamps(GetVisibleLampCount());
	}
	UpdateLamps();
}

int32 UStateIndicatorComponent::GetVisibleLampCount() const
{
	return bProgress ? ProgressStates.Num() : StateIndicatorPattern::GetLamps(State).Num();
}

bool UStateIndicatorComponent::IsLampLit(const int32 Index) const
{
	return Index < GetVisibleLampCount() && LampLit.IsValidIndex(Index) && LampLit[Index];
}

FLinearColor UStateIndicatorComponent::GetLampColor() const
{
	return HudStyle::Color(bProgress ? EHudColor::Interactive : StateIndicatorPattern::GetColor(State));
}

void UStateIndicatorComponent::BuildLamps(const int32 Count)
{
	UMaterialInterface* Material = LampMaterial.LoadSynchronous();
	while (Lamps.Num() < Count)
	{
		UStaticMeshComponent* Lamp = NewObject<UStaticMeshComponent>(GetOwner());
		Lamp->SetStaticMesh(LampMesh);
		Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lamp->SetCastShadow(false);
		Lamp->SetupAttachment(this);
		Lamp->SetRelativeScale3D(LampScale);
		Lamp->RegisterComponent();
		LampMaterials.Add(Lamp->CreateDynamicMaterialInstance(0, Material));
		Lamps.Add(Lamp);
		LampLit.Add(false);
	}
	const float Offset = -0.5f * LampSpacing * (Count - 1);
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		Lamps[Index]->SetRelativeLocation(FVector(0.f, Offset + LampSpacing * Index, 0.f));
		Lamps[Index]->SetVisibility(Index < Count);
	}
}

void UStateIndicatorComponent::UpdateLamps()
{
	if (!HasBegunPlay() || !GetOwner())
	{
		return;
	}
	const int32 Count = FMath::Min(GetVisibleLampCount(), Lamps.Num());
	const float Time = GetTime();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		ApplyLamp(Index, IsLitAt(Index, Time));
	}
	SetComponentTickEnabled(IsAnimated());
}

bool UStateIndicatorComponent::IsLitAt(const int32 Index, const float Time) const
{
	return bProgress
		? ArenaPuzzleLamps::IsLit(ProgressStates[Index], ProgressIntervals[Index], Time)
		: StateIndicatorPattern::IsLit(State, Index, Time);
}

bool UStateIndicatorComponent::IsAnimated() const
{
	return bProgress ? ProgressStates.Contains(EArenaLampState::Blinking) : StateIndicatorPattern::IsAnimated(State);
}

void UStateIndicatorComponent::ApplyLamp(const int32 Index, const bool bLit)
{
	LampLit[Index] = bLit;
	UMaterialInstanceDynamic* Material = LampMaterials.IsValidIndex(Index) ? LampMaterials[Index].Get() : nullptr;
	if (!Material)
	{
		return;
	}
	const FLinearColor Color = GetLampColor();
	Material->SetVectorParameterValue(FLevelThemeColors::AccentParameter, bLit ? Color : Color * DarkShade);
	Material->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, bLit ? Color * Glow : FLinearColor::Black);
}

float UStateIndicatorComponent::GetTime() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.f;
}
