#include "Movement/ItemJumpComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Movement/MovementAttributeSet.h"

UItemJumpComponent::UItemJumpComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UItemJumpComponent::OnRegister()
{
	Super::OnRegister();
	Builds = GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr;
	if (Builds.IsValid())
	{
		BuildsChangedHandle = Builds->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
}

void UItemJumpComponent::OnUnregister()
{
	if (Builds.IsValid())
	{
		Builds->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	Super::OnUnregister();
}

void UItemJumpComponent::Update()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Builds->FindSlot(ItemBuildTags::Item_Role_Jump)) : nullptr;
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	const float* Jumps = Values ? Values->Properties.Find(ItemBuildTags::Item_Property_Jumps) : nullptr;
	Character->JumpMaxCount = Jumps ? FMath::FloorToInt32(*Jumps) : Character->GetClass()->GetDefaultObject<ACharacter>()->JumpMaxCount;
	if (Character->HasAuthority())
	{
		UpdateSpeed(*Character, Values);
	}
}

void UItemJumpComponent::UpdateSpeed(const ACharacter& Character, const FItemBuildValues* Values) const
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Character);
	const FGameplayAttribute Speed = UMovementAttributeSet::GetJumpVelocityAttribute();
	if (Asc && Asc->HasAttributeSetForAttribute(Speed))
	{
		const float* Given = Values ? Values->Properties.Find(ItemBuildTags::Item_Property_JumpSpeed) : nullptr;
		const float Own = Character.GetClass()->GetDefaultObject<ACharacter>()->GetCharacterMovement()->JumpZVelocity;
		Asc->SetNumericAttributeBase(Speed, Given ? *Given : Own);
	}
}
