#include "OfficeWorkers/OfficeWorkerKit.h"

#include "Content/ProblemText.h"
#include "Misc/DataValidation.h"

namespace OfficeWorkerKitRules
{
	bool Wears(const FOfficeWorkerBody& Body, const FOfficeWorkerWearable& Part)
	{
		return (Part.BodyGroups & (1 << static_cast<int32>(Body.Group))) != 0
			&& (Part.OnlyBodies.IsEmpty() || Part.OnlyBodies.Contains(Body.Name))
			&& (Part.OnlyComplexions.IsEmpty() || Part.OnlyComplexions.Contains(Body.Complexion));
	}

	void CheckPart(const FOfficeWorkerPart& Part, TSet<FName>& Names, TArray<FString>& Problems)
	{
		bool bTaken = false;
		Names.Add(Part.Name, &bTaken);
		if (Part.Name.IsNone())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("A part has no name")));
		}
		else if (bTaken)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("The name %s is used twice"), *Part.Name.ToString()));
		}
		if (Part.Mesh.IsNull())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("The part %s has no mesh"), *Part.Name.ToString()));
		}
	}

	void CheckComplexions(const UOfficeWorkerKit& Kit, TArray<FString>& Problems)
	{
		TSet<FName> Names;
		for (const FOfficeWorkerComplexion& Complexion : Kit.Complexions)
		{
			bool bTaken = false;
			Names.Add(Complexion.Name, &bTaken);
			if (Complexion.Name.IsNone() || bTaken)
			{
				Problems.Add(PROBLEM_TEXT(TEXT("A complexion has no name of its own: %s"), *Complexion.Name.ToString()));
			}
			if (Complexion.SkinTones.IsEmpty() || Complexion.HairColors.IsEmpty())
			{
				Problems.Add(PROBLEM_TEXT(TEXT("The complexion %s has no skin tones or no hair colours"), *Complexion.Name.ToString()));
			}
		}
	}

	void CheckBodies(const UOfficeWorkerKit& Kit, TArray<FString>& Problems)
	{
		for (const FOfficeWorkerBody& Body : Kit.Bodies)
		{
			if (!Kit.FindComplexionOf(Body.Name))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("The body %s has an unknown complexion"), *Body.Name.ToString()));
			}
			if (Body.Scale <= 0.f)
			{
				Problems.Add(PROBLEM_TEXT(TEXT("The body %s has no scale"), *Body.Name.ToString()));
			}
			const auto CanBePicked = [&Body](const FOfficeWorkerWearable& Part) { return Part.Weight > 0.f && Wears(Body, Part); };
			if (!Kit.Hair.ContainsByPredicate(CanBePicked))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("No hair can be picked for the body %s"), *Body.Name.ToString()));
			}
			if (!Kit.NeckImplants.ContainsByPredicate(CanBePicked))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("No neck implant can be picked for the body %s"), *Body.Name.ToString()));
			}
		}
	}

	void CheckWearables(const UOfficeWorkerKit& Kit, const TArray<FOfficeWorkerWearable>& Parts, TArray<FString>& Problems)
	{
		for (const FOfficeWorkerWearable& Part : Parts)
		{
			if (!Kit.Bodies.ContainsByPredicate([&Part](const FOfficeWorkerBody& Body) { return Wears(Body, Part); }))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("No body wears the part %s"), *Part.Name.ToString()));
			}
			for (const FName Complexion : Part.OnlyComplexions)
			{
				if (!Kit.Complexions.ContainsByPredicate([Complexion](const FOfficeWorkerComplexion& Each) { return Each.Name == Complexion; }))
				{
					Problems.Add(PROBLEM_TEXT(TEXT("The part %s is for an unknown complexion %s"), *Part.Name.ToString(), *Complexion.ToString()));
				}
			}
		}
	}
}

const FOfficeWorkerBody* UOfficeWorkerKit::FindBody(FName Name) const
{
	return Name.IsNone() ? nullptr : Bodies.FindByPredicate([Name](const FOfficeWorkerBody& Body) { return Body.Name == Name; });
}

const FOfficeWorkerComplexion* UOfficeWorkerKit::FindComplexionOf(FName BodyName) const
{
	const FOfficeWorkerBody* Body = FindBody(BodyName);
	return Body && !Body->Complexion.IsNone()
		? Complexions.FindByPredicate([Body](const FOfficeWorkerComplexion& Each) { return Each.Name == Body->Complexion; })
		: nullptr;
}

