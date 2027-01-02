// The numbers the level tests are built on: a level's shape, puzzles, styles and encounters as plain test data, not the
// game's (those are in the assets and may change by hand).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Tests/LevelTileTestCells.h"
#include "Engine/World.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace LevelParamsTest
{
	inline FArenaPuzzleChances PuzzleChances(const float Wave)
	{
		using K = EArenaPuzzleKind;
		FArenaPuzzleChances Chances;
		Chances.Kinds = {
			{ K::PressButton, 3.f }, { K::DestroyObject, 3.f }, { K::HitTarget, 3.f }, { K::PressAllButtons, 2.f },
			{ K::DestroyAllObjects, 1.5f }, { K::HitAllTargetsTimed, 1.5f }, { K::PressAllButtonsTimed, 1.f },
			{ K::PowerMechanisms, 1.5f },
		};
		Chances.WaveChance = Wave;
		return Chances;
	}

	inline FArenaPuzzleRollParams Puzzles()
	{
		FArenaPuzzleRollParams Params;
		Params.UpgradedReward = PuzzleChances(0.3f);
		Params.RewardRoom = PuzzleChances(0.3f);
		Params.MinTriggers = 2;
		Params.MaxTriggers = 4;
		Params.MaxMechanisms = 3;
		Params.TimePerTrigger = 6.f;
		return Params;
	}

	inline FArenaPuzzleEfforts Efforts()
	{
		FArenaPuzzleEfforts Efforts;
		Efforts.Boss = 2;
		return Efforts;
	}

	inline FLevelCoverParams Cover()
	{
		FLevelCoverParams Cover;
		Cover.PerCell = 0.35f;
		Cover.MinPerCell = 0.25f;
		Cover.HalfWeight = 2.f;
		Cover.ChainWeight = 4.f;
		Cover.FacingMiddleWeight = Cover.EntranceWeight = 2.f;
		return Cover;
	}

	inline FLevelPowerParams Power()
	{
		FLevelPowerParams Power;
		Power.MainRouteShare = 0.25f;
		Power.BranchShare = 0.85f;
		Power.BypassMechanismShare = 0.7f;
		Power.RewardMechanismShare = Power.UnpoweredShare = 0.3f;
		Power.EmptyShare = 0.6f;
		return Power;
	}

	/** The boss arena: a floor of 19 cells. */
	inline FLevelArenaCoreOption BossArenaCore()
	{
		FLevelArenaCoreOption Core;
		Core.Entry = 0;
		Core.Weight = 1.f;
		Core.Cells = LevelTileTestCells::MakeFloor();
		return Core;
	}

	/** Two zones of arenas, a few of everything. */
	inline FLevelRoomsParams Rooms()
	{
		FLevelRoomsParams Rooms;
		Rooms.Radius = 5;
		Rooms.Overflow = 2;
		Rooms.LayerCount = 3;
		Rooms.ArenaCount = Rooms.SmallArenaCount = 2;
		Rooms.ZoneBlocks = {4, 6};
		Rooms.CorridorLength = {2, 6};
		Rooms.BigArenaSize = {7, 12};
		Rooms.BossArenaCores = {BossArenaCore()};
		Rooms.SmallArenaSize = {3, 6};
		Rooms.StairsChance = Rooms.LoopChance = Rooms.BrokenDoorShare = 0.3f;
		Rooms.UnlockedShare = Rooms.SideRewardRoomShare = 0.5f;
		Rooms.BigArenaBonuses = FLevelArenaBonusChances(0.3f);
		Rooms.SmallArenaBonuses = FLevelArenaBonusChances(0.4f);
		Rooms.BonusElevatorCount = {1, 2};
		Rooms.RewardRoomCount = {2, 3};
		Rooms.CorridorStraightChance = 0.6f;
		Rooms.TwoLayer.TerraceShare = 0.5f;
		Rooms.TwoLayer.MinFloorCells = 4;
		Rooms.GrateShare = 0.25f;
		Rooms.ShopSize = {1, 2};
		Rooms.Cover = Cover();
		Rooms.Cores.BigArena = Rooms.Cores.SmallArena = 0.8f;
		Rooms.Structures.Arena = 0.5f;
		Rooms.Structures.Corridor = 0.25f;
		Rooms.PuzzleEfforts = Efforts();
		Rooms.Power = Power();
		Rooms.Puzzles = Puzzles();
		return Rooms;
	}

	/** A builder of levels of Rooms(), still to be finished (FinishSpawning). */
	inline ALevelRoomsBuilder* SpawnBuilder(UWorld& World)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Rooms = Rooms();
		return Builder;
	}

	/** The team has the key card, whether its boss came or not: the exits lead on (BossArena R12). */
	inline void TakeKeyCard(const ALevelRoomsBuilder& Builder)
	{
		if (ALevelKeyCard* Card = Builder.GetKeyCard())
		{
			Card->Take();
			return;
		}
		for (const ALevelExit* Exit : Builder.GetExits())
		{
			Exit->GetStates()->SetNeedsPower(false);
		}
	}

	inline ULevelLayoutProfile* MakeProfile()
	{
		ULevelLayoutProfile* Profile = NewObject<ULevelLayoutProfile>();
		Profile->Rooms = Rooms();
		return Profile;
	}

	inline void SetUp(ULevelRoomStyle&) {}
	inline void SetUp(ULevelCorridorStyle& Style) { Style.StraightChance = 0.6f; }

	inline void SetUp(ULevelArenaStyle& Style)
	{
		Style.SmallArenaSpawnTiles = 2;
		Style.BigArenaSpawnTiles = 4;
	}

	inline void SetUp(ULevelShopStyle& Style)
	{
		Style.BatteryOffers = 2;
		Style.ItemPrice = FShopPriceRange(4, 7, 3);
		Style.BatteryPrice = FShopPriceRange(1, 2, 1);
		Style.SoulPrice = FShopPriceRange(2, 4, 2);
	}

	template <typename T>
	T* MakeStyle(UObject* Outer = GetTransientPackage())
	{
		T* Style = NewObject<T>(Outer);
		SetUp(*Style);
		return Style;
	}

	/** No enemies yet: 2-3 waves, budget 3 at level 1 to 12 at level 100. */
	inline ULevelEncounter* MakeEncounter(UObject* Outer = GetTransientPackage())
	{
		ULevelEncounter* Encounter = NewObject<ULevelEncounter>(Outer);
		Encounter->MinWaves = 2;
		Encounter->MaxWaves = 3;
		Encounter->MaxEnemiesPerWave = 12;
		FRichCurve* Budget = Encounter->WaveBudget.GetRichCurve();
		Budget->SetKeyInterpMode(Budget->AddKey(1.f, 3.f), RCIM_Linear);
		Budget->SetKeyInterpMode(Budget->AddKey(100.f, 12.f), RCIM_Linear);
		return Encounter;
	}
}

#endif
