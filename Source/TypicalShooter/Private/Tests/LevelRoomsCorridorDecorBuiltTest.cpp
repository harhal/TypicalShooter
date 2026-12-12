// Tests for niches with decor in the chamfers of a built level (LevelStructures R1a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsCorridorDecorBuiltTest
{
	ULevelBiome* MakeBiome(const float Share)
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Empty(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Biome->Rooms.Ramp = Biome->Rooms.Wall = Biome->Rooms.Doorway = Empty;
		Biome->Rooms.Stripe = Biome->Rooms.DoorStripe = Empty;
		Biome->Rooms.Chamfer = TSoftClassPtr<AActor>(ALevelGreyChamfer::StaticClass());
		Biome->Rooms.CorridorWallDecor = {TSoftClassPtr<AActor>(ALevelGreyNiche::StaticClass())};
		Biome->Rooms.CorridorDecorShare = Share;
		return Biome;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	template <typename T>
	int32 Count(UWorld& World)
	{
		int32 Result = 0;
		for (TActorIterator<T> It(&World); It; ++It)
		{
			Result += IsValid(*It) ? 1 : 0;
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorDecorBuiltTest, "TypicalShooter.LevelRooms.CorridorDecorBuilt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsCorridorDecorBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCorridorDecorBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const ULevelBiome* Biome = MakeBiome(1.f);
	ALevelRoomsBuilder* Builder = Build(World, Biome);
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Builder->GetLayout());
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const TArray<FLevelCorridorDecorSlot> Slots = LevelCorridorDecor::PickSlots(Pieces, Builder->GetLayout().Seed,
		FLevelPieceSpawner::MakeCorridorDecorRoll(Biome->Rooms, Circumradius));
	const int32 Chamfers = Pieces.FilterByPredicate([](const FLevelRoomPiece& Piece) { return Piece.Kind == ELevelRoomPieceKind::Chamfer; }).Num();
	TestTrue(TEXT("The level has decor slots"), Slots.Num() > 5);
	TestEqual(TEXT("A niche per slot"), Count<ALevelGreyNiche>(World), Slots.Num());
	TestEqual(TEXT("A slot's chamfer is two walls around its niche"), Count<ALevelGreyChamfer>(World), Chamfers + Slots.Num());
	TSet<float> Widths;
	for (TActorIterator<ALevelGreyNiche> It(&World); It; ++It)
	{
		Widths.Add(FMath::RoundToFloat(It->Width));
		TestTrue(TEXT("A niche sized from its slot"), Slots.ContainsByPredicate([&](const FLevelCorridorDecorSlot& Slot)
		{
			return FMath::IsNearlyEqual(Slot.Width * Circumradius, It->Width, 0.5) && FMath::IsNearlyEqual(Slot.Depth * Circumradius, It->Depth, 0.5);
		}));
	}
	TestTrue(TEXT("Niches of different widths (D6)"), Widths.Num() > 2);

	for (const FLevelCorridorDecorSlot& Slot : Slots)
	{
		const FTransform Wall = FLevelPieceSpawner::GetNicheTransform(Geometry, Pieces[Slot.Piece], Slot);
		const FVector Front = Wall.GetLocation() + Wall.GetUnitAxis(EAxis::X) * 150.0 + FVector(0.0, 0.0, 120.0);
		FHitResult Hit;
		World.LineTraceSingleByChannel(Hit, Front, Front - Wall.GetUnitAxis(EAxis::X) * 400.0, ECC_Visibility);
		// Through the gap the trace reaches the niche's back wall, deeper than the chamfer's line.
		TestTrue(FString::Printf(TEXT("%s: the niche is open behind the chamfer's line"), *Pieces[Slot.Piece].Cell.ToString()),
			Hit.bBlockingHit && Hit.Distance > 150.0 + 30.0 && Hit.GetActor() && Hit.GetActor()->IsA<ALevelGreyNiche>());
	}

	ShootingTest::FWorldFixture Plain(true);
	Build(*Plain.World, MakeBiome(0.f));
	TestEqual(TEXT("Share 0: no niches"), Count<ALevelGreyNiche>(*Plain.World), 0);
	return true;
}

#endif
