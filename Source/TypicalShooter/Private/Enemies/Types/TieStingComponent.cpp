#include "Enemies/Types/TieStingComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

float FTieStrike::GetReach(const double Now) const
{
	if (Step != ETieStingStep::Out)
	{
		return 0.f;
	}
	const float Elapsed = static_cast<float>(Now - StartTime);
	const float Out = Duration > 0.f ? Elapsed / Duration : 1.f;
	const float Back = RetractTime > 0.f ? (Elapsed - Duration) / RetractTime : 1.f;
	return Length * FMath::Clamp(Elapsed < Duration ? Out : 1.f - Back, 0.f, 1.f);
}

UTieStingComponent::UTieStingComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
}

void UTieStingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTieStingComponent, Strike);
	DOREPLIFETIME(UTieStingComponent, Watched);
}

double UTieStingComponent::GetServerTime() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

float UTieStingComponent::GetReach() const
{
	return Strike.GetReach(GetServerTime());
}

ETieMove UTieStingComponent::GetMove(float& OutProgress) const
{
	const float Elapsed = static_cast<float>(GetServerTime() - Strike.StartTime);
	const auto Part = [](const float Time, const float Whole) { return Whole > 0.f ? FMath::Clamp(Time / Whole, 0.f, 1.f) : 1.f; };
	OutProgress = Part(Elapsed, Strike.Duration);
	switch (Strike.Step)
	{
	case ETieStingStep::Raised:
		return ETieMove::WindUp;
	case ETieStingStep::Out:
		if (Elapsed < Strike.Duration)
		{
			return ETieMove::DartOut;
		}
		OutProgress = Part(Elapsed - Strike.Duration, Strike.RetractTime);
		return ETieMove::DrawBack;
	default:
		OutProgress = 0.f;
		return Watched ? ETieMove::Watch : ETieMove::Search;
	}
}

bool UTieStingComponent::IsFromLeftOf(const AActor& Target) const
{
	const FVector Ahead = GetAttachParent() ? GetAttachParent()->GetForwardVector() : GetForwardVector();
	const double Yaw = FMath::FindDeltaAngleDegrees(Ahead.Rotation().Yaw, (Target.GetActorLocation() - GetComponentLocation()).Rotation().Yaw);
	return FMath::Abs(Yaw) <= StraightAngle ? FMath::RandBool() : Yaw > 0.0;
}

void UTieStingComponent::Raise(AActor& Target, const float Duration, const float AimTime)
{
	Strike = FTieStrike();
	Strike.Step = ETieStingStep::Raised;
	Strike.Target = &Target;
	Strike.StartTime = GetServerTime();
	Strike.Duration = Duration;
	Strike.AimTime = AimTime;
	Strike.bFromLeft = IsFromLeftOf(Target);
}

void UTieStingComponent::DartOut(const FVector& Direction, const float Length, const float ExtendTime, const float RetractTime)
{
	const bool bFromLeft = Strike.bFromLeft;
	Strike = FTieStrike();
	Strike.bFromLeft = bFromLeft;
	Strike.Step = ETieStingStep::Out;
	Strike.Direction = Direction;
	Strike.StartTime = GetServerTime();
	Strike.Duration = ExtendTime;
	Strike.RetractTime = RetractTime;
	Strike.Length = Length;
}

void UTieStingComponent::Rest()
{
	Strike = FTieStrike();
}

void UTieStingComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Strike.Step == ETieStingStep::Out)
	{
		Aim = FVector(Strike.Direction).ToOrientationQuat();
		SetWorldRotation(Aim);
		return;
	}
	const bool bHoldsAim = Strike.Step == ETieStingStep::Raised && GetServerTime() - Strike.StartTime >= Strike.AimTime;
	if (!bHoldsAim && GetAttachParent())
	{
		// The world's up is its up, however its bearer bends.
		const AActor* LookedAt = GetLookedAt();
		const FVector Ahead = LookedAt ? LookedAt->GetActorLocation() - GetComponentLocation() : GetAttachParent()->GetForwardVector() * FVector(1.0, 1.0, 0.0);
		Aim = FMath::QInterpTo(Aim, Ahead.ToOrientationQuat(), DeltaTime, FollowSpeed);
	}
	SetWorldRotation(Aim);
}

const AActor* UTieStingComponent::GetLookedAt() const
{
	return Strike.Step == ETieStingStep::Raised ? Strike.Target : Watched;
}