const TArray<FOfficeWorkerWearable>& UOfficeWorkerKit::GetWearables(EOfficeWorkerSlot Slot) const
{
	static const TArray<FOfficeWorkerWearable> Nothing;
	switch (Slot)
	{
	case EOfficeWorkerSlot::Hair: return Hair;
	case EOfficeWorkerSlot::Beard: return Beards;
	case EOfficeWorkerSlot::Glasses: return Glasses;
	case EOfficeWorkerSlot::Accessory: return Accessories;
	case EOfficeWorkerSlot::NeckImplant: return NeckImplants;
	case EOfficeWorkerSlot::HeadImplant: return HeadImplants;
	case EOfficeWorkerSlot::EyeImplant: return EyeImplants;
	case EOfficeWorkerSlot::JawImplant: return JawImplants;
	case EOfficeWorkerSlot::ArmImplant: return ArmImplants;
	case EOfficeWorkerSlot::LegImplant: return LegImplants;
	default: return Nothing;
	}
}

const FOfficeWorkerPart* UOfficeWorkerKit::FindPart(EOfficeWorkerSlot Slot, FName Name) const
{
	if (Slot == EOfficeWorkerSlot::Body)
	{
		return FindBody(Name);
	}
	return Name.IsNone() ? nullptr
		: GetWearables(Slot).FindByPredicate([Name](const FOfficeWorkerWearable& Part) { return Part.Name == Name; });
}

bool UOfficeWorkerKit::GoTogether(EOfficeWorkerSlot SlotA, FName A, EOfficeWorkerSlot SlotB, FName B) const
{
	if (A.IsNone() || B.IsNone())
	{
		return true;
	}
	if (SlotB == EOfficeWorkerSlot::Body)
	{
		return SlotA == EOfficeWorkerSlot::Body || GoTogether(SlotB, B, SlotA, A);
	}
	if (SlotA == EOfficeWorkerSlot::Body)
	{
		const FOfficeWorkerBody* Body = FindBody(A);
		const FOfficeWorkerWearable* Part = GetWearables(SlotB).FindByPredicate([B](const FOfficeWorkerWearable& Each) { return Each.Name == B; });
		if (Body && Part && !OfficeWorkerKitRules::Wears(*Body, *Part))
		{
			return false;
		}
	}
	return !ForbiddenPairs.ContainsByPredicate([A, B](const FOfficeWorkerForbiddenPair& Pair)
	{
		return (Pair.First == A && Pair.Second == B) || (Pair.First == B && Pair.Second == A);
	});
}

TArray<FString> UOfficeWorkerKit::FindProblems() const
{
	TArray<FString> Problems;
	TSet<FName> Names;
	for (const FOfficeWorkerBody& Body : Bodies)
	{
		OfficeWorkerKitRules::CheckPart(Body, Names, Problems);
	}
	for (const EOfficeWorkerSlot Slot : TEnumRange<EOfficeWorkerSlot>())
	{
		const TArray<FOfficeWorkerWearable>& Parts = GetWearables(Slot);
		for (const FOfficeWorkerWearable& Part : Parts)
		{
			OfficeWorkerKitRules::CheckPart(Part, Names, Problems);
		}
		OfficeWorkerKitRules::CheckWearables(*this, Parts, Problems);
	}
	OfficeWorkerKitRules::CheckComplexions(*this, Problems);
	OfficeWorkerKitRules::CheckBodies(*this, Problems);
	for (const FOfficeWorkerForbiddenPair& Pair : ForbiddenPairs)
	{
		if (!Names.Contains(Pair.First) || !Names.Contains(Pair.Second))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("The forbidden pair %s and %s names an unknown part"), *Pair.First.ToString(), *Pair.Second.ToString()));
		}
	}
	if (Bodies.IsEmpty() || Clothes.IsEmpty())
	{
		Problems.Add(PROBLEM_TEXT(TEXT("The kit has no bodies or an empty palette")));
	}
	for (const FName Parameter : {ColorParameters.Hair, ColorParameters.Skin, ColorParameters.Shirt, ColorParameters.Trousers, ColorParameters.SecondLayer})
	{
		if (Parameter.IsNone())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("A colour has no material parameter")));
		}
	}
	if (Neck.PortSocket.IsNone())
	{
		Problems.Add(PROBLEM_TEXT(TEXT("The neck has no socket")));
	}
	if (Neck.GlowParameter.IsNone() || Neck.Glow <= 0.f)
	{
		Problems.Add(PROBLEM_TEXT(TEXT("The neck implant cannot glow")));
	}
	return Problems;
}

#if WITH_EDITOR
EDataValidationResult UOfficeWorkerKit::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FString> Problems = FindProblems();
	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context),
		Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
#endif
