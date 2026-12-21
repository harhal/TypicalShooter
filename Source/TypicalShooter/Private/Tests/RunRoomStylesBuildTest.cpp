// Room styles in the built level (LevelGenerationRules A9, BiomeSettings R5, R7): every room's pieces come from its
// style's tile set — the arenas', the shop's, the reward rooms', the elevators' and the corridors' own.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Engine/DecalActor.h"
#include "Engine/Note.h"
#include "Engine/TargetPoint.h"
#include "Engine/TextRenderActor.h"
#include "GameFramework/Info.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesBuiltTest, "TypicalShooter.Run.RoomStyles.Built", RunBuildTest::Flags)
bool FRunRoomStylesBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace LevelBiomeTest;
	ShootingTest::FWorldFixture Fixture(true);
	// A floor prefab of its own per style.
	auto FloorSet = [](UClass* Floor) { return MakeSet({{ELevelTileRole::Floor, TSoftClassPtr<AActor>(Floor)}}); };
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome(FloorSet(ANote::StaticClass()));
	GetArenaStyle(*Biome).TileSet = FloorSet(ATargetPoint::StaticClass());
	GetShopStyle(*Biome).TileSet = FloorSet(ATextRenderActor::StaticClass());
	const_cast<ULevelRoomStyle*>(Biome->Rooms.RewardRoomStyle.Get())->TileSet = FloorSet(ADecalActor::StaticClass());
	GetElevatorStyle(*Biome).TileSet = FloorSet(AInfo::StaticClass());
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	TMap<ELevelRoomKind, UClass*> Expected = {{ELevelRoomKind::BigArena, ATargetPoint::StaticClass()},
		{ELevelRoomKind::SmallArena, ATargetPoint::StaticClass()}, {ELevelRoomKind::Shop, ATextRenderActor::StaticClass()},
		{ELevelRoomKind::RewardRoom, ADecalActor::StaticClass()}, {ELevelRoomKind::Entrance, AInfo::StaticClass()},
		{ELevelRoomKind::MainExit, AInfo::StaticClass()}, {ELevelRoomKind::BonusElevator, AInfo::StaticClass()}};
	// Floors stand on their cell's centre (the elevators' shafts are their own pieces: only their floor cells count).
	TMap<FVector, ELevelRoomKind> CellKinds;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		for (const FLevelCell& Cell : Block.Cells)
		{
			CellKinds.Add(Builder->GetGeometry().GetCellLocation(Cell), Block.Kind);
		}
	}
	TMap<ELevelRoomKind, int32> Floors;
	int32 Wrong = 0;
	for (const AActor* Actor : Builder->GetPieces())
	{
		const ELevelRoomKind* Kind = IsValid(Actor) ? CellKinds.Find(Actor->GetActorLocation()) : nullptr;
		const TArray<UClass*> FloorClasses = {ANote::StaticClass(), ATargetPoint::StaticClass(), ATextRenderActor::StaticClass(),
			ADecalActor::StaticClass(), AInfo::StaticClass()};
		if (!Kind || !FloorClasses.Contains(Actor->GetClass()))
		{
			continue;
		}
		UClass* const* Class = Expected.Find(*Kind);
		const bool bRight = Actor->GetClass() == (Class ? *Class : ANote::StaticClass());
		Wrong += bRight ? 0 : 1;
		if (!bRight)
		{
			AddError(FString::Printf(TEXT("A floor of a room of kind %d from %s"), int32(*Kind), *Actor->GetClass()->GetName()));
		}
		Floors.FindOrAdd(*Kind)++;
	}
	TestEqual(TEXT("Every floor from its room's style"), Wrong, 0);
	for (const ELevelRoomKind Kind : {ELevelRoomKind::BigArena, ELevelRoomKind::Shop, ELevelRoomKind::RewardRoom, ELevelRoomKind::Corridor})
	{
		TestTrue(FString::Printf(TEXT("Floors of kind %d built"), int32(Kind)), Floors.FindRef(Kind) > 0);
	}
	return true;
}

#endif
