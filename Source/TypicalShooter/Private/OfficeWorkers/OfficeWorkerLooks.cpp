#include "OfficeWorkers/OfficeWorkerLooks.h"

#include "OfficeWorkers/OfficeWorkerKit.h"
#include "Random/WeightedRandom.h"

namespace OfficeWorkerLookPicking
{
	/** Every decision has random numbers of its own, so one set by hand does not shift the others. */
	enum class EDecision : uint8
	{
		Body,
		Hair,
		Beard,
		Glasses,
		Accessory,
		HairColor,
		SkinTone,
		Clothes
	};

	struct FWearableDecision
	{
		EOfficeWorkerSlot Slot;
		EDecision Decision;
		float NoneChance;
	};

	FRandomStream MakeStream(int32 Seed, EDecision Decision)
	{
		return FRandomStream(static_cast<int32>(HashCombine(GetTypeHash(Seed), GetTypeHash(Decision))));
	}

	/** Whether the part goes with everything already in the look. */
	bool Fits(const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look, EOfficeWorkerSlot Slot, FName Part)
	{
		for (const EOfficeWorkerSlot Other : TEnumRange<EOfficeWorkerSlot>())
		{
			if (Other != Slot && !Kit.GoTogether(Slot, Part, Other, Look.GetPart(Other)))
			{
				return false;
			}
		}
		return true;
	}

	/** One of the parts by weight among those that go with the look; None if there are none. */
	template <typename PartType>
	FName PickPart(const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look, EOfficeWorkerSlot Slot, const TArray<PartType>& Parts, FRandomStream& Stream)
	{
		TArray<float> Weights;
		for (const PartType& Part : Parts)
		{
			Weights.Add(Fits(Kit, Look, Slot, Part.Name) ? Part.Weight : 0.f);
		}
		const int32 Index = WeightedRandom::PickIndex(Stream, Weights);
		return Parts.IsValidIndex(Index) ? Parts[Index].Name : FName();
	}

	FName PickBody(const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& HandSet, int32 Seed)
	{
		FRandomStream Stream = MakeStream(Seed, EDecision::Body);
		const FName Fitting = PickPart(Kit, HandSet, EOfficeWorkerSlot::Body, Kit.Bodies, Stream);
		// The parts set by hand may suit no body together: the hand wins, any body wears them.
		return Fitting.IsNone() ? PickPart(Kit, FOfficeWorkerLook(), EOfficeWorkerSlot::Body, Kit.Bodies, Stream) : Fitting;
	}

	int32 PickColor(int32 Num, int32 Seed, EDecision Decision)
	{
		return Num > 0 ? MakeStream(Seed, Decision).RandHelper(Num) : INDEX_NONE;
	}
}

FOfficeWorkerLook OfficeWorkerLooks::Pick(const UOfficeWorkerKit& Kit, const TMap<EOfficeWorkerSlot, FName>& HandSet, int32 Seed)
{
	using namespace OfficeWorkerLookPicking;
	FOfficeWorkerLook Look;
	for (const TPair<EOfficeWorkerSlot, FName>& Part : HandSet)
	{
		Look.SetPart(Part.Key, Part.Value);
	}
	if (Look.Body.IsNone())
	{
		Look.Body = PickBody(Kit, Look, Seed);
	}
	const FWearableDecision Decisions[] = {
		{EOfficeWorkerSlot::Hair, EDecision::Hair, 0.f},
		{EOfficeWorkerSlot::Beard, EDecision::Beard, Kit.NoBeardChance},
		{EOfficeWorkerSlot::Glasses, EDecision::Glasses, Kit.NoGlassesChance},
		{EOfficeWorkerSlot::Accessory, EDecision::Accessory, Kit.NoAccessoryChance}};
	for (const FWearableDecision& Each : Decisions)
	{
		if (HandSet.Contains(Each.Slot))
		{
			continue;
		}
		FRandomStream Stream = MakeStream(Seed, Each.Decision);
		if (Stream.FRand() >= Each.NoneChance)
		{
			Look.SetPart(Each.Slot, PickPart(Kit, Look, Each.Slot, Kit.GetWearables(Each.Slot), Stream));
		}
	}
	Look.HairColor = PickColor(Kit.HairColors.Num(), Seed, EDecision::HairColor);
	Look.SkinTone = PickColor(Kit.SkinTones.Num(), Seed, EDecision::SkinTone);
	Look.Clothes = PickColor(Kit.Clothes.Num(), Seed, EDecision::Clothes);
	return Look;
}
