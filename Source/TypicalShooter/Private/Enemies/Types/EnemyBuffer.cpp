#include "Enemies/Types/EnemyBuffer.h"

#include "AbilitySystemComponent.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBufferLink.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "TypicalShooter.h"

AEnemyBuffer::AEnemyBuffer()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Telegraph->MarkerColor = EHudColor::Interactive;
	Beam = CreateDefaultSubobject<UEnemyBeamComponent>(TEXT("Beam"));
	Beam->Kinds = {EEnemyTelegraphKind::Link};
	Beam->Color = EHudColor::Interactive;

	// The focus emitter: the tablet in its hand (the blueprint puts it on that bone).
	Emitter = CreateDefaultSubobject<UEnemyWeakSpotComponent>(TEXT("Emitter"));
	Emitter->SetupAttachment(GetCapsuleComponent());
	Emitter->Kind = EEnemyWeakSpotKind::Core;
	Emitter->MarkerColor = EHudColor::Danger;

	// Its own textures, clips instead of an anim graph and a ragdoll.
	Body = CreateDefaultSubobject<UBufferBodyComponent>(TEXT("Body"));
	GetLook()->bTintBodyMesh = false;
	GetDeathRagdoll()->bRagdollOnDeath = false;
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	GetMesh()->SetAnimInstanceClass(UClipBlendAnimInstance::StaticClass());

	AllowedRoles = {EEnemyRole::Cover};
	CoverUse.Cover = EEnemyCoverUse::Always;
}

void AEnemyBuffer::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	AttackTarget = Target; // the link needs no token
}

void AEnemyBuffer::StopAttack()
{
	if (LinkedAlly.IsValid())
	{
		BreakLink();
	}
}

void AEnemyBuffer::ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location)
{
	if (Spot.Kind == EEnemyWeakSpotKind::Core && LinkedAlly.IsValid())
	{
		BreakLink();
	}
}

void AEnemyBuffer::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (HasAuthority() && !IsDead() && Now >= NextCheckTime)
	{
		NextCheckTime = Now + LinkCheckInterval;
		UpdateLink(Now);
	}
	if (HasAuthority())
	{
		UpdateBody(Now);
	}
}

void AEnemyBuffer::UpdateBody(const double Now) const
{
	const bool bLinkBroken = Now < NextLinkTime;
	Body->SetReaction(IsDead() ? EBufferBodyReaction::Death
		: IsStaggered() ? EBufferBodyReaction::Stagger
		: bLinkBroken ? EBufferBodyReaction::LinkBreak
		: EBufferBodyReaction::None);
}

void AEnemyBuffer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Unlink();
	Super::EndPlay(EndPlayReason);
}

void AEnemyBuffer::UpdateLink(const double Now)
{
	if (const AEnemyCharacter* Ally = LinkedAlly.Get())
	{
		if (Ally->IsDead() || FVector::Dist(Ally->GetActorLocation(), GetActorLocation()) > LinkRadius)
		{
			Unlink(); // gone or away: free to link another at once
		}
		else if (!CanReach(*Ally))
		{
			BreakLink();
			return;
		}
	}
	else if (LinkedAlly.IsStale())
	{
		Unlink();
	}
	if (Now < NextLinkTime)
	{
		return;
	}
	AEnemyCharacter* Best = ChooseAlly();
	if (Best && Best != LinkedAlly.Get())
	{
		Link(*Best);
	}
}

AEnemyCharacter* AEnemyBuffer::ChooseAlly() const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	const FVector Focus = AttackTarget.IsValid() ? AttackTarget->GetActorLocation() : GetActorLocation();
	TArray<AEnemyCharacter*> Allies;
	TArray<EnemyBufferLink::FCandidate> Candidates;
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		AEnemyCharacter* Ally = *It;
		if (Ally == this || Ally->IsDead() || FVector::Dist(Ally->GetActorLocation(), GetActorLocation()) > LinkRadius)
		{
			continue;
		}
		EnemyBufferLink::FCandidate Candidate;
		Candidate.DistanceToTarget = FVector::Dist(Ally->GetActorLocation(), Focus);
		Candidate.bHasToken = Director && Director->HasAttackToken(Ally);
		Candidate.bReachable = CanReach(*Ally);
		Allies.Add(Ally);
		Candidates.Add(Candidate);
	}
	const int32 Index = EnemyBufferLink::Choose(Candidates);
	return Allies.IsValidIndex(Index) ? Allies[Index] : nullptr;
}

bool AEnemyBuffer::CanReach(const AEnemyCharacter& Ally) const
{
	// Geometry only: other enemies on the line do not cut the beam, cover does.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BufferLink), false, this);
	Params.AddIgnoredActor(&Ally);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByObjectType(Hit, GetPawnViewLocation(), Ally.GetPawnViewLocation(), Objects, Params);
}

void AEnemyBuffer::Link(AEnemyCharacter& Ally)
{
	Unlink();
	LinkedAlly = &Ally;
	if (UGasDamageReceiverComponent* Receiver = Ally.FindComponentByClass<UGasDamageReceiverComponent>())
	{
		Receiver->SetIncomingScale(this, LinkDamageScale);
	}
	UAbilitySystemComponent* AllyAsc = Ally.GetAbilitySystemComponent();
	if (LinkEffect && AllyAsc)
	{
		LinkEffectHandle = AllyAsc->ApplyGameplayEffectToSelf(LinkEffect->GetDefaultObject<UGameplayEffect>(), GetEnemyLevel(),
			AllyAsc->MakeEffectContext());
	}
	// The sign has no end of its own: it runs until the link ends.
	Telegraph->Start(EEnemyTelegraphKind::Link, TNumericLimits<float>::Max(), FVector::ZeroVector, &Ally);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: buffer links %s"), *GetName(), *Ally.GetName());
}

void AEnemyBuffer::Unlink()
{
	AEnemyCharacter* Ally = LinkedAlly.Get();
	LinkedAlly.Reset();
	if (Telegraph && Telegraph->GetKind() == EEnemyTelegraphKind::Link)
	{
		Telegraph->Cancel();
	}
	if (!Ally)
	{
		return;
	}
	if (UGasDamageReceiverComponent* Receiver = Ally->FindComponentByClass<UGasDamageReceiverComponent>())
	{
		Receiver->ClearIncomingScale(this);
	}
	if (UAbilitySystemComponent* AllyAsc = Ally->GetAbilitySystemComponent(); AllyAsc && LinkEffectHandle.IsValid())
	{
		AllyAsc->RemoveActiveGameplayEffect(LinkEffectHandle);
	}
	LinkEffectHandle.Invalidate();
}

void AEnemyBuffer::BreakLink()
{
	Unlink();
	NextLinkTime = GetWorld()->GetTimeSeconds() + RelinkCooldown;
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: buffer link broken"), *GetName());
}
