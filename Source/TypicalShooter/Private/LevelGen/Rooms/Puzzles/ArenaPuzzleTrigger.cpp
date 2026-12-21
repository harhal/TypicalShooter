#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AArenaPuzzleTrigger::AArenaPuzzleTrigger()
{
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetStaticMesh(Cube.Object);
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Sealed, ETileState::AwaitingPower});
	States->Effort = 1;
	SetBodySize(FVector(40.f, 40.f, 80.f));
	IdleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	CountedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_DefaultColorway.MI_DefaultColorway")));
}

void AArenaPuzzleTrigger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzleTrigger, bTinted);
	DOREPLIFETIME(AArenaPuzzleTrigger, TintBase);
	DOREPLIFETIME(AArenaPuzzleTrigger, TintAccent);
}

void AArenaPuzzleTrigger::BeginPlay()
{
	Super::BeginPlay();
	States->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { UpdateLook(); });
	UpdateLook();
}

bool AArenaPuzzleTrigger::IsCounted() const
{
	return States->IsPowering();
}

void AArenaPuzzleTrigger::ResetTrigger()
{
	OnReset();
	States->SetPowering(false);
}

bool AArenaPuzzleTrigger::MarkCounted()
{
	if (!HasAuthority() || !States->CanUse() || IsCounted())
	{
		return false;
	}
	States->SetPowering(true);
	return true;
}

void AArenaPuzzleTrigger::SetTint(const FLevelThemeColors& Theme)
{
	bTinted = Theme.bBaseColor || Theme.bAccentColor;
	TintBase = Theme.bBaseColor ? Theme.BaseColor : FLinearColor::Gray;
	TintAccent = Theme.bAccentColor ? Theme.AccentColor : FLinearColor::White;
}

void AArenaPuzzleTrigger::SetBodySize(const FVector& Size)
{
	// The engine cube is 100 cm, centred on its origin.
	Body->SetRelativeScale3D(Size / 100.f);
	Body->SetRelativeLocation(FVector(0.f, 0.f, Size.Z * 0.5f));
	States->LinkOffset = Body->GetRelativeLocation();
}

void AArenaPuzzleTrigger::UpdateLook()
{
	UMaterialInterface* Material = (IsCounted() ? CountedMaterial : IdleMaterial).LoadSynchronous();
	if (!IsCounted() && bTinted && Material)
	{
		UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(Material, this);
		Tinted->SetVectorParameterValue(FLevelThemeColors::BaseParameter, TintBase);
		Tinted->SetVectorParameterValue(FLevelThemeColors::AccentParameter, TintAccent);
		Material = Tinted;
	}
	Body->SetMaterial(0, Material);
}
