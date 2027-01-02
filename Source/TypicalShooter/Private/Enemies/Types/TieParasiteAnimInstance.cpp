#include "Enemies/Types/TieParasiteAnimInstance.h"

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "Push/PushableComponent.h"
#include "ServerClock.h"

void UTieParasiteAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(TryGetPawnOwner());
	if (!Parasite)
	{
		return;
	}
	SetState(FindState(*Parasite), DeltaSeconds);
	if (const AOfficeWorker* Host = Parasite->GetHost())
	{
		Grip = Grips.FindRef(Host->GetLook().Body);
	}
	FollowSting(*Parasite, DeltaSeconds);
	Glow();
}

ETieParasiteBodyState UTieParasiteAnimInstance::FindState(const AEnemyTieParasite& Parasite) const
{
	if (Parasite.IsDead())
	{
		// Killed on its back it stays there.
		return BodyState == ETieParasiteBodyState::Stunned && bSettled ? BodyState : ETieParasiteBodyState::Dead;
	}
	if (Parasite.GetHost())
	{
		return ETieParasiteBodyState::OnNeck;
	}
	// The tag of a stagger is the server's, the stun every machine knows.
	if (Parasite.IsStaggered() || Parasite.GetPushable()->GetHudStun().IsStunned(ServerClock::Now(Parasite.GetWorld())))
	{
		return ETieParasiteBodyState::Stunned;
	}
	if (Parasite.GetCharacterMovement()->MovementMode == MOVE_Flying)
	{
		return ETieParasiteBodyState::Fly;
	}
	// The same warning goes before a strike; then the tie rises.
	if (Parasite.GetTelegraph()->GetKind() == EEnemyTelegraphKind::WindUp && Parasite.GetSting()->GetStep() == ETieStingStep::Rest)
	{
		return ETieParasiteBodyState::Crouch;
	}
	return Parasite.GetVelocity().SizeSquared2D() > FMath::Square(RunSpeed) ? ETieParasiteBodyState::Run : ETieParasiteBodyState::Stand;
}

void UTieParasiteAnimInstance::SetState(const ETieParasiteBodyState State, const float DeltaSeconds)
{
	if (State != BodyState || !bSeen)
	{
		bFoundSo = !bSeen;
		bSeen = true;
		BodyState = State;
		StateTime = 0.f;
	}
	else
	{
		StateTime += DeltaSeconds;
	}
	bSettled = bFoundSo || StateTime >= (BodyState == ETieParasiteBodyState::Stunned ? FallTime : SeatTime);
}

void UTieParasiteAnimInstance::FollowSting(const AEnemyTieParasite& Parasite, const float DeltaSeconds)
{
	const UTieStingComponent& Sting = *Parasite.GetSting();
	const bool bAlive = !Parasite.IsDead() && BodyState != ETieParasiteBodyState::Stunned
		&& (Sting.GetStep() != ETieStingStep::Rest || Parasite.GetHostStage() == ETieHostStage::Aggressive);
	TieWeight = TieBlendTime > 0.f ? FMath::FInterpConstantTo(TieWeight, bAlive ? 1.f : 0.f, DeltaSeconds, 1.f / TieBlendTime) : bAlive;
	if (bAlive)
	{
		TieMove = Sting.GetMove(MoveTime);
		bFromLeft = Sting.IsFromLeft();
		StrikeLength = Sting.GetStrikeLength();
		bFromNeck = Parasite.GetHost() != nullptr;
		// The clips of the tie point ahead of the actor; the mesh is turned to it.
		const FQuat MeshInActor = GetSkelMeshComponent()->GetRelativeRotation().Quaternion();
		const FQuat StingInActor = Parasite.GetActorQuat().Inverse() * Sting.GetComponentQuat();
		TieTurn = (MeshInActor.Inverse() * StingInActor * MeshInActor).Rotator();
	}
}

void UTieParasiteAnimInstance::Glow()
{
	USkeletalMeshComponent& Mesh = *GetSkelMeshComponent();
	if (RestGlow < 0.f)
	{
		const UMaterialInterface* Material = Mesh.GetMaterial(0);
		if (!Material || !Material->GetScalarParameterValue(GlowParameter, RestGlow))
		{
			return;
		}
	}
	const float Raised = GetCurveValue(GlowCurve);
	if (Raised != ShownGlow)
	{
		ShownGlow = Raised;
		Mesh.SetScalarParameterValueOnMaterials(GlowParameter, RestGlow * (1.f + Raised));
	}
}
