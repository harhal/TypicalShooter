#include "Enemies/Types/EnemyCyberDog.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/DeathRagdollComponent.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyCyberDog::AEnemyCyberDog()
{
	GetLook()->bTintBodyMesh = false; // the mesh keeps its own palette texture
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	CombatOrientation = EEnemyOrientationMode::OrientToMovement; // a dog runs where it goes

	// Bounds of the mesh itself and no ragdoll: the death clip plays while the body stays.
	USkeletalMeshComponent* Body = GetMesh();
	Body->bComponentUseFixedSkelBounds = true;
	GetDeathRagdoll()->bRagdollOnDeath = false;
	Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Body->SetAnimInstanceClass(UClipBlendAnimInstance::StaticClass());

	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
}

void AEnemyCyberDog::SetMeleeState(const EEnemyMeleeState State, const float Duration)
{
	MeleeState = State;
	MeleeStateDuration = Duration;
}

void AEnemyCyberDog::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateAnimation(); // on a dedicated server too: shots hit the colliders on the bones
}

void AEnemyCyberDog::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetDiedDelegate().AddWeakLambda(this, [this](AEnemyCharacter*)
		{
			bDying = true;
			ForceNetUpdate();
		});
	}
}

void AEnemyCyberDog::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCyberDog, MeleeState);
	DOREPLIFETIME(AEnemyCyberDog, MeleeStateDuration);
	DOREPLIFETIME(AEnemyCyberDog, bDying);
}

void AEnemyCyberDog::UpdateAnimation() const
{
	UClipBlendAnimInstance* Anim = Cast<UClipBlendAnimInstance>(GetMesh()->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const CyberDogAnimation::FPick Pick = CyberDogAnimation::Pick(MeleeState, GetVelocity().Size2D(), AnimTuning, bDying);
	UAnimSequenceBase* Clip = Clips.Get(Pick.Clip);
	const float Rate = Pick.bFitToState && Clip && MeleeStateDuration > 0.f ? Clip->GetPlayLength() / MeleeStateDuration : Pick.Rate;
	Anim->PlayClip(Clip, Pick.bLoop, Rate, AnimTuning.BlendTime);
}
