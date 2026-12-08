#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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
	SetBodySize(FVector(40.f, 40.f, 80.f));
	IdleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	CountedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void AArenaPuzzleTrigger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzleTrigger, bCounted);
	DOREPLIFETIME(AArenaPuzzleTrigger, bTinted);
	DOREPLIFETIME(AArenaPuzzleTrigger, TintBase);
	DOREPLIFETIME(AArenaPuzzleTrigger, TintAccent);
}

void AArenaPuzzleTrigger::BeginPlay()
{
	Super::BeginPlay();
	UpdateLook();
}

void AArenaPuzzleTrigger::ResetTrigger()
{
	bCounted = false;
	OnReset();
	UpdateLook();
}

bool AArenaPuzzleTrigger::MarkCounted()
{
	if (!HasAuthority() || !bArmed || bCounted)
	{
		return false;
	}
	bCounted = true;
	UpdateLook();
	Counted.Broadcast(this);
	return true;
}

void AArenaPuzzleTrigger::SetTint(const FLevelVisualTheme& Theme)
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
}

void AArenaPuzzleTrigger::UpdateLook()
{
	UMaterialInterface* Material = (bCounted ? CountedMaterial : IdleMaterial).LoadSynchronous();
	if (!bCounted && bTinted && Material)
	{
		UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(Material, this);
		Tinted->SetVectorParameterValue(FLevelVisualTheme::BaseParameter, TintBase);
		Tinted->SetVectorParameterValue(FLevelVisualTheme::AccentParameter, TintAccent);
		Material = Tinted;
	}
	Body->SetMaterial(0, Material);
}

void AArenaPuzzleTrigger::OnRep_Counted()
{
	UpdateLook();
}
