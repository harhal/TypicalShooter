#include "Enemies/Types/EnemyBeamComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyLookSettings.h"
#include "Enemies/Types/EnemyShape.h"
#include "GameFramework/Character.h"
#include "UI/Style/HudStyle.h"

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
	Beam = EnemyShape::Make(*GetOwner(), Shape, GetOwner()->GetRootComponent());
	Beam->SetCastShadow(false);
	Beam->SetUsingAbsoluteLocation(true);
	Beam->SetUsingAbsoluteRotation(true);
	Beam->SetUsingAbsoluteScale(true);
	Beam->SetVisibility(false);
	Beam->RegisterComponent();
	if (Material)
	{
		Beam->SetMaterial(0, Material);
	}
	else
	{
		EnemyShape::Paint(EnemyShape::CreateMaterial(*Beam), HudStyle::Color(Color), GlowScale * GetDefault<UEnemyLookSettings>()->BeamGlow);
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

FVector UEnemyBeamComponent::GetBeamStart() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (Character && Character->GetMesh()->DoesSocketExist(StartBone))
	{
		return Character->GetMesh()->GetSocketLocation(StartBone);
	}
	return GetOwner()->GetActorTransform().TransformPosition(StartOffset);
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
	// A centred shape stretched between the ends along its Z axis.
	const FVector Start = GetBeamStart();
	const FVector End = Target->GetActorLocation();
	const FVector Span = End - Start;
	Beam->SetWorldLocationAndRotation(0.5f * (Start + End), FRotationMatrix::MakeFromZ(Span).Rotator());
	Beam->SetWorldScale3D(EnemyShape::GetScale(*Beam, FVector(Width, Width, Span.Size())));
}
