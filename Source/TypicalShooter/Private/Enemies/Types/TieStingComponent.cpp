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
}

void UTieStingComponent::BeginPlay()
{
	Super::BeginPlay();
	RestRotation = GetRelativeRotation();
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

void UTieStingComponent::Raise(AActor& Target, const float Duration)
{
	Strike = FTieStrike();
	Strike.Step = ETieStingStep::Raised;
	Strike.Target = &Target;
	Strike.StartTime = GetServerTime();
	Strike.Duration = Duration;
}

void UTieStingComponent::DartOut(const FVector& Direction, const float Length, const float ExtendTime, const float RetractTime)
{
	Strike = FTieStrike();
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
	Show();
}

void UTieStingComponent::Show()
{
	float Long = RestLength;
	const FRotator& Resting = bHung ? HungRotation : RestRotation;
	switch (Strike.Step)
	{
	case ETieStingStep::Rest:
		SetRelativeRotation(Resting);
		break;
	case ETieStingStep::Raised:
		if (const AActor* Target = Strike.Target; Target && GetAttachParent())
		{
			const FQuat Hanging = GetAttachParent()->GetComponentQuat() * Resting.Quaternion();
			const FQuat Aimed = (Target->GetActorLocation() - GetComponentLocation()).ToOrientationQuat();
			const float Risen = Strike.Duration > 0.f ? static_cast<float>(GetServerTime() - Strike.StartTime) / Strike.Duration : 1.f;
			SetWorldRotation(FQuat::Slerp(Hanging, Aimed, FMath::Clamp(Risen, 0.f, 1.f)));
		}
		break;
	case ETieStingStep::Out:
		SetWorldRotation(FVector(Strike.Direction).ToOrientationQuat());
		Long = FMath::Max(Long, GetReach());
		break;
	}
	SetRelativeScale3D(FVector(RestLength > 0.f ? Long / RestLength : 1.f, 1.f, 1.f));
}
