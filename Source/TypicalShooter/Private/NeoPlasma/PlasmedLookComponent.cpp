#include "NeoPlasma/PlasmedLookComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "NeoPlasma/NeoPlasmaSettings.h"
#include "NeoPlasma/NeoPlasmaTags.h"

UPlasmedLookComponent::UPlasmedLookComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPlasmedLookComponent::BeginPlay()
{
	Super::BeginPlay();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!Asc || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Asc->RegisterGameplayTagEvent(NeoPlasmaTags::State_Plasmed).AddUObject(this, &ThisClass::HandleStatus);
	if (Asc->HasMatchingGameplayTag(NeoPlasmaTags::State_Plasmed)) // to who joins later
	{
		Show(true);
	}
}

void UPlasmedLookComponent::Show(const bool bPlasmed) const
{
	UMaterialInterface* Overlay = bPlasmed ? UNeoPlasmaSettings::Get().PlasmedOverlay.LoadSynchronous() : nullptr;
	TInlineComponentArray<USkeletalMeshComponent*> Bodies(GetOwner());
	for (USkeletalMeshComponent* Body : Bodies)
	{
		if (Body->FirstPersonPrimitiveType != EFirstPersonPrimitiveType::FirstPerson)
		{
			Body->SetOverlayMaterial(Overlay);
		}
	}
}
