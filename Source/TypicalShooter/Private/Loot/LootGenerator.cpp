#include "Loot/LootGenerator.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Loot/LootItemTemplate.h"
#include "Loot/LootItemModifiers.h"
#include "Loot/LootItemText.h"
#include "Loot/LootModifier.h"
#include "Loot/LootModifierPicker.h"
#include "Loot/LootOriginFragment.h"
#include "Random/WeightedRandom.h"
#include "Loot/LootSettings.h"
#include "Loot/LootVarietyFragment.h"
#include "Loot/LootVarietyRoll.h"
#include "PowerGrid/PowerGridFragment.h"

namespace LootGeneratorPrivate
{
	int32 RollOpenFaces(const ULootItemTemplate& Template, FRandomStream& Stream)
	{
		TArray<float> Weights;
		for (const FLootFaceShape& Shape : Template.FaceShapes)
		{
			Weights.Add(Shape.Weight);
		}
		const int32 Picked = WeightedRandom::PickIndex(Stream, Weights);
		const int32 Mask = Picked != INDEX_NONE ? Template.FaceShapes[Picked].OpenFaces : HexFaces::AllFaces;
		return Template.bRandomRotation ? HexFaces::RotateMask(Mask, Stream.RandRange(0, HexFaces::Num - 1)) : Mask;
	}

	FPowerGrid_ItemFragment MakePowerGrid(const ULootItemTemplate& Template, FRandomStream& Stream, const float LevelMultiplier)
	{
		FPowerGrid_ItemFragment PowerGrid;
		PowerGrid.ItemType = Template.ItemType;
		PowerGrid.OpenFaces = RollOpenFaces(Template, Stream);
		if (Template.ItemType == EPowerItemType::Source)
		{
			PowerGrid.Source = Template.Source.Roll(Stream, LevelMultiplier);
		}
		else if (Template.ItemType == EPowerItemType::Receiver)
		{
			PowerGrid.Receiver = Template.Receiver.Roll(Stream, LevelMultiplier);
		}
		return PowerGrid;
	}

	/** With the template's chance, one curse by weight among those allowed for Type; none otherwise (R20, R23).
	 *  Draws nothing from Stream when nothing can be rolled, so templates without curses roll as before. */
	TInstancedStruct<FReceiverCurse> RollCurse(const ULootItemTemplate& Template, const EReceiverSlot Type, FRandomStream& Stream)
	{
		TArray<float> Weights;
		bool bAnyAllowed = false;
		for (const FLootCurseOption& Option : Template.Curses)
		{
			const FReceiverCurse* Curse = Option.Curse.GetPtr<FReceiverCurse>();
			const bool bAllowed = Curse && Curse->AllowsType(Type);
			Weights.Add(bAllowed ? Option.Weight : 0.f);
			bAnyAllowed |= bAllowed && Option.Weight > 0.f;
		}
		if (Template.ItemType != EPowerItemType::Receiver || Template.CurseChance <= 0.f || !bAnyAllowed
			|| Stream.FRand() >= Template.CurseChance)
		{
			return {};
		}
		const int32 Picked = WeightedRandom::PickIndex(Stream, Weights);
		return Picked != INDEX_NONE ? Template.Curses[Picked].Curse : TInstancedStruct<FReceiverCurse>();
	}

	/** Rolled steps sorted by threshold; character effects get the item level. */
	TArray<FLootRolledModifier> RollModifiers(TConstArrayView<const ULootModifier*> Modifiers, FRandomStream& Stream, const float LevelMultiplier, const int32 Level)
	{
		TArray<FLootRolledModifier> Rolled;
		for (const ULootModifier* Modifier : Modifiers)
		{
			FLootRolledModifier& Entry = Rolled.Add_GetRef({Modifier, Modifier->Roll(Stream, LevelMultiplier)});
			Entry.Step.CharacterEffectLevel = Level;
		}
		Rolled.StableSort([](const FLootRolledModifier& A, const FLootRolledModifier& B) { return A.Step.Threshold < B.Step.Threshold; });
		return Rolled;
	}

