// The run's biomes and room styles (RunBiomes R1, R2): 12 biomes in three tiers (street / corporation / depth), each
// with its own corridor and signature arenas, the tier's shared arenas, shop, reward room and lift. Pure data: the
// content commandlet makes the assets from it, the run's level pools come from the tiers.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomHeight.h"

class ULevelBiome;
class ULevelLayoutProfile;
struct FRunLevel;

namespace RunBiomeCatalogue
{
	constexpr int32 TierCount = 3;
	/** The finale's own "tier": its arena and lift belong to it alone (RunBiomes R10). */
	constexpr int32 FinaleTier = TierCount + 1;
	/** Weight of a biome's signature big arenas among its big arenas (shared ones: 1). */
	constexpr float SignatureWeight = 2.f;

	enum class EStyleKind : uint8
	{
		Corridor,
		BigArena,
		SmallArena,
		Shop,
		RewardRoom,
		Elevator,
	};

	/** The shared encounter an arena style fights with. */
	enum class EFight : uint8
	{
		None,
		Security,
		Ritual,
		Hellfire,
	};

	struct FStyle
	{
		/** Asset name part: DA_<Kind>Style_<Name>. */
		FString Name;
		EStyleKind Kind = EStyleKind::Corridor;
		int32 Tier = 1;
		/** Signature style of one biome (else shared by the tier). */
		bool bSignature = false;
		EFight Fight = EFight::None;
		/** Big arenas only. */
		ELevelRoomHeight Height = ELevelRoomHeight::OneLayer;
	};

	struct FBiome
	{
		/** Asset name part: DA_Biome_<Name>. */
		FString Name;
		FString DisplayName;
		int32 Tier = 1;
		FLinearColor BaseColor;
		FLinearColor AccentColor;
		FLinearColor LightTint;
		/** A pixel icon (ItemIcons) until biome icons are drawn. */
		FString Icon;
		/** Its corridor, signature big arenas and signature small arena (style names). */
		FString Corridor;
		TArray<FString> BigArenas;
		FString SmallArena;
	};

	/** A biome's styles: its own and the tier's shared ones; arenas with their weights (the finale: arena and lift only). */
	struct FBiomeStyles
	{
		const FStyle* Corridor = nullptr;
		const FStyle* Elevator = nullptr;
		const FStyle* Shop = nullptr;
		const FStyle* RewardRoom = nullptr;
		TArray<TPair<const FStyle*, float>> BigArenas;
		TArray<TPair<const FStyle*, float>> SmallArenas;
	};

	/** The biomes of the run's levels, tiers 1-3. */
	TYPICALSHOOTER_API const TArray<FBiome>& GetBiomes();
	/** The finale after the last level: a big arena and a lift (RunBiomes R10). */
	TYPICALSHOOTER_API const FBiome& GetFinale();
	TYPICALSHOOTER_API const TArray<FStyle>& GetStyles();

	/** The style of Kind named Name; nullptr if there is none. */
	TYPICALSHOOTER_API const FStyle* FindStyle(EStyleKind Kind, const FString& Name);

	TYPICALSHOOTER_API FBiomeStyles GetBiomeStyles(const FBiome& Biome);

	/** The run's six levels: level 1 the street, 2-3 the corporation, 4 both, 5-6 the depth; biomes by GetBiome, weight 1. */
	TYPICALSHOOTER_API TArray<FRunLevel> MakeLevels(TFunctionRef<const ULevelBiome*(const FBiome&)> GetBiome, const ULevelLayoutProfile* Profile);
}
