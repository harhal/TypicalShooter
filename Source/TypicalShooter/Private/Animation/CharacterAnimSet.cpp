#include "Animation/CharacterAnimSet.h"

#include "Animation/AnimMontage.h"

UAnimMontage* UCharacterAnimSet::FindMontage(const FGameplayTag Action, const ECharacterView View) const
{
	const TMap<FGameplayTag, TObjectPtr<UAnimMontage>>& Actions = View == ECharacterView::FirstPerson ? FirstPersonActions : ThirdPersonActions;
	const TObjectPtr<UAnimMontage>* Montage = Actions.Find(Action);
	return Montage ? Montage->Get() : nullptr;
}
