#include "Enemies/Types/EnemyCentaur.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"

AEnemyCentaur::AEnemyCentaur(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(TEXT("Head Weak Spot")))
{
	GetStagger()->Settings.bEnabled = false;
	bCanRetreat = false;
	CoverUse.Pressure = CoverUse.Flank = CoverUse.Cover = EEnemyCoverUse::Never;
	Bucket = CreateDefaultSubobject<UEnemyBodyPartComponent>(TEXT("Bucket"));
	Bucket->SetupAttachment(GetCapsuleComponent());
	Bucket->bShield = true;
}

void AEnemyCentaur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCentaur, bBucketRaised);
}

void AEnemyCentaur::BeginPlay()
{
	Super::BeginPlay();
	PlaceBucket();
	OnBucketMoved(bBucketRaised, true);
	GetAbilitySystemComponent()->RegisterGameplayTagEvent(EnemyTags::State_Staggered).AddUObject(this, &AEnemyCentaur::HandleStaggered);
}

bool AEnemyCentaur::Stun()
{
	if (!HasAuthority() || IsDead() || IsStaggered())
	{
		return false;
	}
	GetStagger()->Stagger(StunTime);
	return true;
}

void AEnemyCentaur::HandleStaggered(const FGameplayTag Tag, const int32 Count)
{
	const bool bStunned = Count > 0;
	if (HasAuthority() && !IsDead())
	{
		SetBucketRaised(!bStunned);
		// Without a movement mode it does not turn to its target either.
		GetCharacterMovement()->SetMovementMode(bStunned ? MOVE_None : MOVE_Walking);
	}
	OnStunChanged(bStunned);
}

bool AEnemyCentaur::SetBucketRaised(const bool bRaised)
{
	if (!HasAuthority() || IsDead() || bRaised == bBucketRaised)
	{
		return false;
	}
	bBucketRaised = bRaised;
	OnRep_BucketRaised();
	return true;
}

void AEnemyCentaur::OnRep_BucketRaised()
{
	// Before BeginPlay: that places it.
	if (HasActorBegunPlay())
	{
		PlaceBucket();
		OnBucketMoved(bBucketRaised, false);
	}
}

void AEnemyCentaur::PlaceBucket() const
{
	const FVector Raised = CastChecked<USceneComponent>(Bucket->GetArchetype())->GetRelativeLocation();
	Bucket->SetRelativeLocation(bBucketRaised ? Raised : Raised + BucketLoweredOffset);
}

#if WITH_EDITOR
EDataValidationResult AEnemyCentaur::IsDataValid(FDataValidationContext& Context) const
{
	if (GetStagger()->Settings.bEnabled)
	{
		Context.AddError(INVTEXT("Hits stagger the boss: Stagger -> Settings -> Enabled."));
	}
	if (bCanRetreat || CoverUse.Pressure != EEnemyCoverUse::Never || CoverUse.Flank != EEnemyCoverUse::Never || CoverUse.Cover != EEnemyCoverUse::Never)
	{
		Context.AddError(INVTEXT("The boss retreats or hides: Can Retreat, Cover Use."));
	}
	if (BucketLoweredOffset.IsZero() || !Bucket->bShield)
	{
		Context.AddError(INVTEXT("The bucket does not go down or stops no shots: Bucket Lowered Offset, Bucket -> Shield."));
	}
	if (StunTime <= 0.f)
	{
		Context.AddError(INVTEXT("A broken ram does not stun the boss: Stun Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
