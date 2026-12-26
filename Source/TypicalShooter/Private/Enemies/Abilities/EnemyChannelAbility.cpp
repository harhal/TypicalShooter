#include "Enemies/Abilities/EnemyChannelAbility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyHack.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "TypicalShooter.h"

void UEnemyChannelAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	HealthAtStart = Enemy.GetHealth()->GetHealth();
}

void UEnemyChannelAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	if (!GetTarget() || IsBroken(Enemy))
	{
		Break();
	}
}

bool UEnemyChannelAbility::IsBroken(const AEnemyCharacter& Enemy) const
{
	const float Allowed = BreakDamage * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(Enemy.GetEnemyLevel());
	return HealthAtStart - Enemy.GetHealth()->GetHealth() >= Allowed;
}

void UEnemyChannelAbility::HurtTarget(AEnemyCharacter& Enemy, AActor& Hurt) const
{
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(&Hurt))
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, HackDamage
			* GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy.GetEnemyLevel()));
		Damage.Instigator = &Enemy;
		Receiver->ReceiveShotDamage(Damage, FHitResult(&Hurt, nullptr, Hurt.GetActorLocation(), FVector::UpVector));
	}
}

void UEnemyChannelAbility::Hack()
{
	AEnemyCharacter* Enemy = GetEnemy();
	AActor* Hacked = GetTarget();
	if (!Enemy || !Hacked)
	{
		return;
	}
	HurtTarget(*Enemy, *Hacked);
	UAbilitySystemComponent* TargetGas = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Hacked);
	if (HackEffect && TargetGas)
	{
		TargetGas->ApplyGameplayEffectToSelf(HackEffect->GetDefaultObject<UGameplayEffect>(), Enemy->GetEnemyLevel(), TargetGas->MakeEffectContext());
		return;
	}
	const TOptional<EReceiverSlot> Slot = EnemyHack::DisableRandomSlot(*Hacked, HackDuration);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: hacked %s, slot %d"), *Enemy->GetName(), *Hacked->GetName(), Slot.IsSet() ? int32(*Slot) : -1);
}

#if WITH_EDITOR
EDataValidationResult UEnemyChannelAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (ChannelTime <= 0.f)
	{
		Context.AddError(INVTEXT("The channel takes no time: Channel Time."));
	}
	if (BreakDamage <= 0.f)
	{
		Context.AddError(INVTEXT("The first tick breaks the channel: Break Damage."));
	}
	if (!HackEffect && HackDuration <= 0.f)
	{
		Context.AddError(INVTEXT("The channel hacks nothing: Hack Effect or Hack Duration."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
