// The catalogue's data (RunBiomes, "Стили комнат", agreed 2026-12-20): biomes and room styles by tier. Fights and
// heights are first guesses, tuned in the style assets.

#include "Run/RunBiomeCatalogue.h"

namespace RunBiomeCatalogueData
{
	using namespace RunBiomeCatalogue;
	using H = ELevelRoomHeight;
	using F = EFight;
	using C = FLinearColor;

	FStyle Style(const TCHAR* Name, const EStyleKind Kind, const int32 Tier, const bool bSignature, const EFight Fight = EFight::None,
		const ELevelRoomHeight Height = ELevelRoomHeight::OneLayer)
	{
		FStyle Result;
		Result.Name = Name;
		Result.Kind = Kind;
		Result.Tier = Tier;
		Result.bSignature = bSignature;
		Result.Fight = Fight;
		Result.Height = Height;
		return Result;
	}

	FStyle Big(const TCHAR* Name, const int32 Tier, const bool bSignature, const EFight Fight, const ELevelRoomHeight Height)
	{
		return Style(Name, EStyleKind::BigArena, Tier, bSignature, Fight, Height);
	}

	FStyle Small(const TCHAR* Name, const int32 Tier, const bool bSignature, const EFight Fight)
	{
		return Style(Name, EStyleKind::SmallArena, Tier, bSignature, Fight);
	}

	/** A tier's shop, reward room and lift. */
	void AddTierRooms(TArray<FStyle>& Styles, const int32 Tier, const TCHAR* Shop, const TCHAR* RewardRoom, const TCHAR* Lift)
	{
		Styles.Add(Style(Shop, EStyleKind::Shop, Tier, false));
		Styles.Add(Style(RewardRoom, EStyleKind::RewardRoom, Tier, false));
		Styles.Add(Style(Lift, EStyleKind::Elevator, Tier, false));
	}

	/** A biome with its corridor of the same name, two signature big arenas and one signature small arena. */
	FBiome Biome(const TCHAR* Name, const TCHAR* DisplayName, const int32 Tier, const TCHAR* Icon, const FLinearColor& Base,
		const FLinearColor& Accent, const FLinearColor& Light, const TArray<FString>& BigArenas, const TCHAR* SmallArena)
	{
		FBiome Result;
		Result.Name = Name;
		Result.DisplayName = DisplayName;
		Result.Tier = Tier;
		Result.Icon = Icon;
		Result.BaseColor = Base;
		Result.AccentColor = Accent;
		Result.LightTint = Light;
		Result.Corridor = Name;
		Result.BigArenas = BigArenas;
		Result.SmallArena = SmallArena;
		return Result;
	}

	/** Every biome's corridor (named after it). */
	void AddCorridors(TArray<FStyle>& Styles)
	{
		for (const FBiome& Biome : GetBiomes())
		{
			Styles.Add(Style(*Biome.Corridor, EStyleKind::Corridor, Biome.Tier, true));
		}
	}

	void AddStreet(TArray<FStyle>& Styles)
	{
		Styles.Append({Big(TEXT("Market"), 1, true, F::Security, H::OneLayer), Big(TEXT("Junkyard"), 1, true, F::Hellfire, H::TwoLayer),
			Big(TEXT("Skyport"), 1, true, F::Security, H::Tall), Big(TEXT("AbandonedLot"), 1, true, F::Ritual, H::OneLayer),
			Big(TEXT("ContainerDepot"), 1, true, F::Security, H::TwoLayer), Big(TEXT("Deck"), 1, true, F::Hellfire, H::OneLayer),
			Big(TEXT("Scaffolding"), 1, true, F::Security, H::Tall), Big(TEXT("SupplyYard"), 1, true, F::Hellfire, H::OneLayer),
			Small(TEXT("Ruins"), 1, true, F::Ritual), Small(TEXT("CarWash"), 1, true, F::Hellfire),
			Small(TEXT("VipBoat"), 1, true, F::Ritual), Small(TEXT("SiteContainer"), 1, true, F::Security),
			Big(TEXT("Overpass"), 1, false, F::Hellfire, H::Tall), Big(TEXT("Rooftop"), 1, false, F::Security, H::OneLayer),
			Small(TEXT("Backyard"), 1, false, F::Hellfire), Small(TEXT("Sewers"), 1, false, F::Ritual)});
		AddTierRooms(Styles, 1, TEXT("Pawnshop"), TEXT("Stash"), TEXT("StreetLift"));
	}

