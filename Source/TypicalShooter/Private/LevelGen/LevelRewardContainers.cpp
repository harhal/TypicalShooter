#include "LevelGen/LevelRewardContainers.h"

#include "Algo/Transform.h"
#include "Content/ProblemText.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelSeeds.h"
#include "Random/WeightedRandom.h"
#include "Misc/DataValidation.h"

const TArray<FLevelContainerEntry>& ULevelRewardContainers::GetContainers(const ELevelRewardPlace Place) const
{
	switch (Place)
	{
	case ELevelRewardPlace::SmallArena: return SmallArena;
	case ELevelRewardPlace::Upgraded: return Upgraded;
	case ELevelRewardPlace::RewardRoom: return RewardRoom;
	case ELevelRewardPlace::Boss: return Boss;
	default: return BigArena;
	}
}

TSoftClassPtr<AItemsContainer> ULevelRewardContainers::PickContainer(const ELevelRewardPlace Place, const int32 Seed) const
{
	const TArray<FLevelContainerEntry>& Entries = GetContainers(Place);
	TArray<float> Weights;
	Algo::Transform(Entries, Weights, &FLevelContainerEntry::Weight);
	FRandomStream Random = LevelSeeds::MakeStream(Seed, ELevelSeedStream::LevelRewardContainer);
	const int32 Index = WeightedRandom::PickIndex(Random, Weights);
	return Entries.IsValidIndex(Index) ? Entries[Index].Container : nullptr;
}

#if WITH_EDITOR
EDataValidationResult ULevelRewardContainers::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	for (int32 Index = 0; Index < static_cast<int32>(ELevelRewardPlace::Count); ++Index)
	{
		const ELevelRewardPlace Place = static_cast<ELevelRewardPlace>(Index);
		const FString Name = UEnum::GetDisplayValueAsText(Place).ToString();
		bool bGivesOut = false;
		for (const FLevelContainerEntry& Entry : GetContainers(Place))
		{
			bGivesOut |= Entry.Weight > 0.f;
			const UClass* Class = Entry.Weight > 0.f ? Entry.Container.LoadSynchronous() : nullptr;
			if (Entry.Weight > 0.f && (!Class || !Class->GetDefaultObject<AItemsContainer>()->LootTable))
			{
				Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("%s: a container without a class or without a loot table"), *Name)));
			}
		}
		if (!bGivesOut)
		{
			Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("%s: no container stands there"), *Name)));
		}
	}
	return Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : Super::IsDataValid(Context);
}
#endif
