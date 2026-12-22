#include "Enemies/Types/EnemyCyberDog.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/DeathRagdollComponent.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyMeleeBite.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

namespace EnemyCyberDogTuning
{
	constexpr float Radius = 40.f;
	constexpr float HalfHeight = 45.f;
	constexpr float SpeedFactor = 1.6f;
	/** The lunge stops this close to where the target stood (fraction of BiteReach). */
	constexpr float LungeStopFraction = 0.5f;

	/** The imported mesh faces +Y with its pivot at the feet, 77 x 26 x 60 cm: scaled up to the type's size, centred. */
	constexpr float MeshScale = 1.4f;
	constexpr float MeshBackOffset = 9.f;
}

namespace EnemyCyberDogAssets
{
	const TCHAR* const Mesh = TEXT("/Game/Enemies/Meshes/Common/Common/Common/kobo_shiba_inu.kobo_shiba_inu");

	FString Clip(const TCHAR* Name)
	{
		return FString::Printf(TEXT("/Game/Enemies/Animations/Common/Common/Common/kobo_shiba_inukobo_shiba_inu_rig_%s.kobo_shiba_inukobo_shiba_inu_rig_%s"), Name, Name);
	}

	UAnimSequenceBase* FindClip(const TCHAR* Name)
	{
		const FString Path = Clip(Name); // the finder keeps the pointer: the string must outlive it
		ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Finder(*Path);
		return Finder.Object;
	}
}

AEnemyCyberDog::AEnemyCyberDog()
{
	using namespace EnemyCyberDogTuning;
	GetLook()->Look = EnemyLooks::CyberDog();
	GetLook()->bTintBodyMesh = false; // the mesh keeps its own palette texture
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Telegraph->MarkerOffset = FVector(0.f, 0.f, HalfHeight + 25.f);

	// Low and long: a small capsule, the head at its front top (inside the capsule, so a capsule hit finds it).
	GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
	GetHeadWeakSpot()->SetSphereRadius(14.f);
	GetHeadWeakSpot()->SetRelativeLocation(FVector(Radius - 16.f, 0.f, HalfHeight - 20.f));
	GetCharacterMovement()->MaxWalkSpeed *= SpeedFactor;
	CombatOrientation = EEnemyOrientationMode::OrientToMovement; // a dog runs where it goes

	static ConstructorHelpers::FObjectFinderOptional<USkeletalMesh> MeshFinder(EnemyCyberDogAssets::Mesh);
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetSkeletalMeshAsset(MeshFinder.Get());
	Body->SetRelativeTransform(FTransform(FRotator(0.f, -90.f, 0.f), FVector(-MeshBackOffset, 0.f, -HalfHeight), FVector(MeshScale)));
	// The imported physics asset is two 70 cm capsules (the rig is scaled by 100): no collision, bounds of the mesh itself,
	// and no ragdoll - the death clip plays while the body stays.
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->bComponentUseFixedSkelBounds = true;
	GetDeathRagdoll()->bRagdollOnDeath = false;
	Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Body->SetAnimInstanceClass(UClipBlendAnimInstance::StaticClass());
	static struct FClipFinders
	{
		FCyberDogClips Clips;
		FClipFinders()
		{
			using EnemyCyberDogAssets::FindClip;
			Clips.Idle = FindClip(TEXT("Idle"));
			Clips.Walk = FindClip(TEXT("Walk"));
			Clips.Run = FindClip(TEXT("Run"));
			Clips.WindUp = FindClip(TEXT("Jump_Start"));
			Clips.Lunge = FindClip(TEXT("Jump_Air"));
			Clips.Recover = FindClip(TEXT("Attack"));
			Clips.Death = FindClip(TEXT("Death"));
		}
	} ClipFinders;
	Clips = ClipFinders.Clips;
	DeathLifeSpan = (Clips.Death ? Clips.Death->GetPlayLength() : 0.f) + 1.5f;

	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
	RoleBandOverrides.Add(EEnemyRole::Pressure, FEnemyDistanceBand(0.f, 150.f));
	RoleBandOverrides.Add(EEnemyRole::Flank, FEnemyDistanceBand(0.f, 150.f));
	AttackAbility = nullptr; // it bites, it does not shoot
	AttackStats.Reset();
}

bool AEnemyCyberDog::CanAttack(const AActor* Target) const
{
	if (!Target || FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) > LeapRange)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CyberDogLeap), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == Target;
}

void AEnemyCyberDog::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	// Once crouched it is committed: the lunge goes on even if the token is gone (predictable for the player).
	if (MeleeState == EEnemyMeleeState::Idle && bMayAttack && !IsDead() && CanAttack(Target))
	{
		StartWindUp(Target);
	}
}