	void AddCorporation(TArray<FStyle>& Styles)
	{
		Styles.Append({Big(TEXT("CallCenter"), 2, true, F::Security, H::TwoLayer), Big(TEXT("Cubicles"), 2, true, F::Security, H::OneLayer),
			Big(TEXT("AssemblyLine"), 2, true, F::Hellfire, H::TwoLayer), Big(TEXT("Smelter"), 2, true, F::Hellfire, H::Tall),
			Big(TEXT("DanceFloor"), 2, true, F::Ritual, H::TwoLayer), Big(TEXT("MainBar"), 2, true, F::Security, H::OneLayer),
			Big(TEXT("DepartmentStore"), 2, true, F::Security, H::TwoLayer), Big(TEXT("FoodCourt"), 2, true, F::Hellfire, H::Tall),
			Small(TEXT("HrOffice"), 2, true, F::Ritual), Small(TEXT("SortingRoom"), 2, true, F::Security),
			Small(TEXT("VipRoom"), 2, true, F::Ritual), Small(TEXT("Arcade"), 2, true, F::Hellfire),
			Big(TEXT("Lobby"), 2, false, F::Security, H::Tall), Big(TEXT("Stockroom"), 2, false, F::Hellfire, H::TwoLayer),
			Small(TEXT("BreakRoom"), 2, false, F::Security), Small(TEXT("Maintenance"), 2, false, F::Hellfire)});
		AddTierRooms(Styles, 2, TEXT("VendingRoom"), TEXT("ExecutiveSafe"), TEXT("CorporateLift"));
	}

	void AddDepth(TArray<FStyle>& Styles)
	{
		Styles.Append({Big(TEXT("LabHall"), 3, true, F::Security, H::OneLayer), Big(TEXT("OperatingTheater"), 3, true, F::Hellfire, H::TwoLayer),
			Big(TEXT("LaunchAltar"), 3, true, F::Ritual, H::Tall), Big(TEXT("SacrificeHall"), 3, true, F::Ritual, H::OneLayer),
			Big(TEXT("DashboardRoom"), 3, true, F::Security, H::TwoLayer), Big(TEXT("TradingFloor"), 3, true, F::Security, H::OneLayer),
			Big(TEXT("StudioStage"), 3, true, F::Ritual, H::TwoLayer), Big(TEXT("BillboardHall"), 3, true, F::Hellfire, H::Tall),
			Small(TEXT("Decontamination"), 3, true, F::Hellfire), Small(TEXT("Confessional"), 3, true, F::Ritual),
			Small(TEXT("ForecastOffice"), 3, true, F::Ritual), Small(TEXT("MakeupRoom"), 3, true, F::Security),
			Big(TEXT("RitualHall"), 3, false, F::Ritual, H::Tall), Big(TEXT("ServerHall"), 3, false, F::Security, H::OneLayer),
			Small(TEXT("SecurityGate"), 3, false, F::Security)});
		AddTierRooms(Styles, 3, TEXT("OfferingAltar"), TEXT("SoulBank"), TEXT("ServiceLift"));
	}

	/** The finale's arena (its fight: the final boss) and lift. */
	void AddFinale(TArray<FStyle>& Styles)
	{
		Styles.Add(Big(TEXT("Boardroom"), FinaleTier, true, F::Ritual, H::Tall));
		Styles.Add(Style(TEXT("ExecutiveLift"), EStyleKind::Elevator, FinaleTier, true));
	}
}

