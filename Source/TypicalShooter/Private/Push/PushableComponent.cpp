#include "Push/PushableComponent.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Push/Push.h"
#include "Push/PushMovement.h"
#include "Push/PushSettings.h"

UPushableComponent::UPushableComponent()
{
	SetIsReplicatedByDefault(true);
}

void UPushableComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPushableComponent, HudStun);
}

void UPushableComponent::TellHud()
{
	StunMeter.Tell(HudStun, Settings);
	HudStunChanged.Broadcast();
}

void UPushableComponent::ResetStun()
{
	StunMeter = FStunMeter();
	HudStun = FHudStun();
	TellHud();
}

bool UPushableComponent::IsClosed() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return !Character || !Character->HasAuthority() || Character->IsActorBeingDestroyed() || (CanBePushed.IsBound() && !CanBePushed.Execute());
}

FPushableSettings UPushableComponent::GetSettingsNow() const
{
	FPushableSettings Now = Settings;
	Now.StunDuration *= StunTimeScale.IsBound() ? StunTimeScale.Execute() : 1.f;
	return Now;
}

void UPushableComponent::Take(const FPush& Push)
{
	if (IsClosed())
	{
		return;
	}
	const FPushRules& Rules = GetDefault<UPushSettings>()->Rules;
	const double Now = GetWorld()->GetTimeSeconds();
	const FPushAnswer Answer = PushMeter.Add(Push.Strength, Now, Settings, Rules);
	const FPushableSettings StunSettings = GetSettingsNow();
	const bool bStuns = StunMeter.Add(Push.Stun + Answer.ToStun, Now, StunSettings, Rules);
	HudStun.TouchTime = Now;
	HudStun.ResistTime = Push.Strength > 0.f && Answer.Accepted + Answer.ToStun <= 0.f ? Now : HudStun.ResistTime;
	TellHud();
	if (bStuns)
	{
		// Before the push moves it: an attack that breaks off may stop the character.
		StunnedDelegate.Broadcast(StunSettings.StunDuration);
	}
	if (Answer.Accepted > 0.f)
	{
		PushMovement::Start(*CastChecked<ACharacter>(GetOwner()), Push.Direction.GetSafeNormal2D() * Answer.Accepted, Push.Lift * Answer.Accepted / Push.Strength,
			Rules.PushDuration);
	}
}

bool UPushableComponent::StunAtOnce()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (IsClosed() || StunMeter.IsStunned(Now))
	{
		return false;
	}
	const FPushableSettings StunSettings = GetSettingsNow();
	StunMeter.Start(Now, StunSettings, GetDefault<UPushSettings>()->Rules);
	HudStun.TouchTime = Now;
	TellHud();
	StunnedDelegate.Broadcast(StunSettings.StunDuration);
	return true;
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
