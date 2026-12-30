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
	UMetaProgressSaveGame& Changed = Edit();
	Changed.MetaCurrency = FMath::Max(0, Changed.MetaCurrency + Amount);
	Commit();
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
	Edit().StoryEvents.AddTag(Event);
	Commit();
}

TArray<int32> UMetaProgressSubsystem::GetInventoryAreas() const
{
	return Progress ? Progress->InventoryAreas : TArray<int32>();
}

void UMetaProgressSubsystem::AddInventoryArea(const int32 Area)
{
	if (Area < 0 || GetInventoryAreas().Contains(Area))
	{
		return;
	}
	Edit().InventoryAreas.Add(Area);
	Commit();
}

void UMetaProgressSubsystem::ClearInventoryAreas()
{
	if (!GetInventoryAreas().IsEmpty())
	{
		Edit().InventoryAreas.Reset();
		Commit();
	}
}

TArray<int32> UMetaProgressSubsystem::GetSlotLevels() const
{
	return Progress ? Progress->SlotLevels : TArray<int32>();
}

void UMetaProgressSubsystem::SetSlotLevel(const int32 Slot, const int32 Level)
{
	const TArray<int32> Levels = GetSlotLevels();
	if (Slot < 0 || Level < 0 || (Levels.IsValidIndex(Slot) ? Levels[Slot] : 0) == Level)
	{
		return;
	}
	TArray<int32>& Changed = Edit().SlotLevels;
	Changed.SetNumZeroed(FMath::Max(Changed.Num(), Slot + 1));
	Changed[Slot] = Level;
	Commit();
}

void UMetaProgressSubsystem::ClearSlotLevels()
{
	if (!GetSlotLevels().IsEmpty())
	{
		Edit().SlotLevels.Reset();
		Commit();
	}
}

UMetaProgressSubsystem* UMetaProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UMetaProgressSubsystem>() : nullptr;
}

UMetaProgressSaveGame& UMetaProgressSubsystem::Edit()
{
	if (!Progress)
	{
		Progress = NewObject<UMetaProgressSaveGame>(this);
	}
	return *Progress;
}

void UMetaProgressSubsystem::Commit()
{
	UGameplayStatics::SaveGameToSlot(Progress, SlotName, 0);
	ChangedDelegate.Broadcast();
}