void AEnemyCyberDog::StopAttack()
{
	Telegraph->Cancel();
	if (MeleeState == EEnemyMeleeState::Lunge)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	MeleeState = EEnemyMeleeState::Idle;
	AttackTarget.Reset();
}

void AEnemyCyberDog::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer)
	{
		UpdateAnimation();
	}
	if (!HasAuthority())
	{
		return;
	}
	if (MeleeState == EEnemyMeleeState::Lunge)
	{
		const bool bArrived = FVector::Dist2D(GetActorLocation(), LungeGoal) <= EnemyCyberDogTuning::LungeStopFraction * BiteReach;
		if (bArrived || Now() >= StateEnd)
		{
			EndLunge();
		}
		else
		{
			GetCharacterMovement()->Velocity = LungeDirection * LungeSpeed;
		}
	}
	else if (MeleeState == EEnemyMeleeState::Recover)
	{
		if (Now() >= StateEnd)
		{
			MeleeState = EEnemyMeleeState::Idle;
		}
		else
		{
			GetCharacterMovement()->StopMovementKeepPathing(); // stands still: the moment to shoot it
		}
	}
}

void AEnemyCyberDog::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemyCyberDog::HandleTelegraphFinished);
		GetDiedDelegate().AddWeakLambda(this, [this](AEnemyCharacter*)
		{
			bDying = true;
			ForceNetUpdate();
		});
	}
}

void AEnemyCyberDog::StartWindUp(const AActor* Target)
{
	MeleeState = EEnemyMeleeState::WindUp;
	AttackTarget = Target;
	GetCharacterMovement()->StopMovementImmediately();
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	if (!ToTarget.IsNearlyZero())
	{
		SetActorRotation(ToTarget.Rotation());
	}
	Telegraph->Start(EEnemyTelegraphKind::WindUp, WindUpTime, FVector::ZeroVector, const_cast<AActor*>(Target));
}

void AEnemyCyberDog::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::WindUp && MeleeState == EEnemyMeleeState::WindUp)
	{
		StartLunge();
	}
}

void AEnemyCyberDog::StartLunge()
{
	// Straight at where the target stands now; it does not follow a target that steps aside.
	const AActor* Target = AttackTarget.Get();
	LungeGoal = Target ? Target->GetActorLocation() : GetActorLocation() + GetActorForwardVector() * LeapRange;
	const FVector ToGoal = (LungeGoal - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	LungeDirection = ToGoal.IsNearlyZero() ? GetActorForwardVector() : ToGoal.GetSafeNormal();
	SetActorRotation(LungeDirection.Rotation());
	const float Length = FMath::Max(ToGoal.Size() - EnemyCyberDogTuning::LungeStopFraction * BiteReach, 0.f);
	StateEnd = Now() + FMath::Clamp(Length / LungeSpeed, MinLungeTime, MaxLungeTime);
	MeleeState = EEnemyMeleeState::Lunge;
	GetCharacterMovement()->SetMovementMode(MOVE_Flying); // no friction or gravity: a straight dash at full speed
	GetCharacterMovement()->Velocity = LungeDirection * LungeSpeed;
}

void AEnemyCyberDog::EndLunge()
{
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Bite();
	MeleeState = EEnemyMeleeState::Recover;
	StateEnd = Now() + RecoverTime;
}

void AEnemyCyberDog::Bite() const
{
	AActor* Target = const_cast<AActor*>(AttackTarget.Get());
	if (!Target || !EnemyMeleeBite::CanBite(GetActorLocation(), LungeDirection, Target->GetActorLocation(), BiteReach, BiteHalfAngle))
	{
		return;
	}
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Target))
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, BiteDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel()));
		Damage.Instigator = const_cast<AEnemyCyberDog*>(this);
		Receiver->ReceiveShotDamage(Damage, FHitResult());
	}
}

void AEnemyCyberDog::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCyberDog, MeleeState);
	DOREPLIFETIME(AEnemyCyberDog, bDying);
}

float AEnemyCyberDog::GetStateDuration(const EEnemyMeleeState State) const
{
	switch (State)
	{
	case EEnemyMeleeState::WindUp: return WindUpTime;
	case EEnemyMeleeState::Lunge: return MaxLungeTime;
	case EEnemyMeleeState::Recover: return RecoverTime;
	default: return 0.f;
	}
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
	const float Duration = GetStateDuration(MeleeState);
	const float Rate = Pick.bFitToState && Clip && Duration > 0.f ? Clip->GetPlayLength() / Duration : Pick.Rate;
	Anim->PlayClip(Clip, Pick.bLoop, Rate, AnimTuning.BlendTime);
}

double AEnemyCyberDog::Now() const
{
	return GetWorld()->GetTimeSeconds();
}
