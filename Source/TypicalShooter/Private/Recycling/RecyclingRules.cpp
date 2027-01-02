#include "Recycling/RecyclingRules.h"

namespace RecyclingRulesPrivate
{
	const FRecyclingOutput* FindOutput(const TConstArrayView<FRecyclingOutput> Outputs, const FGameplayTag& Kind)
	{
		return Outputs.FindByPredicate([&Kind](const FRecyclingOutput& Output)
		{
			return Output.Cargo == Kind && Output.Item && Output.ItemsPerUnit > 0.f;
		});
	}
}

void Recycling::Merge(TArray<FCargoUnits>& Cargo, const FGameplayTag& Kind, const float Amount)
{
	FCargoUnits* Same = Cargo.FindByPredicate([&Kind](const FCargoUnits& Units) { return Units.Kind == Kind; });
	FCargoUnits& Units = Same ? *Same : Cargo.Add_GetRef({Kind, 0.f});
	Units.Amount += Amount;
}

bool Recycling::CanProcess(const TConstArrayView<FCargoUnits> Cargo, const TConstArrayView<FRecyclingOutput> Outputs)
{
	return Cargo.ContainsByPredicate([&Outputs](const FCargoUnits& Units)
	{
		return Units.Amount > UE_KINDA_SMALL_NUMBER && RecyclingRulesPrivate::FindOutput(Outputs, Units.Kind);
	});
}

TArray<Recycling::FMade> Recycling::Process(TArray<FCargoUnits>& Cargo, const TConstArrayView<FRecyclingOutput> Outputs)
{
	TArray<FMade> Made;
	TArray<FCargoUnits> Left;
	for (const FCargoUnits& Units : Cargo)
	{
		const FRecyclingOutput* Output = RecyclingRulesPrivate::FindOutput(Outputs, Units.Kind);
		if (!Output)
		{
			continue;
		}
		const int32 Count = FMath::FloorToInt32(Units.Amount * Output->ItemsPerUnit + UE_KINDA_SMALL_NUMBER);
		if (Count > 0)
		{
			Made.Add({Output->Item, Count});
		}
		const float Rest = Units.Amount - Count / Output->ItemsPerUnit;
		if (Rest > UE_KINDA_SMALL_NUMBER)
		{
			Left.Add({Units.Kind, Rest});
		}
	}
	Cargo = MoveTemp(Left);
	return Made;
}

FGameplayTag Recycling::GetKindInCell(const TConstArrayView<FCargoUnits> Cargo, const int32 Cell)
{
	float Below = 0.f;
	for (const FCargoUnits& Units : Cargo)
	{
		Below += Units.Amount;
		if (Below > Cell + UE_KINDA_SMALL_NUMBER)
		{
			return Units.Kind;
		}
	}
	return FGameplayTag();
}
