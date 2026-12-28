#include "Movement/ItemJumpComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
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

void UItemJumpComponent::SetBasicAbility(const TSubclassOf<UGameplayAbility> Ability, const int32 InputId)
{
	BasicAbility = Ability;
	AbilityInput = InputId;
	Update();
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
		UpdateAbility(Build ? Build->GetBase() : nullptr);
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

void UItemJumpComponent::UpdateAbility(UInventoryItem* Item)
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!Asc)
	{
		return;
	}
	const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
	const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	// An item without an ability only changes the numbers of the basic jump.
	UInventoryItem* Source = Fragment && Fragment->Ability ? Item : nullptr;
	if (Granted.IsValid() && GrantedBy.Get() == Source && !GrantedBy.IsStale())
	{
		return;
	}
	if (Granted.IsValid())
	{
		Asc->ClearAbility(Granted);
		Granted = FGameplayAbilitySpecHandle();
	}
	GrantedBy = Source;
	if (const TSubclassOf<UGameplayAbility> Ability = Source ? Fragment->Ability : BasicAbility)
	{
		UObject* SourceObject = Source ? static_cast<UObject*>(Source) : GetOwner();
		Granted = Asc->GiveAbility(FGameplayAbilitySpec(Ability, 1, AbilityInput, SourceObject));
	}
}
