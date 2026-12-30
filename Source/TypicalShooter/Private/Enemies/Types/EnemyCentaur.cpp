#include "Enemies/Types/EnemyCentaur.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/EnemyBossBarComponent.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"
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
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Phases = CreateDefaultSubobject<UEnemyPhasesComponent>(TEXT("Phases"));
	BossBar = CreateDefaultSubobject<UEnemyBossBarComponent>(TEXT("Boss Bar"));
}

void AEnemyCentaur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCentaur, BucketPosition);
	DOREPLIFETIME(AEnemyCentaur, ActState);
}

void AEnemyCentaur::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Phases->GetChangedDelegate().AddUObject(this, &AEnemyCentaur::OnPhaseChanged);
}

void AEnemyCentaur::BeginPlay()
{
	Super::BeginPlay();
	PlaceBucket();
	OnBucketMoved(BucketPosition, true);
	GetAbilitySystemComponent()->RegisterGameplayTagEvent(EnemyTags::State_Staggered).AddUObject(this, &AEnemyCentaur::HandleStaggered);
	// To who joins during a stun its tag comes before this.
	if (IsStaggered())
	{
		OnStunChanged(true, true);
	}
}

bool AEnemyCentaur::Stun()
{
	if (!HasAuthority() || IsDead() || IsStaggered())
	{
		return false;
	}
	GetStagger()->Stagger(StunTime * UEnemyPhasesComponent::Of(this).StunScale);
	return true;
}

void AEnemyCentaur::HandleStaggered(const FGameplayTag Tag, const int32 Count)
{
	const bool bStunned = Count > 0;
	if (HasAuthority() && !IsDead())
	{
		MoveBucket(bStunned ? EEnemyCentaurBucket::Floor : EEnemyCentaurBucket::Guard);
		// Without a movement mode it does not turn to its target either.
		GetCharacterMovement()->SetMovementMode(bStunned ? MOVE_None : MOVE_Walking);
	}
	OnStunChanged(bStunned, false);
}

bool AEnemyCentaur::MoveBucket(const EEnemyCentaurBucket Position)
{
	if (!HasAuthority() || IsDead() || Position == BucketPosition)
	{
		return false;
	}
	BucketPosition = Position;
	OnRep_BucketPosition();
	return true;
}

void AEnemyCentaur::SetAct(const EEnemyCentaurAct Act, const float Duration)
{
	if (HasAuthority())
	{
		ActState.Act = Act;
		ActState.Duration = Duration;
	}
}

void AEnemyCentaur::OnRep_BucketPosition()
{
	// Before BeginPlay: that places it.
	if (HasActorBegunPlay())
	{
		PlaceBucket();
		OnBucketMoved(BucketPosition, false);
	}
}

void AEnemyCentaur::PlaceBucket() const
{
	const FVector Guard = CastChecked<USceneComponent>(Bucket->GetArchetype())->GetRelativeLocation();
	const FVector Offset = BucketPosition == EEnemyCentaurBucket::Floor ? BucketFloorOffset
		: BucketPosition == EEnemyCentaurBucket::Overhead ? BucketOverheadOffset : FVector::ZeroVector;
	Bucket->SetRelativeLocation(Guard + Offset);
}

bool AEnemyCentaur::Offers(const AActor& Taker) const
{
	const UEnemyTankComponent* Tank = UEnemyTankComponent::FindForUser(*this, Taker);
	return Tank && Tank->Battery.HasCores();
}

bool AEnemyCentaur::Accepts(const AActor& Thing, const AActor& Carrier) const
{
	const UEnemyTankComponent* Tank = UEnemyTankComponent::FindForUser(*this, Carrier);
	return Tank && Tank->Battery.Accepts(Thing);
}

AActor* AEnemyCentaur::TakeOut(const AActor& Taker)
{
	UEnemyTankComponent* Tank = UEnemyTankComponent::FindForUser(*this, Taker);
	return Tank ? Tank->TakeCore() : nullptr;
}

void AEnemyCentaur::PutIn(AActor& Thing, const AActor& Carrier)
{
	if (UEnemyTankComponent* Tank = UEnemyTankComponent::FindForUser(*this, Carrier))
	{
		Tank->PutCore(Thing);
	}
}

FText AEnemyCentaur::GetInteractionName_Implementation() const
{
	const UEnemyTankComponent* Tank = FindComponentByClass<UEnemyTankComponent>();
	return Tank ? Tank->Battery.GetCoreName() : FText::GetEmpty();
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
	if (BucketFloorOffset.IsZero() || BucketOverheadOffset.IsZero() || !Bucket->bShield)
	{
		Context.AddError(INVTEXT("The bucket does not move or stops no shots: Bucket Floor Offset, Bucket Overhead Offset, Bucket -> Shield."));
	}
	if (Phases->Later.IsEmpty())
	{
		Context.AddError(INVTEXT("The boss fights the same to the end: Phases -> Later."));
	}
	if (StunTime <= 0.f)
	{
		Context.AddError(INVTEXT("A broken ram does not stun the boss: Stun Time."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
