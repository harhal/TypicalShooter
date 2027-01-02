#include "Enemies/KeyCardMountComponent.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDeathComponent.h"
#include "TimerManager.h"

FVector UKeyCardMountComponent::GetFallPlace() const
{
	const FRotator Facing(0.0, GetOwner()->GetActorRotation().Yaw, 0.0);
	return GetOwner()->GetActorLocation() + Facing.RotateVector(FVector(FallsTo, 0.0));
}

TArray<FVector> UKeyCardMountComponent::FindRemainsPlaces() const
{
	const AEnemyCharacter* Boss = Cast<AEnemyCharacter>(GetOwner());
	return Boss && Boss->IsDead() ? Boss->GetDeath()->FindRemainsPlaces() : TArray<FVector>();
}

const UKeyCardMountComponent* UKeyCardMountComponent::FindIn(const TSubclassOf<AActor> Class)
{
	return Class ? AActor::GetActorClassDefaultComponent<UKeyCardMountComponent>(Class) : nullptr;
}

void UKeyCardMountComponent::BeginPlay()
{
	Super::BeginPlay();
	AEnemyCharacter* Boss = Cast<AEnemyCharacter>(GetOwner());
	if (Boss && Boss->HasAuthority())
	{
		Boss->GetDiedDelegate().AddUObject(this, &UKeyCardMountComponent::HandleDied);
		Boss->GetDeath()->OnRemainsLeft.AddUniqueDynamic(this, &UKeyCardMountComponent::HandleRemainsLeft);
	}
}

void UKeyCardMountComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	// Gone, dead or not: the card does not go with him.
	if (Reason == EEndPlayReason::Destroyed && GetOwner()->HasAuthority())
	{
		LetGo.Broadcast();
	}
	Super::EndPlay(Reason);
}

void UKeyCardMountComponent::HandleDied(AEnemyCharacter* Boss)
{
	UEnemyDeathComponent& Death = *Boss->GetDeath();
	if (Death.IsDown())
	{
		HandleDown(false);
		return;
	}
	// Killed in the air; if he never meets the floor, his remains or his end let it go.
	Death.OnDown.AddUniqueDynamic(this, &UKeyCardMountComponent::HandleDown);
}

void UKeyCardMountComponent::HandleDown(const bool bInstant)
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (ComesOffAfter <= 0.f)
	{
		ComeOff();
	}
	else if (!bCameOff && !Timers.IsTimerActive(Timer))
	{
		Timers.SetTimer(Timer, this, &UKeyCardMountComponent::ComeOff, ComesOffAfter);
	}
}

void UKeyCardMountComponent::HandleRemainsLeft()
{
	if (bCameOff)
	{
		LetGo.Broadcast();
		return;
	}
	HandleDown(false);
}

void UKeyCardMountComponent::ComeOff()
{
	bCameOff = true;
	LetGo.Broadcast();
}