const TArray<RunBiomeCatalogue::FBiome>& RunBiomeCatalogue::GetBiomes()
{
	using namespace RunBiomeCatalogueData;
	static const TArray<FBiome> Biomes = {
		Biome(TEXT("Slums"), TEXT("Slums"), 1, TEXT("Scrap"), C(0.2f, 0.17f, 0.14f), C(0.9f, 0.55f, 0.2f), C(1.f, 0.85f, 0.7f),
			{TEXT("Market"), TEXT("Junkyard")}, TEXT("Ruins")),
		Biome(TEXT("Parking"), TEXT("Parking"), 1, TEXT("Battery"), C(0.18f, 0.18f, 0.17f), C(0.75f, 0.6f, 0.15f), C(1.f, 0.75f, 0.4f),
			{TEXT("Skyport"), TEXT("AbandonedLot")}, TEXT("CarWash")),
		Biome(TEXT("Docks"), TEXT("Docks"), 1, TEXT("Ammo"), C(0.13f, 0.16f, 0.19f), C(0.7f, 0.3f, 0.12f), C(0.75f, 0.85f, 0.95f),
			{TEXT("ContainerDepot"), TEXT("Deck")}, TEXT("VipBoat")),
		Biome(TEXT("ConstructionSite"), TEXT("Construction Site"), 1, TEXT("Armor"), C(0.24f, 0.23f, 0.21f), C(1.f, 0.45f, 0.05f),
			C(1.f, 0.97f, 0.9f), {TEXT("Scaffolding"), TEXT("SupplyYard")}, TEXT("SiteContainer")),
		Biome(TEXT("OpenSpace"), TEXT("Open Space"), 2, TEXT("Core"), C(0.16f, 0.18f, 0.22f), C(0.f, 0.75f, 0.9f), C(0.85f, 0.92f, 1.f),
			{TEXT("CallCenter"), TEXT("Cubicles")}, TEXT("HrOffice")),
		Biome(TEXT("Foundry"), TEXT("Foundry"), 2, TEXT("Sulfur"), C(0.22f, 0.1f, 0.07f), C(1.f, 0.4f, 0.05f), C(1.f, 0.75f, 0.55f),
			{TEXT("AssemblyLine"), TEXT("Smelter")}, TEXT("SortingRoom")),
		Biome(TEXT("NightClub"), TEXT("Night Club"), 2, TEXT("Gossip"), C(0.08f, 0.05f, 0.12f), C(0.9f, 0.1f, 0.7f), C(0.8f, 0.5f, 1.f),
			{TEXT("DanceFloor"), TEXT("MainBar")}, TEXT("VipRoom")),
		Biome(TEXT("ShoppingMall"), TEXT("Shopping Mall"), 2, TEXT("Medkit"), C(0.3f, 0.26f, 0.2f), C(0.1f, 0.7f, 0.65f), C(1.f, 0.98f, 0.95f),
			{TEXT("DepartmentStore"), TEXT("FoodCourt")}, TEXT("Arcade")),
		Biome(TEXT("ContainmentLabs"), TEXT("Containment Labs"), 3, TEXT("Grenade"), C(0.32f, 0.34f, 0.34f), C(0.45f, 1.f, 0.1f),
			C(0.85f, 1.f, 0.95f), {TEXT("LabHall"), TEXT("OperatingTheater")}, TEXT("Decontamination")),
		Biome(TEXT("Church"), TEXT("Church"), 3, TEXT("Soul"), C(0.12f, 0.1f, 0.1f), C(0.7f, 0.05f, 0.08f), C(1.f, 0.8f, 0.55f),
			{TEXT("LaunchAltar"), TEXT("SacrificeHall")}, TEXT("Confessional")),
		Biome(TEXT("Analytics"), TEXT("Analytics"), 3, TEXT("Scope"), C(0.06f, 0.08f, 0.16f), C(0.2f, 0.45f, 1.f), C(0.6f, 0.75f, 1.f),
			{TEXT("DashboardRoom"), TEXT("TradingFloor")}, TEXT("ForecastOffice")),
		Biome(TEXT("PR"), TEXT("PR"), 3, TEXT("Amplifier"), C(0.34f, 0.3f, 0.32f), C(1.f, 0.2f, 0.5f), C(1.f, 0.95f, 0.98f),
			{TEXT("StudioStage"), TEXT("BillboardHall")}, TEXT("MakeupRoom")),
	};
	return Biomes;
}

const RunBiomeCatalogue::FBiome& RunBiomeCatalogue::GetFinale()
{
	using namespace RunBiomeCatalogueData;
	static const FBiome Finale = []
	{
		FBiome Result = Biome(TEXT("Boardroom"), TEXT("Boardroom"), FinaleTier, TEXT("Soul"), C(0.05f, 0.05f, 0.06f), C(1.f, 0.75f, 0.2f),
			C(1.f, 0.85f, 0.6f), {TEXT("Boardroom")}, TEXT(""));
		Result.Corridor.Reset(); // the lift opens into the hall
		return Result;
	}();
	return Finale;
}

const TArray<RunBiomeCatalogue::FStyle>& RunBiomeCatalogue::GetStyles()
{
	using namespace RunBiomeCatalogueData;
	static const TArray<FStyle> Styles = []
	{
		TArray<FStyle> Result;
		AddCorridors(Result);
		AddStreet(Result);
		AddCorporation(Result);
		AddDepth(Result);
		AddFinale(Result);
		return Result;
	}();
	return Styles;
}
