// Built elevator shafts (LevelGenerationRules A2): walls over the whole height, a floor only at the bottom, one doorway;
// a cab at the door's layer of the entrance and the main exit, the player standing on the entrance's.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelExitTestContent.h"
#include "LevelBiomeTestFixture.h"
#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "StateIndicators/StateIndicatorComponent.h"

namespace LevelRoomsShaftsBuiltTest
{
	bool HasPiece(const TArray<FLevelRoomPiece>& Pieces, const ELevelRoomPieceKind Kind, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Pieces.ContainsByPredicate([&](const FLevelRoomPiece& Piece)
		{
			return Piece.Kind == Kind && ((Piece.Cell == Cell && Piece.Dir == Dir) || (Piece.Cell == Other && Piece.Dir == LevelCells::Opposite(Dir)));
		});
	}

	void CheckShaftPieces(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces, const int32 Block)
	{
		const int32 Seed = Layout.Seed;
		int32 Doorways = 0;
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			const bool bBottom = Cell.Layer == 0;
			const int32 Floors = Pieces.FilterByPredicate([&Cell](const FLevelRoomPiece& Piece)
			{
				return Piece.Cell == Cell && (Piece.Kind == ELevelRoomPieceKind::Floor || Piece.Kind == ELevelRoomPieceKind::Grate);
			}).Num();
			Test.TestEqual(FString::Printf(TEXT("Seed %d, %s: a floor only at the bottom"), Seed, *Cell.ToString()), Floors, bBottom ? 1 : 0);
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				const bool bDoorway = HasPiece(Pieces, ELevelRoomPieceKind::Doorway, Cell, Dir);
				Doorways += bDoorway ? 1 : 0;
				Test.TestTrue(FString::Printf(TEXT("Seed %d, %s: face %d closed"), Seed, *Cell.ToString(), Face),
					bDoorway || HasPiece(Pieces, ELevelRoomPieceKind::Wall, Cell, Dir));
			}
		}
		Test.TestEqual(FString::Printf(TEXT("Seed %d: one doorway"), Seed), Doorways, 1);
	}

	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
		return Biome;
	}

	ALevelRoomsBuilder* SpawnWithPlayer(UWorld& World, APawn*& OutPlayer)
	{
		APlayerController* Controller = World.SpawnActor<APlayerController>();
		OutPlayer = World.SpawnActor<ADefaultPawn>(FVector(0.f, 0.f, 5000.f), FRotator::ZeroRotator);
		Controller->Possess(OutPlayer);
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = MakeBiome();
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** The part of the cab's blueprint is seen. */
	bool IsShown(const ALevelElevatorCab& Cab, const FName Part)
	{
		const UStaticMeshComponent* Mesh = LevelExitTest::GetPart<UStaticMeshComponent>(Cab, Part);
		return Mesh && Mesh->IsVisible();
	}

	bool IsGateShut(const ALevelElevatorCab& Cab) { return IsShown(Cab, TEXT("Gate")); }
	bool IsTubeShown(const ALevelElevatorCab& Cab) { return IsShown(Cab, TEXT("TubeWall0")); }
	double GetBarHeight(const ALevelElevatorCab& Cab) { return LevelExitTest::GetPart<UStaticMeshComponent>(Cab, TEXT("TubeBar0"))->GetComponentLocation().Z; }

	/** Puts Pawn on Cab's platform (at the door). */
	void StandInCab(APawn& Pawn, const ALevelElevatorCab& Cab)
	{
		Pawn.TeleportTo(Cab.GetActorLocation() + FVector(0.0, 0.0, Pawn.GetDefaultHalfHeight() + 5.0), FRotator::ZeroRotator);
	}

	/** Whether the cab shuts the shaft's doorway: a trace across the door face at knee height hits it. */
	bool IsDoorwayShut(UWorld& World, const ALevelRoomsBuilder& Builder, const int32 Shaft, const ALevelElevatorCab& Cab)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		const FLevelDoor& Door = Layout.Doors[Layout.GetDoorsOf(Shaft)[0]];
		const FLevelCell Inside = Layout.GetElevatorCell(Shaft);
		const FLevelCell Outside = Door.Cell == Inside ? Door.GetOtherCell() : Door.Cell;
		const FVector Up(0.0, 0.0, 60.0);
		FHitResult Hit;
		return World.LineTraceSingleByChannel(Hit, Builder.GetGeometry().GetCellLocation(Outside) + Up,
			Builder.GetGeometry().GetCellLocation(Inside) + Up, ECC_Pawn) && Hit.GetActor() == &Cab;
	}

	/** Something blocking a pawn right below Location (within Depth). */
	const AActor* FindGround(UWorld& World, const FVector& Location, const float Depth, const AActor* Ignored)
	{
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Ignored);
		return World.LineTraceSingleByChannel(Hit, Location, Location - FVector(0.0, 0.0, Depth), ECC_Pawn, Params) ? Hit.GetActor() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsPiecesTest, "TypicalShooter.LevelRooms.Shafts.Pieces", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsPiecesTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.GrateShare = 1.f;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
			LevelRoomsShaftsBuiltTest::CheckShaftPieces(*this, Layout, Pieces, Layout.Entrance);
			LevelRoomsShaftsBuiltTest::CheckShaftPieces(*this, Layout, Pieces, Layout.MainExit);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsBuiltTest, "TypicalShooter.LevelRooms.Shafts.Built", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APlayerController* Controller = World.SpawnActor<APlayerController>();
	APawn* Player = World.SpawnActor<ADefaultPawn>(FVector(0.f, 0.f, 5000.f), FRotator::ZeroRotator);
	Controller->Possess(Player);

	// The first seed from 7 with a bonus elevator: every shaft has a cab.
	ALevelRoomsBuilder* Builder = nullptr;
	for (int32 Seed = 7; Seed < 40 && (!Builder || Builder->GetLayout().BonusElevators.IsEmpty()); ++Seed)
	{
		if (Builder)
		{
			Builder->Destroy();
		}
		Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = MakeBiome();
		Builder->Seed = Seed;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
	}
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	TArray<int32> Shafts = {Layout.Entrance, Layout.MainExit};
	for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
	{
		Shafts.Add(Elevator.Block);
	}
	TestTrue(TEXT("A level with a bonus elevator"), Shafts.Num() > 2);
	if (!TestEqual(TEXT("A cab per shaft: entrance, main exit, bonus elevators"), Builder->GetElevatorCabs().Num(), Shafts.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < Shafts.Num(); ++Index)
	{
		const ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[Index];
		const FVector Floor = Builder->GetGeometry().GetCellLocation(Layout.GetElevatorCell(Shafts[Index]));
		if (TestNotNull(TEXT("Cab spawned"), Cab))
		{
			TestTrue(TEXT("The cab stands at the door's layer, flush with its floor"), Cab->GetActorLocation().Equals(Floor, 1.0));
			const FVector Top = Floor; // the platform stays at the door's floor (A4b)
			const AActor* Ground = FindGround(World, Top + FVector(0.0, 0.0, 50.0), 100.f, Player);
			TestTrue(FString::Printf(TEXT("The cab carries pawns (hit %s)"), *GetNameSafe(Ground)), Ground == Cab);
		}
	}
	TestTrue(TEXT("The player stands on the entrance cab"),
		FindGround(World, Player->GetActorLocation(), Player->GetDefaultHalfHeight() + 20.f, Player) == Builder->GetElevatorCabs()[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsCabArrivesTest, "TypicalShooter.LevelRooms.Shafts.CabArrives", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsCabArrivesTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APawn* Player = nullptr;
	ALevelRoomsBuilder* Builder = SpawnWithPlayer(World, Player);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	if (!TestEqual(TEXT("A cab per shaft"), Builder->GetElevatorCabs().Num(), 2 + Builder->GetLayout().BonusElevators.Num()))
	{
		return false;
	}
	ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[0];
	const FLevelCell DoorCell = Layout.GetElevatorCell(Layout.Entrance);
	const int32 FromLayer = LevelRooms::GetShaftFarLayer(Layout, Layout.Entrance);
	TestNotEqual(TEXT("The cab comes from another layer"), FromLayer, DoorCell.Layer);
	TestTrue(TEXT("The arrival layer is in the shaft"), Layout.Blocks[Layout.Entrance].Cells.Contains(FLevelCell(DoorCell.Hex, FromLayer)));
	const float Offset = (FromLayer - DoorCell.Layer) * Builder->GetGeometry().LayerHeight;
	TestTrue(TEXT("The cab rides"), Cab->IsRiding());
	TestEqual(TEXT("It starts (virtually) at the arrival layer"), Cab->GetRideOffset(), Offset, 1.f);
	TestEqual(TEXT("The player starts on its platform"), Player->GetActorLocation().Z, Cab->GetActorLocation().Z + Player->GetDefaultHalfHeight(), 5.0);
	TestTrue(TEXT("The doorway is shut while it rides"), IsDoorwayShut(World, *Builder, Layout.Entrance, *Cab));

	Fixture.Tick(Cab->GetRideDuration() * 0.5f);
	TestTrue(TEXT("Half way it is between the layers"), FMath::Abs(Cab->GetRideOffset()) > 1.f && FMath::Abs(Cab->GetRideOffset()) < FMath::Abs(Offset) - 1.f);
	Fixture.Tick(Cab->GetRideDuration() * 0.5f + 0.2f);
	TestFalse(TEXT("It has arrived"), Cab->IsRiding());
	TestEqual(TEXT("At the door's floor"), Cab->GetRideOffset(), 0.f, 0.1f);
	TestFalse(TEXT("The doorway is open"), IsDoorwayShut(World, *Builder, Layout.Entrance, *Cab));

	const ALevelElevatorCab* ExitCab = Builder->GetElevatorCabs()[1];
	TestFalse(TEXT("The exit cab waits at its door"), ExitCab->IsRiding());
	TestEqual(TEXT("The exit cab at the door's floor"), ExitCab->GetRideOffset(), 0.f, 0.1f);
	TestFalse(TEXT("The exit's doorway is open"), IsDoorwayShut(World, *Builder, Layout.MainExit, *ExitCab));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsCabDepartsTest, "TypicalShooter.LevelRooms.Shafts.CabDeparts", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsCabDepartsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APawn* Player = nullptr;
	ALevelRoomsBuilder* Builder = SpawnWithPlayer(World, Player);
	if (!TestEqual(TEXT("A cab per shaft"), Builder->GetElevatorCabs().Num(), 2 + Builder->GetLayout().BonusElevators.Num()))
	{
		return false;
	}
	Fixture.Tick(Builder->GetElevatorCabs()[0]->GetRideDuration() + 0.2f);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const int32 FirstSeed = Layout.Seed;
	const int32 ToLayer = LevelRooms::GetShaftFarLayer(Layout, Layout.MainExit);
	const float Offset = (ToLayer - Layout.GetElevatorCell(Layout.MainExit).Layer) * Builder->GetGeometry().LayerHeight;
	ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[1];
	StandInCab(*Player, *Cab); // the cab leaves with every player only (A4c)

	IPlayerInteractive::Execute_Interact(Builder->GetExits()[0], EInteractionType::Open);
	Fixture.Tick(0.05f);
	TestTrue(TEXT("The exit cab leaves"), Cab->IsRiding());
	TestEqual(TEXT("Still the same level while it rides"), Builder->GetLevelNumber(), 0);
	TestEqual(TEXT("The same layout"), Builder->GetLayout().Seed, FirstSeed);
	TestTrue(TEXT("Its doorway is shut"), IsGateShut(*Cab));
	const float Duration = Cab->GetRideDuration();
	Fixture.Tick(Duration * 0.5f);
	TestTrue(TEXT("Towards the far end of the shaft"), Offset * Cab->GetRideOffset() > 0.f);

	Fixture.Tick(Duration * 0.5f + 0.2f);
	TestEqual(TEXT("The next level once the ride is over"), Builder->GetLevelNumber(), 1);
	TestNotEqual(TEXT("A new layout"), Builder->GetLayout().Seed, FirstSeed);
	TestTrue(TEXT("The exit cab is the new entrance cab, at its door (the level was built around it)"),
		!Builder->GetElevatorCabs().IsEmpty() && Builder->GetElevatorCabs()[0] == Cab && !Cab->IsRiding() && !IsGateShut(*Cab));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsSeamlessTest, "TypicalShooter.LevelRooms.Shafts.Seamless", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsSeamlessTest::RunTest(const FString& Parameters)
{
	// The level changes around the exit cab; the player does not move (LevelGenerationRules A4, A4a).
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APawn* Player = nullptr;
	ALevelRoomsBuilder* Builder = SpawnWithPlayer(World, Player);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const int32 EntranceFace = static_cast<int32>(Layout.Doors[Layout.GetDoorsOf(Layout.Entrance)[0]].BlockA == Layout.Entrance
		? Layout.Doors[Layout.GetDoorsOf(Layout.Entrance)[0]].Dir : LevelCells::Opposite(Layout.Doors[Layout.GetDoorsOf(Layout.Entrance)[0]].Dir));
	TestEqual(TEXT("On the first level the player looks at the door"), FRotator::NormalizeAxis(Player->GetControlRotation().Yaw - 60.0 * EntranceFace), 0.0, 0.5);
	Fixture.Tick(Builder->GetElevatorCabs()[0]->GetRideDuration() + 0.2f);

	ALevelElevatorCab* ExitCab = Builder->GetElevatorCabs()[1];
	const int32 ExitFace = ExitCab->DoorFace;
	const FVector CabLocation = ExitCab->GetActorLocation();
	Player->TeleportTo(CabLocation + FVector(0.0, 0.0, Player->GetDefaultHalfHeight() + 5.0), FRotator::ZeroRotator);
	Player->GetController()->SetControlRotation(FRotator(0.f, 17.f, 0.f));
	IPlayerInteractive::Execute_Interact(Builder->GetExits()[0], EInteractionType::Open);
	const FVector PlatformBefore = CabLocation; // the platform never moves (A4b)
	const FVector Before = Player->GetActorLocation();
	Fixture.Tick(ExitCab->GetRideDuration() + 0.2f);
	if (!TestEqual(TEXT("The next level"), Builder->GetLevelNumber(), 1))
	{
		return false;
	}
	const FLevelRoomLayout& Next = Builder->GetLayout();
	TestTrue(TEXT("The exit cab became the entrance cab"), !Builder->GetElevatorCabs().IsEmpty() && Builder->GetElevatorCabs()[0] == ExitCab);
	TestTrue(TEXT("The platform did not move"),
		ExitCab->GetActorLocation().Equals(PlatformBefore, 0.1));
	TestFalse(TEXT("It rests at the door"), ExitCab->IsRiding());
	TestTrue(TEXT("The new entrance door's floor is the platform"),
		Builder->GetGeometry().GetCellLocation(Next.GetElevatorCell(Next.Entrance)).Equals(PlatformBefore, 0.1));
	TestEqual(TEXT("The entrance door looks where the exit door did"), ExitCab->DoorFace, ExitFace);
	TestEqual(TEXT("The new layout's entrance door face"), Next.Doors[Next.GetDoorsOf(Next.Entrance)[0]].BlockA == Next.Entrance
		? static_cast<int32>(Next.Doors[Next.GetDoorsOf(Next.Entrance)[0]].Dir)
		: static_cast<int32>(LevelCells::Opposite(Next.Doors[Next.GetDoorsOf(Next.Entrance)[0]].Dir)), ExitFace);
	TestTrue(TEXT("The player did not move"), Player->GetActorLocation().Equals(Before, 0.1));
	TestEqual(TEXT("Nor turn"), FRotator::NormalizeAxis(Player->GetControlRotation().Yaw - 17.0), 0.0, 0.01);
	TestTrue(TEXT("The origin is replicated"), Builder->GetBuildInfo().Origin.Equals(Builder->GetGeometry().Origin));

	// A client builds the new level in the same place.
	ALevelRoomsBuilder* Client = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Client->bGenerateOnBeginPlay = false;
	Client->FinishSpawning(FTransform::Identity);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestTrue(TEXT("The client's pieces stand where the server's do"), !Client->GetPieces().IsEmpty() && !Builder->GetPieces().IsEmpty()
		&& Client->GetPieces()[0]->GetActorLocation().Equals(Builder->GetPieces()[0]->GetActorLocation(), 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsWaitsForAllTest, "TypicalShooter.LevelRooms.Shafts.WaitsForAll", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsWaitsForAllTest::RunTest(const FString& Parameters)
{
	// The exit cab leaves only with every player in it (LevelGenerationRules A4c).
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APawn* Player = nullptr;
	ALevelRoomsBuilder* Builder = SpawnWithPlayer(World, Player);
	APlayerController* SecondController = World.SpawnActor<APlayerController>();
	APawn* Second = World.SpawnActor<ADefaultPawn>(Player->GetActorLocation() + FVector(0.0, 0.0, 300.0), FRotator::ZeroRotator);
	SecondController->Possess(Second);
	Fixture.Tick(Builder->GetElevatorCabs()[0]->GetRideDuration() + 0.2f);
	ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[1];
	ALevelExit* Exit = Builder->GetExits()[0];
	StandInCab(*Player, *Cab);

	IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Open);
	Fixture.Tick(1.f);
	TestFalse(TEXT("One player is missing: the cab waits"), Cab->IsRiding());
	TestTrue(TEXT("The exit shows it waits"), Exit->IsWaiting());
	TestEqual(TEXT("Its lamps: waiting (TileStates R19)"), LevelExitTest::GetLamps(*Exit)->GetState(), EStateIndicator::Waiting);
	TestEqual(TEXT("The same level"), Builder->GetLevelNumber(), 0);

	StandInCab(*Second, *Cab);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Everyone is in: the cab leaves"), Cab->IsRiding());
	TestFalse(TEXT("No longer waiting"), Exit->IsWaiting());
	Fixture.Tick(Cab->GetRideDuration() + 0.2f);
	TestEqual(TEXT("The next level"), Builder->GetLevelNumber(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsFakeRideTest, "TypicalShooter.LevelRooms.Shafts.FakeRide", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsFakeRideTest::RunTest(const FString& Parameters)
{
	// The platform stays put, the shaft scrolls around it; the level changes during the ride (LevelGenerationRules A4b).
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APawn* Player = nullptr;
	ALevelRoomsBuilder* Builder = SpawnWithPlayer(World, Player);
	ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[0];
	const FVector Door = Builder->GetGeometry().GetCellLocation(Builder->GetLayout().GetElevatorCell(Builder->GetLayout().Entrance));
	TestTrue(TEXT("The level starts with a ride"), Cab->IsRiding());
	TestTrue(TEXT("The shaft scrolls around the cab"), IsTubeShown(*Cab));
	const double Scroll = GetBarHeight(*Cab);
	Fixture.Tick(0.3f);
	TestNotEqual(TEXT("It moves"), GetBarHeight(*Cab), Scroll);
	TestTrue(TEXT("The platform stays at the door's floor"), FindGround(World, Door + FVector(0.0, 0.0, 50.0), 100.f, Player) == Cab);
	TestTrue(TEXT("The player stands at the door's floor"), FMath::IsNearlyEqual(Player->GetActorLocation().Z, Door.Z + Player->GetDefaultHalfHeight(), 5.0));
	Fixture.Tick(Cab->GetRideDuration());
	TestFalse(TEXT("Arrived"), Cab->IsRiding());
	TestFalse(TEXT("The scrolling shaft is gone"), IsTubeShown(*Cab));

	ALevelElevatorCab* ExitCab = Builder->GetElevatorCabs()[1];
	const FVector ExitDoor = ExitCab->GetActorLocation();
	StandInCab(*Player, *ExitCab);
	IPlayerInteractive::Execute_Interact(Builder->GetExits()[0], EInteractionType::Open);
	Fixture.Tick(0.05f);
	TestTrue(TEXT("The exit cab rides"), ExitCab->IsRiding() && IsTubeShown(*ExitCab));
	bool bChangedWhileRiding = false;
	for (int32 Step = 0; Step < 100 && ExitCab->IsRiding(); ++Step)
	{
		Fixture.Tick(0.1f);
		bChangedWhileRiding |= Builder->GetLevelNumber() == 1 && ExitCab->IsRiding() && IsGateShut(*ExitCab);
		TestTrue(TEXT("Its platform never moves"), ExitCab->GetActorLocation().Equals(ExitDoor, 0.1)
			&& FindGround(World, ExitDoor + FVector(0.0, 0.0, 50.0), 100.f, Player) == ExitCab);
	}
	TestTrue(TEXT("The level changed during the ride, behind the shut gate"), bChangedWhileRiding);
	TestEqual(TEXT("The next level"), Builder->GetLevelNumber(), 1);
	TestFalse(TEXT("Arrived: the gate opens"), IsGateShut(*ExitCab));
	return true;
}

#endif
