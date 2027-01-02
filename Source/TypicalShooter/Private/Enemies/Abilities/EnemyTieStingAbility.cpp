#include "Enemies/Abilities/EnemyTieStingAbility.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

namespace EnemyTieStingPrivate
{
	FCollisionQueryParams IgnoreOwnBodies(const AEnemyTieParasite& Parasite)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyTieSting), false, &Parasite);
		Params.AddIgnoredActor(Parasite.GetHost());
		return Params;
	}

	bool IsPlayer(const AEnemyTieParasite& Parasite, const AActor* Actor)
	{
		return EnemyPrey::FindLiving(*Parasite.GetWorld()).ContainsByPredicate([Actor](const APawn* Player) { return Player == Actor; });
	}

	/** Stops the sting: a wall, a worker; not a trigger and not another enemy. */
	bool IsObstacle(const FHitResult& Hit)
	{
		const UPrimitiveComponent* Body = Hit.GetComponent();
		return Body && !Cast<APawn>(Hit.GetActor()) && Body->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	}
}

const UEnemyTieStingAbility* UEnemyTieStingAbility::Find(const UEnemyAbilitiesComponent& Abilities, const bool bHosted)
{
	for (const TSubclassOf<UEnemyAbility>& Class : Abilities.Abilities)
	{
		const UEnemyTieStingAbility* Sting = Cast<UEnemyTieStingAbility>(Class.GetDefaultObject());
		if (Sting && Sting->bFromHost == bHosted)
		{
			return Sting;
		}
	}
	return nullptr;
}

bool UEnemyTieStingAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
	if (!Parasite || (Parasite->GetHost() != nullptr) != bFromHost || !Super::CanReach(Enemy, InTarget) || Parasite->ChooseTarget() != InTarget
		|| !EnemyTieStingPrivate::IsPlayer(*Parasite, InTarget))
	{
		return false;
	}
	return Parasite->CanSee(*InTarget);
}

void UEnemyTieStingAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Elapsed = 0.f;
	Reach = 0.f;
	bOut = false;
	bSpent = false;
	Way = 0.f;
	const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
	if (Parasite && GetTarget())
	{
		Parasite->GetTelegraph()->Start(EEnemyTelegraphKind::WindUp, RaiseTime);
		Parasite->GetSting()->Raise(*GetTarget(), RaiseTime, RaiseTime - HoldAimTime);
	}
}

void UEnemyTieStingAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy);
	if (!Parasite || (!bOut && !GetTarget()))
	{
		Break();
		return;
	}
	Elapsed += DeltaSeconds;
	if (bOut)
	{
		MoveTip(*Parasite, Parasite->GetSting()->GetReach());
		if (Elapsed >= RaiseTime + ExtendTime + RetractTime)
		{
			K2_EndAbility();
		}
		return;
	}
	if (Elapsed < RaiseTime - HoldAimTime)
	{
		const FVector ToTarget = GetTarget()->GetActorLocation() - Parasite->GetSting()->GetComponentLocation();
		Direction = ToTarget.GetSafeNormal();
		Way = FMath::Min(static_cast<float>(ToTarget.Size()), Range);
	}
	else if (Elapsed >= RaiseTime)
	{
		bOut = true;
		Parasite->GetSting()->DartOut(Direction, Way, ExtendTime, RetractTime);
	}
}

void UEnemyTieStingAbility::MoveTip(AEnemyTieParasite& Parasite, const float NewReach)
{
	// The way is checked along the straight line: the arc that is seen stays above it by less than a body is tall and ends at its end.
	// Past that end it only draws back; a long frame does not cut the strike short.
	const bool bExtended = Elapsed >= RaiseTime + ExtendTime;
	const float Tip = bExtended ? Way : NewReach;
	if (bSpent || Tip <= Reach)
	{
		return;
	}
	const FVector Root = Parasite.GetSting()->GetComponentLocation();
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FHitResult> Hits;
	Parasite.GetWorld()->SweepMultiByObjectType(Hits, Root + Reach * Direction, Root + Tip * Direction, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(TipRadius), EnemyTieStingPrivate::IgnoreOwnBodies(Parasite));
	Reach = Tip;
	for (const FHitResult& Hit : Hits)
	{
		const bool bPlayer = EnemyTieStingPrivate::IsPlayer(Parasite, Hit.GetActor());
		if (bPlayer)
		{
			Hurt(Parasite, *Hit.GetActor(), Hit);
		}
		if (bPlayer || EnemyTieStingPrivate::IsObstacle(Hit))
		{
			bSpent = true;
			return;
		}
	}
	bSpent = bExtended;
}

void UEnemyTieStingAbility::Hurt(AEnemyTieParasite& Parasite, AActor& Player, const FHitResult& Hit) const
{
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(&Player))
	{
		FShotDamage Dealt;
		Dealt.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Parasite.GetEnemyLevel()));
		Dealt.Instigator = &Parasite;
		Receiver->ReceiveShotDamage(Dealt, Hit);
	}
}

void UEnemyTieStingAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Enemy))
	{
		Parasite->GetTelegraph()->Cancel();
		Parasite->GetSting()->Rest();
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemyTieStingAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || ExtendTime <= 0.f || TipRadius <= 0.f || Damage <= 0.f)
	{
		Context.AddError(INVTEXT("The sting hits nobody: Range, Extend Time, Tip Radius, Damage."));
	}
	if (HoldAimTime <= 0.f || RaiseTime <= HoldAimTime || RetractTime <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the sting: Raise Time, Hold Aim Time (shorter), Retract Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
