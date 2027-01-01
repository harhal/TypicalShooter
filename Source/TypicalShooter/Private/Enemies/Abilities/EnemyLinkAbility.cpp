#include "Enemies/Abilities/EnemyLinkAbility.h"

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/Types/EnemyBufferLink.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/DataValidation.h"
#include "TypicalShooter.h"

namespace EnemyLinkAbilityPrivate
{
	/** Geometry only: other enemies on the line do not cut the beam, cover does. */
	bool IsLineFree(const AEnemyCharacter& Enemy, const AEnemyCharacter& Ally)
	{
		FCollisionObjectQueryParams Objects;
		Objects.AddObjectTypesToQuery(ECC_WorldStatic);
		Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyLink), false, &Enemy);
		Params.AddIgnoredActor(&Ally);
		FHitResult Hit;
		return !Enemy.GetWorld()->LineTraceSingleByObjectType(Hit, Enemy.GetPawnViewLocation(), Ally.GetPawnViewLocation(), Objects, Params);
	}
}

bool UEnemyLinkAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	return !Enemy.IsDead();
}

void UEnemyLinkAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	bHolding = false;
	bLinkBroken = false;
}

void UEnemyLinkAbility::HoldLink()
{
	if (AEnemyCharacter* Enemy = GetEnemy())
	{
		bHolding = true;
		NextCheckTime = Enemy->GetWorld()->GetTimeSeconds() + CheckInterval;
		UpdateLink(*Enemy);
	}
}

void UEnemyLinkAbility::TickUse(AEnemyCharacter& Enemy, const float DeltaSeconds)
{
	const double Now = Enemy.GetWorld()->GetTimeSeconds();
	if (bHolding && Now >= NextCheckTime)
	{
		NextCheckTime = Now + CheckInterval;
		UpdateLink(Enemy);
	}
}

void UEnemyLinkAbility::UpdateLink(AEnemyCharacter& Enemy)
{
	if (const AEnemyCharacter* Ally = LinkedAlly.Get(); Ally && IsNear(Enemy, *Ally))
	{
		if (!EnemyLinkAbilityPrivate::IsLineFree(Enemy, *Ally))
		{
			Break();
			return;
		}
	}
	else
	{
		Unlink(Enemy); // gone or away: free to link another at once
	}
	AEnemyCharacter* Best = ChooseAlly(Enemy);
	if (Best && Best != LinkedAlly.Get())
	{
		Link(Enemy, *Best);
	}
}

bool UEnemyLinkAbility::IsNear(const AEnemyCharacter& Enemy, const AEnemyCharacter& Ally) const
{
	return !Ally.IsDead() && FVector::Dist(Ally.GetActorLocation(), Enemy.GetActorLocation()) <= LinkRadius;
}

AEnemyCharacter* UEnemyLinkAbility::ChooseAlly(const AEnemyCharacter& Enemy) const
{
	const UEnemyDirectorSubsystem* Director = Enemy.GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	const FVector Focus = GetTarget() ? GetTarget()->GetActorLocation() : Enemy.GetActorLocation();
	TArray<AEnemyCharacter*> Allies;
	TArray<EnemyBufferLink::FCandidate> Candidates;
	for (TActorIterator<AEnemyCharacter> It(Enemy.GetWorld()); It; ++It)
	{
		AEnemyCharacter* Ally = *It;
		if (Ally == &Enemy || !Ally->bFightsInGroup || !IsNear(Enemy, *Ally) || Ally->GetAbilities()->Find(EnemyTags::Ability_Link))
		{
			continue;
		}
		EnemyBufferLink::FCandidate Candidate;
		Candidate.DistanceToTarget = FVector::Dist(Ally->GetActorLocation(), Focus);
		Candidate.bHasToken = Director && Director->HasAttackToken(Ally);
		Candidate.bReachable = EnemyLinkAbilityPrivate::IsLineFree(Enemy, *Ally);
		Allies.Add(Ally);
		Candidates.Add(Candidate);
	}
	const int32 Index = EnemyBufferLink::Choose(Candidates);
	return Allies.IsValidIndex(Index) ? Allies[Index] : nullptr;
}

void UEnemyLinkAbility::Link(AEnemyCharacter& Enemy, AEnemyCharacter& Ally)
{
	Unlink(Enemy);
	LinkedAlly = &Ally;
	UAbilitySystemComponent* AllyGas = Ally.GetAbilitySystemComponent();
	if (LinkEffect && AllyGas)
	{
		LinkEffectHandle = AllyGas->ApplyGameplayEffectToSelf(LinkEffect->GetDefaultObject<UGameplayEffect>(), Enemy.GetEnemyLevel(),
			AllyGas->MakeEffectContext());
	}
	if (UEnemyTelegraphComponent* Telegraph = Enemy.FindComponentByClass<UEnemyTelegraphComponent>())
	{
		// The sign has no end of its own: it runs until the link ends.
		Telegraph->Start(EEnemyTelegraphKind::Link, TNumericLimits<float>::Max(), FVector::ZeroVector, &Ally);
	}
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: links %s"), *Enemy.GetName(), *Ally.GetName());
}

void UEnemyLinkAbility::Unlink(const AEnemyCharacter& Enemy)
{
	UEnemyTelegraphComponent* Telegraph = Enemy.FindComponentByClass<UEnemyTelegraphComponent>();
	if (Telegraph && Telegraph->GetKind() == EEnemyTelegraphKind::Link)
	{
		Telegraph->Cancel();
	}
	UAbilitySystemComponent* AllyGas = LinkedAlly.IsValid() ? LinkedAlly->GetAbilitySystemComponent() : nullptr;
	if (AllyGas && LinkEffectHandle.IsValid())
	{
		AllyGas->RemoveActiveGameplayEffect(LinkEffectHandle);
	}
	LinkEffectHandle.Invalidate();
	LinkedAlly.Reset();
}

void UEnemyLinkAbility::LetGo()
{
	if (const AEnemyCharacter* Enemy = GetEnemy())
	{
		Unlink(*Enemy);
	}
}

void UEnemyLinkAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	bLinkBroken = LinkedAlly.IsValid();
	Unlink(Enemy);
	Super::OnEnded(Enemy, bBroken);
}

void UEnemyLinkAbility::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (bLinkBroken)
	{
		Super::ApplyCooldown(Handle, ActorInfo, ActivationInfo);
	}
}

#if WITH_EDITOR
EDataValidationResult UEnemyLinkAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (LinkRadius <= 0.f || !LinkEffect)
	{
		Context.AddError(INVTEXT("The link reaches nobody or gives nothing: Link Radius, Link Effect."));
	}
	if (bAttack || bStandsStill)
	{
		Context.AddError(INVTEXT("The link is no attack and is held on the move: Attack and Stands Still must be off."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
