#include "Push/PushableComponent.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Misc/DataValidation.h"
#include "Push/Push.h"
#include "Push/PushMovement.h"
#include "Push/PushSettings.h"

void UPushableComponent::Take(const FPush& Push)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !Character->HasAuthority() || Character->IsActorBeingDestroyed()
		|| (CanBePushed.IsBound() && !CanBePushed.Execute()))
	{
		return;
	}
	const FPushRules& Rules = GetDefault<UPushSettings>()->Rules;
	const double Now = GetWorld()->GetTimeSeconds();
	const FPushAnswer Answer = PushMeter.Add(Push.Strength, Now, Settings, Rules);
	if (StunMeter.Add(Push.Stun + Answer.ToStun, Now, Settings, Rules))
	{
		// Before the push moves it: an attack that breaks off may stop the character.
		StunnedDelegate.Broadcast(Settings.StunDuration);
	}
	if (Answer.Accepted > 0.f)
	{
		PushMovement::Start(*Character, Push.Direction.GetSafeNormal2D() * Answer.Accepted, Push.Lift * Answer.Accepted / Push.Strength,
			Rules.PushDuration);
	}
}

#if WITH_EDITOR
EDataValidationResult UPushableComponent::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	if (!FMath::IsWithinInclusive(Settings.PushResistance, 0.f, 1.f) || !FMath::IsWithinInclusive(Settings.StunResistance, 0.f, 1.f))
	{
		Context.AddError(INVTEXT("A resistance is a share from 0 to 1: Pushable -> Push Resistance, Stun Resistance."));
	}
	if (Settings.PushResistance < 1.f && Settings.PushLimit <= 0.f)
	{
		Context.AddError(INVTEXT("It can be pushed, but by how much: Pushable -> Push Limit, or Push Resistance 1."));
	}
	if (Settings.StunResistance < 1.f && (Settings.StunThreshold <= 0.f || Settings.StunDuration <= 0.f))
	{
		Context.AddError(INVTEXT("It can be stunned, but when and for how long: Pushable -> Stun Threshold, Stun Duration, or Stun Resistance 1."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context),
		Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