	FPowerEffects_ItemFragment MakeEffects(TConstArrayView<FLootRolledModifier> Rolled)
	{
		FPowerEffects_ItemFragment Effects;
		for (const FLootRolledModifier& Entry : Rolled)
		{
			Effects.Effects.Add(Entry.Step);
		}
		return Effects;
	}

	template<typename T>
	void AddFragment(FInventoryItemManifest& Manifest, const T& Fragment)
	{
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<T>(Fragment));
	}

	FLootOrigin_ItemFragment MakeOrigin(const UItemDefinition& Template, const FLootGenerationParams& Params, TConstArrayView<const ULootModifier*> Modifiers)
	{
		FLootOrigin_ItemFragment Origin;
		Origin.Template = &Template;
		Origin.Level = DifficultyLevel::Clamp(Params.Level);
		Origin.Seed = Params.Seed;
		Origin.Rarity = Params.Rarity;
		Origin.Modifiers = Modifiers;
		return Origin;
	}

	/** Item of the old power grid. */
	FInventoryItemManifest GenerateFromTemplate(const ULootItemTemplate& Template, const FLootGenerationParams& Params);
}

FInventoryItemManifest LootGenerator::Generate(const UItemDefinition& Template, const FLootGenerationParams& Params)
{
	using namespace LootGeneratorPrivate;
	if (const ULootItemTemplate* PowerGridTemplate = Cast<ULootItemTemplate>(&Template))
	{
		return GenerateFromTemplate(*PowerGridTemplate, Params);
	}
	FRandomStream Stream(Params.Seed);
	FInventoryItemManifest Manifest = Template.Manifest;
	const float LevelMultiplier = GetDefault<ULootSettings>()->GetLevelMultiplier(DifficultyLevel::Clamp(Params.Level));
	LootVarietyRoll::Apply(Manifest, Stream, LevelMultiplier);
	TArray<const ULootModifier*> Modifiers;
	if (const FLootVariety_ItemFragment* Variety = Template.Manifest.GetFragmentOfType<FLootVariety_ItemFragment>())
	{
		Modifiers = LootModifierPicker::Pick(Variety->Modifiers, Params.Rarity, Stream);
		LootItemModifiers::Apply(Manifest, Modifiers, Stream, LevelMultiplier);
	}
	AddFragment(Manifest, MakeOrigin(Template, Params, Modifiers));
	return Manifest;
}

FInventoryItemManifest LootGeneratorPrivate::GenerateFromTemplate(const ULootItemTemplate& Template, const FLootGenerationParams& Params)
{
	FRandomStream Stream(Params.Seed);
	const int32 Level = DifficultyLevel::Clamp(Params.Level);
	const float LevelMultiplier = GetDefault<ULootSettings>()->GetLevelMultiplier(Level);

	FPowerGrid_ItemFragment PowerGrid = MakePowerGrid(Template, Stream, LevelMultiplier);
	const TArray<const ULootModifier*> Modifiers = LootModifierPicker::Pick(Template.ModifierPool, Params.Rarity, Stream);
	const TArray<FLootRolledModifier> Rolled = RollModifiers(Modifiers, Stream, LevelMultiplier, Level);
	PowerGrid.Receiver.Curse = RollCurse(Template, PowerGrid.Receiver.Type, Stream);

	FInventoryItemManifest Manifest;
	Manifest.Fragments = Template.FixedFragments;
	AddFragment(Manifest, LootItemText::MakeInfo(Template, PowerGrid, Rolled, Level, Params.Rarity));
	AddFragment(Manifest, PowerGrid);
	if (!Rolled.IsEmpty())
	{
		AddFragment(Manifest, MakeEffects(Rolled));
	}
	AddFragment(Manifest, MakeOrigin(Template, Params, Modifiers));
	return Manifest;
}
