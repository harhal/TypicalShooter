#include "LevelGen/Tiles/LevelSlotObject.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Misc/DataValidation.h"
#include "PreviewScene.h"
#include "Recycling/RecyclingStation.h"

static_assert(static_cast<int32>(ELevelSlotKind::Target) == static_cast<int32>(EArenaTriggerKind::Target)
	&& static_cast<int32>(ELevelSlotKind::Destructible) == static_cast<int32>(EArenaTriggerKind::Destructible)
	&& static_cast<int32>(ELevelSlotKind::Button) == static_cast<int32>(EArenaTriggerKind::Button)
	&& static_cast<int32>(ELevelSlotKind::Mechanism) == static_cast<int32>(EArenaTriggerKind::Mechanism), "The slot kinds of triggers are the trigger kinds");

FString LevelSlotObjects::GetKindName(const ELevelSlotKind Kind)
{
	return StaticEnum<ELevelSlotKind>()->GetNameStringByValue(static_cast<int64>(Kind));
}

ELevelSlotKind LevelSlotObjects::FromTrigger(const EArenaTriggerKind Kind)
{
	return static_cast<ELevelSlotKind>(Kind);
}

UClass* LevelSlotObjects::GetPrefabClass(const ELevelSlotKind Kind)
{
	switch (Kind)
	{
	case ELevelSlotKind::Target: return AArenaTargetTrigger::StaticClass();
	case ELevelSlotKind::Destructible: return AArenaDestructibleTrigger::StaticClass();
	case ELevelSlotKind::Button: return AArenaButtonTrigger::StaticClass();
	case ELevelSlotKind::ShopOffer: return ALevelShopOffer::StaticClass();
	case ELevelSlotKind::Station: return ARecyclingStation::StaticClass();
	default: return ALevelMechanism::StaticClass();
	}
}

bool LevelSlotObjects::HasObject(const ULevelTileSet& Set, const ELevelSlotKind Kind, const int32 States)
{
	return Pick(Set, Kind, 0, States) != nullptr;
}

const ULevelSlotObject* LevelSlotObjects::Pick(const ULevelTileSet& Set, const ELevelSlotKind Kind, const int32 Seed, const int32 States)
{
	return PickFitting(Set, Seed, [Kind, States](const ULevelSlotObject& Object) { return Object.Kind == Kind && TileStateNeeds::IsMetBy(States, Object.Prefab); });
}

const ULevelSlotObject* LevelSlotObjects::PickFitting(const ULevelTileSet& Set, const int32 Seed, const TFunctionRef<bool(const ULevelSlotObject&)> Fits)
{
	const TArray<FLevelSlotObjectEntry> Candidates = Set.SlotObjects.FilterByPredicate([&Fits](const FLevelSlotObjectEntry& Entry)
	{
		return Entry.Object && Entry.Weight > 0.f && Fits(*Entry.Object);
	});
	float Total = 0.f;
	for (const FLevelSlotObjectEntry& Candidate : Candidates)
	{
		Total += Candidate.Weight;
	}
	// Mixed so that neighbouring seeds do not roll neighbouring numbers.
	float Roll = FRandomStream(static_cast<int32>(FCrc::MemCrc32(&Seed, sizeof(Seed)))).FRand() * Total;
	for (const FLevelSlotObjectEntry& Candidate : Candidates)
	{
		Roll -= Candidate.Weight;
		if (Roll < 0.f)
		{
			return Candidate.Object;
		}
	}
	return Candidates.IsEmpty() ? nullptr : Candidates.Last().Object.Get();
}

TArray<FLevelTileIssue> LevelSlotObjects::CheckInWorld(UWorld& World, const ULevelSlotObject& Object, const FLevelRoomGeometry& Geometry)
{
	UClass* Prefab = Object.Prefab.LoadSynchronous();
	if (!Prefab)
	{
		return {{ELevelTileIssueSeverity::Error, Object.Prefab.IsNull() ? PROBLEM_TEXT(TEXT("No prefab."))
			: PROBLEM_TEXT(TEXT("Prefab %s does not load."), *Object.Prefab.ToString())}};
	}
	const UClass* Required = GetPrefabClass(Object.Kind);
	if (!Prefab->IsChildOf(Required))
	{
		return {{ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The prefab must be an A%s (slot kind %s): this one is not used."),
			*Required->GetName(), *GetKindName(Object.Kind))}};
	}
	const FLevelTileMeasure Measure = LevelTileMeasure::Measure(World, *Prefab);
	if (!Measure.Bounds.IsValid)
	{
		return {{ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The prefab has no visible geometry."))}};
	}
	// Round its slot; a mechanism, an offer or a station stands on it, up to a layer high.
	const double Half = Geometry.TileSize * ULevelGenSettings::Get().SlotSpaceShare / 2.0;
	const bool bStands = Object.Kind == ELevelSlotKind::Mechanism || Object.Kind == ELevelSlotKind::ShopOffer || Object.Kind == ELevelSlotKind::Station;
	const FBox Space = bStands ? FBox(FVector(-Half, -Half, -Half), FVector(Half, Half, Geometry.LayerHeight))
		: FBox(FVector(-Half), FVector(Half));
	if (!Space.IsInside(Measure.Bounds))
	{
		return {{ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Geometry %s - %s is out of the slot's space %s - %s."),
			*Measure.Bounds.Min.ToCompactString(), *Measure.Bounds.Max.ToCompactString(), *Space.Min.ToCompactString(), *Space.Max.ToCompactString())}};
	}
	return {};
}

#if WITH_EDITOR
EDataValidationResult ULevelSlotObject::IsDataValid(FDataValidationContext& Context) const
{
	FPreviewScene Scene;
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(
		LevelSlotObjects::CheckInWorld(*Scene.GetWorld(), *this, FLevelRoomGeometry::FromSettings()), Context));
}
#endif
