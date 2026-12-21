#include "Enemies/Types/EnemyBeamComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"

namespace EnemyBeamLook
{
	const TCHAR* const MaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit");
	constexpr float Glow = 6.f;
}

UEnemyBeamComponent::UEnemyBeamComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UEnemyBeamComponent::BeginPlay()
{
	Super::BeginPlay();
	Telegraph = GetOwner()->FindComponentByClass<UEnemyTelegraphComponent>();
	if (!Telegraph || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Beam = NewObject<UStaticMeshComponent>(GetOwner());
	Beam->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
	Beam->SetUsingAbsoluteLocation(true);
	Beam->SetUsingAbsoluteRotation(true);
	Beam->SetUsingAbsoluteScale(true);
	Beam->SetupAttachment(GetOwner()->GetRootComponent());
	Beam->SetVisibility(false);
	Beam->RegisterComponent();
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, EnemyBeamLook::MaterialPath))
	{
		BeamMaterial = Beam->CreateDynamicMaterialInstance(0, Material);
		const FLinearColor Tint = HudStyle::Color(Color);
		BeamMaterial->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Tint);
		BeamMaterial->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, Tint * EnemyBeamLook::Glow);
	}
	Telegraph->GetChangedDelegate().AddUObject(this, &UEnemyBeamComponent::HandleTelegraphChanged);
	HandleTelegraphChanged();
}

void UEnemyBeamComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Beam)
	{
		Beam->DestroyComponent();
		Beam = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UEnemyBeamComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateBeam();
}

void UEnemyBeamComponent::HandleTelegraphChanged()
{
	SetComponentTickEnabled(GetBeamTarget() != nullptr);
	UpdateBeam();
}

AActor* UEnemyBeamComponent::GetBeamTarget() const
{
	if (!Telegraph || !Kinds.Contains(Telegraph->GetKind()))
	{
		return nullptr;
	}
	return Telegraph->GetTelegraph().Target;
}

void UEnemyBeamComponent::UpdateBeam() const
{
	if (!Beam)
	{
		return;
	}
	const AActor* Target = GetBeamTarget();
	Beam->SetVisibility(Target != nullptr);
	if (!Target)
	{
		return;
	}
	// The basic cube is 100 cm, centred: stretch it between the ends.
	const FVector Start = GetOwner()->GetActorTransform().TransformPosition(StartOffset);
	const FVector End = Target->GetActorLocation();
	const FVector Span = End - Start;
	Beam->SetWorldLocationAndRotation(0.5f * (Start + End), Span.Rotation());
	Beam->SetWorldScale3D(FVector(Span.Size() / 100.f, Width / 100.f, Width / 100.f));
}
