// A door is one tile with its frame (TileActor R15-R18): the wall around the opening is the door's Frame part, only it wears
// the theme, shots at it do not break a destructible wall, clients far away keep it, puzzles leave the door's slots alone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelDoorTestActors.h"
#include "LevelDoorTestContent.h"
#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

namespace LevelRoomsDoorFrameTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	const USceneComponent* GetFrame(const AActor& Door)
	{
		return Cast<USceneComponent>(const_cast<AActor&>(Door).GetDefaultSubobjectByName(TEXT("Frame")));
	}

	/** Meshes of the door inside its frame or beside it. */
	TArray<UStaticMeshComponent*> GetMeshes(const AActor& Door, const bool bOfFrame)
	{
		const USceneComponent* Frame = GetFrame(Door);
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Door);
		return TArray<UStaticMeshComponent*>(Meshes).FilterByPredicate([Frame, bOfFrame](const UStaticMeshComponent* Mesh)
		{
			return (Frame && Mesh->IsAttachedTo(Frame)) == bOfFrame;
		});
	}

	bool Wears(const UStaticMeshComponent& Mesh, const UMaterialInterface* Material)
	{
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(0));
		return Instance && Instance->Parent == Material;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorFrameLookTest, "TypicalShooter.LevelRooms.DoorFrame.Look", LevelRoomsDoorFrameTest::Flags)
bool FLevelRoomsDoorFrameLookTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorFrameTest;
	ShootingTest::FWorldFixture Fixture(true);
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* ArenaDoor = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = Master;
	Theme->Colors.bBaseColor = true;
	Theme->Colors.BaseColor = FLinearColor::Red;
	Biome->Theme = Theme;
	FLevelMaterialOverride& Override = LevelBiomeTest::GetArenaStyle(*Biome).MaterialOverrides.AddDefaulted_GetRef();
	Override.Role = ELevelTileRole::Door;
	Override.Material = ArenaDoor;
	LevelBiomeTest::GetBossArenaStyle(*Biome).MaterialOverrides = LevelBiomeTest::GetArenaStyle(*Biome).MaterialOverrides;
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = Biome;
	Builder->Seed = 7;
	Builder->bGenerateOnBeginPlay = true;
	Builder->FinishSpawning(FTransform::Identity);

	const FLevelRoomLayout& Layout = Builder->GetLayout();
	int32 OfArenas = 0, Others = 0;
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const ALevelDoor* Door = Builder->GetDoors()[Index];
		if (!Door)
		{
			continue;
		}
		const bool bArena = Layout.Blocks[Layout.Doors[Index].BlockA].IsArena() || Layout.Blocks[Layout.Doors[Index].BlockB].IsArena();
		(bArena ? OfArenas : Others) += 1;
		const TArray<UStaticMeshComponent*> Frame = GetMeshes(*Door, true);
		TestTrue(TEXT("The door has its frame"), !Frame.IsEmpty());
		for (const UStaticMeshComponent* Mesh : Frame)
		{
			TestTrue(TEXT("The frame wears the arena's material, else the theme's"), Wears(*Mesh, bArena ? ArenaDoor : Master));
		}
		for (const UStaticMeshComponent* Mesh : GetMeshes(*Door, false))
		{
			TestFalse(TEXT("The leaf, the bars and the lamps keep theirs"), Wears(*Mesh, Master) || Wears(*Mesh, ArenaDoor));
		}
		TestTrue(TEXT("A far client keeps the door: without it the wall has a hole"), Door->bAlwaysRelevant != 0);
	}
	TestTrue(TEXT("Doors of arenas and others checked"), OfArenas > 0 && Others > 0);
	TestFalse(TEXT("The static pieces have no doors: they would stand twice"), Builder->GetPieces().ContainsByPredicate(
		[](const AActor* Actor) { return Actor && Actor->IsA<ALevelDoor>(); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorFrameShotTest, "TypicalShooter.LevelRooms.DoorFrame.Shot", LevelRoomsDoorFrameTest::Flags)
bool FLevelRoomsDoorFrameShotTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorFrameTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelDoor* Wall = LevelDoorTest::Spawn(*Fixture.World, ELevelDoorState::RewardRoomWall);
	Wall->MakeDestructible();
	USimpleDamageReceiverComponent* Receiver = Wall->FindComponentByClass<USimpleDamageReceiverComponent>();
	const TArray<UStaticMeshComponent*> Frame = GetMeshes(*Wall, true);
	const TArray<UStaticMeshComponent*> Leaf = GetMeshes(*Wall, false);
	if (!TestNotNull(TEXT("It takes damage"), Receiver) || !TestTrue(TEXT("It has a frame and a leaf"), !Frame.IsEmpty() && !Leaf.IsEmpty()))
	{
		return false;
	}
	FShotDamage Damage;
	Damage.Amounts.Add(FGameplayTag(), 1.f);
	const float Full = Receiver->GetDurability();
	Receiver->ReceiveShotDamage(Damage, FHitResult(Wall, Frame[0], FVector::ZeroVector, FVector::ForwardVector));
	TestEqual(TEXT("The frame is a wall: shots at it do nothing"), Receiver->GetDurability(), Full);
	Receiver->ReceiveShotDamage(Damage, FHitResult(Wall, Leaf[0], FVector::ZeroVector, FVector::ForwardVector));
	TestTrue(TEXT("Shots at the leaf wear it down"), Receiver->GetDurability() < Full);
	const float Left = Receiver->GetDurability();
	Receiver->ReceiveShotDamage(Damage, FHitResult(Wall, nullptr, FVector::ZeroVector, FVector::ForwardVector));
	TestTrue(TEXT("So does an explosion (no component)"), Receiver->GetDurability() < Left);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorFrameSlotsTest, "TypicalShooter.LevelRooms.DoorFrame.Slots", LevelRoomsDoorFrameTest::Flags)
bool FLevelRoomsDoorFrameSlotsTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	// No other tile has slots: whatever trigger stands somewhere took a door's.
	ULevelBiome* Biome = LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::Door, ALevelDoorTestSlotted::StaticClass()}}));
	int32 Triggers = 0;
	for (const int32 Seed : {1, 2, 3, 7, 11})
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms.Puzzles.UpgradedReward.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(Seed);
		for (const AArenaPuzzle* Puzzle : Builder->GetPuzzles())
		{
			Triggers += Puzzle ? Puzzle->Triggers.Num() : 0;
		}
		Builder->Destroy();
	}
	TestEqual(TEXT("No puzzle trigger stands in a door's slot"), Triggers, 0);
	return true;
}

#endif
