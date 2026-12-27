#include "Meta/MetaProgressSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/MetaProgressSaveGame.h"
#include "Meta/MetaProgressSettings.h"

void UMetaProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Load(GetDefault<UMetaProgressSettings>()->SlotName);
}

void UMetaProgressSubsystem::Load(const FString& Slot)
{
	SlotName = Slot;
	Progress = Cast<UMetaProgressSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Progress)
	{
		Progress = NewObject<UMetaProgressSaveGame>(this);
	}
}

int32 UMetaProgressSubsystem::GetMetaCurrency() const
{
	return Progress ? Progress->MetaCurrency : 0;
}

void UMetaProgressSubsystem::AddMetaCurrency(const int32 Amount)
{
	if (!Progress)
	{
		Progress = NewObject<UMetaProgressSaveGame>(this);
	}
	Progress->MetaCurrency = FMath::Max(0, Progress->MetaCurrency + Amount);
	Save();
	ChangedDelegate.Broadcast();
}

FGameplayTagContainer UMetaProgressSubsystem::GetStoryEvents() const
{
	return Progress ? Progress->StoryEvents : FGameplayTagContainer();
}

void UMetaProgressSubsystem::AddStoryEvent(const FGameplayTag Event)
{
	if (!Event.IsValid() || GetStoryEvents().HasTagExact(Event))
	{
		return;
	}
	if (!Progress)
	{
		Progress = NewObject<UMetaProgressSaveGame>(this);
	}
	Progress->StoryEvents.AddTag(Event);
	Save();
	ChangedDelegate.Broadcast();
}

UMetaProgressSubsystem* UMetaProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UMetaProgressSubsystem>() : nullptr;
}

void UMetaProgressSubsystem::Save() const
{
	UGameplayStatics::SaveGameToSlot(Progress, SlotName, 0);
}
