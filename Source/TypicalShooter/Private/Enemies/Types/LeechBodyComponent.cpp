#include "Enemies/Types/LeechBodyComponent.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyLeech.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Net/UnrealNetwork.h"

namespace LeechBody
{
	static ELeechBodyState Read(const AEnemyLeech& Leech)
	{
		if (Leech.IsDead())
		{
			return ELeechBodyState::Death;
		}
		if (Leech.IsStaggered())
		{
			return Leech.GetStagger()->IsStunned() ? ELeechBodyState::Stun : ELeechBodyState::Stagger;
		}
		if (Leech.IsHoldingOn())
		{
			return ELeechBodyState::Hold;
		}
		if (Leech.GetAbilities()->IsUsing(EnemyTags::Ability_LeechBite))
		{
			return Leech.GetTelegraph()->IsTelegraphing() ? ELeechBodyState::Crouch : ELeechBodyState::Jump;
		}
		return Leech.GetAbilities()->IsUsing(EnemyTags::Ability_Drink) ? ELeechBodyState::Drink : ELeechBodyState::Calm;
	}
}

void ULeechBodyComponent::Follow(const AEnemyLeech& Leech)
{
	const ELeechBodyState Now = LeechBody::Read(Leech);
	if (Now != State)
	{
		State = Now;
		GetOwner()->ForceNetUpdate();
	}
}

void ULeechBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ULeechBodyComponent, State);
}
