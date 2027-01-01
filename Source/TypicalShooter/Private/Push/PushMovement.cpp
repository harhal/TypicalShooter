#include "Push/PushMovement.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

FRootMotionSource_Push::FRootMotionSource_Push()
{
	AccumulateMode = ERootMotionAccumulateMode::Additive;
}

FRootMotionSource* FRootMotionSource_Push::Clone() const
{
	return new FRootMotionSource_Push(*this);
}

bool FRootMotionSource_Push::Matches(const FRootMotionSource* Other) const
{
	// The base checks that Other is of this struct.
	return FRootMotionSource::Matches(Other) && Velocity.Equals(static_cast<const FRootMotionSource_Push*>(Other)->Velocity, 1.0);
}

void FRootMotionSource_Push::PrepareRootMotion(const float SimulationTime, const float MovementTickTime, const ACharacter& Character,
	const UCharacterMovementComponent& MoveComponent)
{
	RootMotionParams.Clear();
	// The mean speed of this step: the way covered does not depend on the frame rate.
	const float Middle = GetTime() + SimulationTime / 2.f;
	const float Share = Duration > 0.f ? FMath::Max(0.f, 1.f - Middle / Duration) : 0.f;
	const float Catchup = MovementTickTime > UE_SMALL_NUMBER ? SimulationTime / MovementTickTime : 1.f;
	RootMotionParams.Set(FTransform(Velocity * Share * Catchup));
	SetTime(GetTime() + SimulationTime);
}

bool FRootMotionSource_Push::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	if (!FRootMotionSource::NetSerialize(Ar, Map, bOutSuccess))
	{
		return false;
	}
	Ar << Velocity;
	bOutSuccess = true;
	return true;
}

UScriptStruct* FRootMotionSource_Push::GetScriptStruct() const
{
	return StaticStruct();
}

void PushMovement::Start(ACharacter& Character, const FVector& Velocity, const float Lift, const float Duration, const float Elapsed)
{
	const TSharedRef<FRootMotionSource_Push> Source = MakeShared<FRootMotionSource_Push>();
	Source->Velocity = Velocity;
	Source->Duration = Duration;
	Source->SetTime(Elapsed);
	Character.GetCharacterMovement()->ApplyRootMotionSource(Source);
	if (Lift > 0.f)
	{
		Character.LaunchCharacter(FVector::UpVector * Lift, false, true);
	}
}
