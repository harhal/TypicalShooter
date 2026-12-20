#include "Run/RunBiomeCatalogue.h"

#include "Run/RunDefinition.h"

namespace RunBiomeCataloguePrivate
{
	using namespace RunBiomeCatalogue;

	/** The run's levels: loot / enemy level and the tiers whose biomes they have (RunBiomes R2). */
	struct FLevelTiers
	{
		int32 Level;
		TArray<int32> Tiers;
	};

	const TArray<FLevelTiers>& GetLevelTiers()
	{
		static const TArray<FLevelTiers> Levels = {{1, {1}}, {10, {2}}, {20, {2}}, {30, {2, 3}}, {40, {3}}, {50, {3}}};
		return Levels;
	}

	/** The tier's one style of Kind (shop, reward room, lift). */
	const FStyle* FindTierStyle(const EStyleKind Kind, const int32 Tier)
	{
		return GetStyles().FindByPredicate([Kind, Tier](const FStyle& Style) { return Style.Kind == Kind && Style.Tier == Tier; });
	}

	/** The biome's signature arenas (weight SignatureWeight), then the tier's shared arenas of Kind (weight 1). */
	TArray<TPair<const FStyle*, float>> GetArenas(const FBiome& Biome, const EStyleKind Kind, const TArray<FString>& Signature)
	{
		TArray<TPair<const FStyle*, float>> Result;
		for (const FString& Name : Signature)
		{
			if (!Name.IsEmpty())
			{
				Result.Add({FindStyle(Kind, Name), SignatureWeight});
			}
		}
		for (const FStyle& Style : GetStyles())
		{
			if (Style.Kind == Kind && Style.Tier == Biome.Tier && !Style.bSignature)
			{
				Result.Add({&Style, 1.f});
			}
		}
		return Result;
	}
}

const RunBiomeCatalogue::FStyle* RunBiomeCatalogue::FindStyle(const EStyleKind Kind, const FString& Name)
{
	return GetStyles().FindByPredicate([Kind, &Name](const FStyle& Style) { return Style.Kind == Kind && Style.Name == Name; });
}

RunBiomeCatalogue::FBiomeStyles RunBiomeCatalogue::GetBiomeStyles(const FBiome& Biome)
{
	using namespace RunBiomeCataloguePrivate;
	FBiomeStyles Styles;
	Styles.Corridor = FindStyle(EStyleKind::Corridor, Biome.Corridor);
	Styles.Elevator = FindTierStyle(EStyleKind::Elevator, Biome.Tier);
	Styles.Shop = FindTierStyle(EStyleKind::Shop, Biome.Tier);
	Styles.RewardRoom = FindTierStyle(EStyleKind::RewardRoom, Biome.Tier);
	Styles.BigArenas = GetArenas(Biome, EStyleKind::BigArena, Biome.BigArenas);
	Styles.SmallArenas = GetArenas(Biome, EStyleKind::SmallArena, {Biome.SmallArena});
	return Styles;
}

TArray<FRunLevel> RunBiomeCatalogue::MakeLevels(TFunctionRef<const ULevelBiome*(const FBiome&)> GetBiome, const ULevelLayoutProfile* Profile)
{
	using namespace RunBiomeCataloguePrivate;
	TArray<FRunLevel> Levels;
	for (const FLevelTiers& Tiers : GetLevelTiers())
	{
		FRunLevel& Level = Levels.AddDefaulted_GetRef();
		Level.Level = Tiers.Level;
		Level.LayoutProfile = Profile;
		for (const FBiome& Biome : GetBiomes())
		{
			if (Tiers.Tiers.Contains(Biome.Tier))
			{
				Level.Biomes.Add({GetBiome(Biome), 1.f});
			}
		}
	}
	return Levels;
}
