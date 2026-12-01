#include "Shield/ShieldTypes.h"

#include "Stats/CharacterStats.h"

void FBlockShieldBehavior::Absorb(FShotDamage& InOutDamage, float& InOutCapacity) const
{
	const float Total = InOutDamage.GetTotal();
	if (Total <= 0.f || InOutCapacity <= 0.f)
	{
		return;
	}
	const float Stopped = FMath::Min(Total, InOutCapacity);
	InOutCapacity -= Stopped;
	// Every type passes in the share the capacity could not hold.
	InOutDamage.Scale(1.f - Stopped / Total);
}

FShieldParams::FShieldParams()
{
	Behavior = TInstancedStruct<FShieldBehavior>::Make<FBlockShieldBehavior>();
}

FShieldSnapshot FShieldSnapshot::Make(const FShieldParams& Params, const UAbilitySystemComponent& Owner)
{
	FShieldSnapshot Snapshot;
	Snapshot.Capacity = CharacterStats::Scale(Params.Capacity, CharacterStats::Get(Owner, ECharacterStat::ShieldStrength));
	Snapshot.Duration = CharacterStats::Scale(Params.Duration, CharacterStats::Get(Owner, ECharacterStat::ShieldDuration));
	Snapshot.Cooldown = CharacterStats::Cooldown(Params.Cooldown, CharacterStats::Get(Owner, ECharacterStat::ShieldCooldown));
	Snapshot.Behavior = Params.Behavior;
	return Snapshot;
}
