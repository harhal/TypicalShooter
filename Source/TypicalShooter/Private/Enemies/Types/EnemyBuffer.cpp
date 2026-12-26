#include "Enemies/Types/EnemyBuffer.h"

#include "AbilitySystemComponent.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyLinkAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyBuffer::AEnemyBuffer()
	: Super(FObjectInitializer::Get().SetDefaultSubobjectClass<UBufferBodyComponent>(TEXT("Body")))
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

	// Its own textures, a death clip instead of a ragdoll.
	Body = CastChecked<UBufferBodyComponent>(GetBodyHits());
	GetLook()->bTintBodyMesh = false;
	GetDeathRagdoll()->bRagdollOnDeath = false;

	AllowedRoles = {EEnemyRole::Cover};
	CoverUse.Cover = EEnemyCoverUse::Always;
}

UEnemyLinkAbility* AEnemyBuffer::FindLink() const
{
	return Cast<UEnemyLinkAbility>(GetAbilities()->Find(EnemyTags::Ability_Link));
}

AEnemyCharacter* AEnemyBuffer::GetLinkedAlly() const
{
	const UEnemyLinkAbility* Link = FindLink();
	return Link ? Link->GetLinkedAlly() : nullptr;
}

void AEnemyBuffer::ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location)
{
	if (Spot.Kind == EEnemyWeakSpotKind::Core && GetLinkedAlly())
	{
		GetAbilities()->Cancel(EnemyTags::Ability_Link);
	}
}

void AEnemyBuffer::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		UpdateBody();
	}
}

void AEnemyBuffer::UpdateBody() const
{
	const bool bLinkBroken = GetAbilitySystemComponent()->HasMatchingGameplayTag(EnemyTags::Cooldown_Link);
	Body->SetReaction(IsDead() ? EBufferBodyReaction::Death
		: IsStaggered() ? EBufferBodyReaction::Stagger
		: bLinkBroken ? EBufferBodyReaction::LinkBreak
		: EBufferBodyReaction::None);
}

void AEnemyBuffer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UEnemyLinkAbility* Link = FindLink())
	{
		Link->LetGo();
	}
	Super::EndPlay(EndPlayReason);
}
