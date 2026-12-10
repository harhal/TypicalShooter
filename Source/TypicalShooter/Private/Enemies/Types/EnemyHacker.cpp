#include "Enemies/Types/EnemyHacker.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyHack.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "TypicalShooter.h"

namespace EnemyHackerTuning
{
	/** The channel's damage to the player is dealt in steps this many seconds apart. */
	constexpr float DamageInterval = 0.25f;
}

AEnemyHacker::AEnemyHacker()
{
	GetLook()->Look = EnemyLooks::Hacker();
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Beam = CreateDefaultSubobject<UEnemyBeamComponent>(TEXT("Beam"));
	Beam->Kinds = {EEnemyTelegraphKind::Channel};

	// The antenna sticks up behind the head, inside the capsule (a capsule hit finds it).
	Antenna = CreateDefaultSubobject<UEnemyWeakSpotComponent>(TEXT("Antenna"));
	Antenna->SetupAttachment(GetCapsuleComponent());
	Antenna->Kind = EEnemyWeakSpotKind::Core;
	Antenna->MarkerColor = EHudColor::Danger;
	Antenna->SetSphereRadius(10.f);
	Antenna->SetRelativeLocation(FVector(-16.f, 0.f, 45.f));

	AttackAbility = nullptr; // it channels, it does not shoot
	AttackStats.Reset();
}

bool AEnemyHacker::CanAttack(const AActor* Target) const
{
	return Target && !IsDead() && FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= ChannelRange && SeesTarget(*Target);
}

void AEnemyHacker::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	if (!bChanneling && bMayAttack && Target && GetWorld()->GetTimeSeconds() >= NextChannelTime && CanAttack(Target))
	{
		StartChannel(*Target);
	}
}

void AEnemyHacker::StopAttack()
{
	if (bChanneling)
	{
		BreakChannel(TEXT("stopped"));
	}
}

void AEnemyHacker::ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location)
{
	if (Spot.Kind == EEnemyWeakSpotKind::Core && bChanneling)
	{
		BreakChannel(TEXT("antenna hit"));
	}
}

void AEnemyHacker::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && bChanneling)
	{
		UpdateChannel(GetWorld()->GetTimeSeconds());
	}
}

void AEnemyHacker::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemyHacker::HandleTelegraphFinished);
	}
}

void AEnemyHacker::StartChannel(const AActor& Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	ChannelTarget = const_cast<AActor*>(&Target);
	bChanneling = true;
	HealthAtStart = GetHealthNow();
	LastSeenTime = Now;
	NextDamageTime = Now + EnemyHackerTuning::DamageInterval;
	GetCharacterMovement()->StopMovementImmediately();
	Telegraph->Start(EEnemyTelegraphKind::Channel, ChannelTime, FVector::ZeroVector, ChannelTarget.Get());
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: hacker channels at %s"), *GetName(), *Target.GetName());
}

void AEnemyHacker::UpdateChannel(const double Now)
{
	AActor* Target = ChannelTarget.Get();
	if (!Target)
	{
		BreakChannel(TEXT("target gone"));
		return;
	}
	const float BreakDamage = ChannelBreakDamage * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(GetEnemyLevel());
	if (HealthAtStart - GetHealthNow() >= BreakDamage)
	{
		BreakChannel(TEXT("damage"));
		return;
	}
	const bool bSeen = SeesTarget(*Target);
	if (bSeen)
	{
		LastSeenTime = Now;
	}
	else if (Now - LastSeenTime > ChannelGraceTime)
	{
		BreakChannel(TEXT("lost sight"));
		return;
	}
	IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Target);
	const float Step = ChannelDamagePerSecond * EnemyHackerTuning::DamageInterval
		* GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel());
	for (; NextDamageTime <= Now; NextDamageTime += EnemyHackerTuning::DamageInterval)
	{
		if (Receiver && bSeen) // the beam hurts only while it reaches the player
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Step);
			Damage.Instigator = this;
			Receiver->ReceiveShotDamage(Damage, FHitResult(Target, nullptr, Target->GetActorLocation(), FVector::UpVector));
		}
	}
}

void AEnemyHacker::BreakChannel(const TCHAR* Why)
{
	Telegraph->Cancel();
	EndChannel();
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: hacker channel broken (%s)"), *GetName(), Why);
}

void AEnemyHacker::EndChannel()
{
	bChanneling = false;
	ChannelTarget.Reset();
	NextChannelTime = GetWorld()->GetTimeSeconds() + ChannelCooldown;
}

void AEnemyHacker::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind != EEnemyTelegraphKind::Channel || !bChanneling)
	{
		return;
	}
	if (AActor* Target = ChannelTarget.Get())
	{
		Hack(*Target);
	}
	EndChannel();
}

void AEnemyHacker::Hack(AActor& Target) const
{
	UAbilitySystemComponent* TargetAsc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Target);
	if (HackEffect && TargetAsc)
	{
		TargetAsc->ApplyGameplayEffectToSelf(HackEffect->GetDefaultObject<UGameplayEffect>(), GetEnemyLevel(), TargetAsc->MakeEffectContext());
		return;
	}
	const TOptional<EReceiverSlot> Slot = EnemyHack::DisableRandomSlot(Target, HackDuration);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: hacked %s, slot %d"), *GetName(), *Target.GetName(), Slot.IsSet() ? int32(*Slot) : -1);
}

bool AEnemyHacker::SeesTarget(const AActor& Target) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HackerSight), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetPawnViewLocation(), Target.GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == &Target;
}

float AEnemyHacker::GetHealthNow() const
{
	return GetHealth() ? GetHealth()->GetHealth() : 0.f;
}
