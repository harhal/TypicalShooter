#include "Weapons/WeaponSmokeComponent.h"

#include "Animation/FirstPersonWeaponAim.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Materials/MaterialInterface.h"
#include "Shooting/ShotAim.h"
#include "Shooting/ShotMuzzle.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponSmokeSettings.h"

UWeaponSmokeComponent::UWeaponSmokeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UWeaponSmokeComponent::OnRegister()
{
	Super::OnRegister();
	const AActor* Owner = GetOwner();
	Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr;
	Weapons = Owner ? Owner->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
	if (Heat.IsValid() && Weapons.IsValid())
	{
		Heat->GetChangedDelegate().AddUObject(this, &ThisClass::HandleChanged);
		Weapons->GetChangedDelegate().AddUObject(this, &ThisClass::HandleChanged);
	}
}

void UWeaponSmokeComponent::OnUnregister()
{
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().RemoveAll(this);
	}
	if (UActiveWeaponComponent* WeaponsPtr = Weapons.Get())
	{
		WeaponsPtr->GetChangedDelegate().RemoveAll(this);
	}
	Super::OnUnregister();
}

bool UWeaponSmokeComponent::IsSmoking() const
{
	return Heat.IsValid() && Weapons.IsValid() && Heat->IsJammed(Weapons->GetActiveSlot());
}

void UWeaponSmokeComponent::HandleChanged()
{
	if (IsSmoking() && GetNetMode() != NM_DedicatedServer)
	{
		SetComponentTickEnabled(true);
	}
}

void UWeaponSmokeComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const bool bSmoking = IsSmoking(); // nobody tells that the slot has got cold
	Puffs.Step(DeltaTime, bSmoking ? FindMuzzle() : TOptional<FVector>());
	Draw();
	if (!bSmoking && Puffs.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
}

FVector UWeaponSmokeComponent::FindMuzzle() const
{
	const AActor& Owner = *GetOwner();
	const APawn* Pawn = Cast<APawn>(&Owner);
	const IShotMuzzle* FirstPerson = Cast<IShotMuzzle>(&Owner);
	FVector Location = Owner.GetActorLocation();
	if (Pawn && Pawn->IsLocallyControlled() && FirstPerson && FirstPerson->FindShotMuzzle(Location))
	{
		return Location;
	}
	const ACharacter* Character = Cast<ACharacter>(&Owner);
	const USceneComponent* Weapon = Character ? FirstPersonWeaponAim::FindHeldWeapon(*Character->GetMesh(), FShotAim::GetMuzzleTag()) : nullptr;
	return Weapon ? Weapon->GetSocketLocation(FShotAim::GetMuzzleTag()) : Location;
}

void UWeaponSmokeComponent::Draw()
{
	if (!Meshes)
	{
		const UWeaponSmokeSettings& Look = *GetDefault<UWeaponSmokeSettings>();
		Meshes = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		Meshes->SetCanEverAffectNavigation(false); // before the mesh, which would put it into the navmesh
		Meshes->SetStaticMesh(Look.Mesh.LoadSynchronous());
		Meshes->SetMaterial(0, Look.Material.LoadSynchronous());
		Meshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Meshes->SetCastShadow(false);
		Meshes->RegisterComponent();
	}
	const UStaticMesh* Mesh = Meshes->GetStaticMesh();
	Meshes->ClearInstances();
	Meshes->AddInstances(Puffs.GetTransforms(Mesh ? Mesh->GetBoundingBox().GetSize().GetMax() : 0.f), false, true);
}
