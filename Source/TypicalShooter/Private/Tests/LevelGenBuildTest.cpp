// Tests for building a generated layout in a bare world (LevelGeneration R2, R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerStart.h"
#include "LevelGenTestFixture.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelEdgeSet.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelLayoutMarkers.h"

namespace LevelGenBuildTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Pieces for every kind and height difference except Passage (open level faces get no geometry here). */
	ULevelEdgeSet* MakeEdgeSet()
	{
		ULevelEdgeSet* Set = NewObject<ULevelEdgeSet>();
		for (const ELevelEdgeKind Kind : {ELevelEdgeKind::Wall, ELevelEdgeKind::Ledge, ELevelEdgeKind::Border, ELevelEdgeKind::EntranceGate, ELevelEdgeKind::ExitGate})
		{
			for (int32 Difference = 0; Difference <= 4; ++Difference)
			{
				Set->Pieces.Add({Kind, Difference, TSoftClassPtr<AActor>(AStaticMeshActor::StaticClass())});
			}
		}
		return Set;
	}

	/** Test templates with a prefab, so tiles spawn. */
	TArray<const ULevelTileTemplate*> MakeTemplatesWithPrefab()
	{
		TArray<const ULevelTileTemplate*> Templates = LevelGenTest::MakeTemplateSet();
		for (const ULevelTileTemplate* Template : Templates)
		{
			const_cast<ULevelTileTemplate*>(Template)->Prefab = TSoftClassPtr<AActor>(AStaticMeshActor::StaticClass());
		}
		return Templates;
	}

	FLevelLayout Generate(const int32 Seed, const TArray<const ULevelTileTemplate*>& Templates)
	{
		FLevelLayout Layout;
		const FLevelShapeParams Params = LevelGenTest::MakeShapeParams();
		LevelGenTest::GenerateSteps(Seed, Params, Templates, Layout);
		FRandomStream Random(Seed);
		LevelLayout::PlaceMarkers(Layout, Params, Random);
		return Layout;
	}

	int32 CountTagged(const ALevelBuilder& Builder, const FName Tag)
	{
		return Builder.GetBuiltActors().FilterByPredicate([Tag](const AActor* Actor) { return IsValid(Actor) && Actor->ActorHasTag(Tag); }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGeometryTest, "TypicalShooter.LevelGen.Build.Geometry", LevelGenBuildTest::Flags)
bool FLevelGenGeometryTest::RunTest(const FString& Parameters)
{
	const FLevelGeometry Geometry{800.f, 200.f};
	TestTrue(TEXT("Right neighbour is TileSize along +X, one level up"),
		Geometry.GetTileLocation(FHhAxialCoord(1, 0), 1).Equals(FVector(800.f, 0.f, 200.f), 0.1f));
	TestTrue(TEXT("Neighbours are TileSize apart"),
		FMath::IsNearlyEqual(FVector::Dist(Geometry.GetTileLocation(FHhAxialCoord(0, 0), 0), Geometry.GetTileLocation(FHhAxialCoord(0, 1), 0)), 800.f, 0.1f));
	TestEqual(TEXT("Face yaw: BottomRight = 60"), FLevelGeometry::GetFaceYaw(EHexFace::BottomRight), 60.f);
	TestTrue(TEXT("Face yaw points at the neighbour"), FRotator(0.f, FLevelGeometry::GetFaceYaw(EHexFace::BottomLeft), 0.f).Vector()
		.Equals((Geometry.GetTileLocation(HexFaces::GetNeighbor(FHhAxialCoord(0, 0), EHexFace::BottomLeft), 0)).GetSafeNormal(), 0.01f));
	TestTrue(TEXT("Tile rotation 2 = yaw 120"), FMath::IsNearlyEqual(Geometry.GetTileTransform(FHhAxialCoord(0, 0), 0, 2).Rotator().Yaw, 120.0, 0.01));

	FLevelEdge Ledge;
	Ledge.Tile = FHhAxialCoord(0, 0);
	Ledge.Face = EHexFace::Right;
	Ledge.Kind = ELevelEdgeKind::Ledge;
	Ledge.FloorHere = 1;
	Ledge.FloorThere = 2;
	const FTransform Up = Geometry.GetEdgeTransform(Ledge);
	TestTrue(TEXT("Edge piece in the middle of the face on the lower floor"), Up.GetLocation().Equals(FVector(400.f, 0.f, 200.f), 0.1f));
	TestTrue(TEXT("Climbing ledge: +X points back into the lower tile (drop direction)"), FMath::IsNearlyEqual(FMath::Abs(FRotator::NormalizeAxis(Up.Rotator().Yaw)), 180.0, 0.01));
	Ledge.FloorThere = 0;
	TestTrue(TEXT("Dropping ledge: +X points out of the tile"), FMath::IsNearlyEqual(Geometry.GetEdgeTransform(Ledge).Rotator().Yaw, 0.0, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenEdgeSetTest, "TypicalShooter.LevelGen.Data.EdgeSetFindPiece", LevelGenBuildTest::Flags)
bool FLevelGenEdgeSetTest::RunTest(const FString& Parameters)
{
	ULevelEdgeSet* Set = NewObject<ULevelEdgeSet>();
	Set->Pieces.Add({ELevelEdgeKind::Wall, 0, TSoftClassPtr<AActor>(AStaticMeshActor::StaticClass())});
	Set->Pieces.Add({ELevelEdgeKind::Wall, 2, TSoftClassPtr<AActor>(AActor::StaticClass())});
	const FLevelEdgePiece* Tall = Set->FindPiece(ELevelEdgeKind::Wall, 2);
	TestTrue(TEXT("Finds the piece for kind and difference"), Tall && Tall->Prefab.Get() == AActor::StaticClass());
	TestNull(TEXT("No piece for a missing difference"), Set->FindPiece(ELevelEdgeKind::Wall, 1));
	TestNull(TEXT("No piece for a missing kind"), Set->FindPiece(ELevelEdgeKind::Border, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenSpawnsAndClearsTest, "TypicalShooter.LevelGen.Build.SpawnsAndClears", LevelGenBuildTest::Flags)
bool FLevelGenSpawnsAndClearsTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenBuildTest;
	ShootingTest::FWorldFixture Fixture;
	ALevelBuilder* Builder = Fixture.World->SpawnActor<ALevelBuilder>();
	const ULevelEdgeSet* EdgeSet = MakeEdgeSet();
	const TArray<const ULevelTileTemplate*> Templates = MakeTemplatesWithPrefab();

	const FLevelLayout First = Generate(3, Templates);
	Builder->Build(First, EdgeSet);
	const int32 Pieces = First.Edges.FilterByPredicate([](const FLevelEdge& Edge) { return Edge.Kind != ELevelEdgeKind::Passage; }).Num();
	TestEqual(TEXT("A prefab per tile"), CountTagged(*Builder, ALevelBuilder::TileTag), First.Graph.GetTiles().Num());
	TestEqual(TEXT("A piece per face with a piece in the set"), CountTagged(*Builder, ALevelBuilder::EdgeTag), Pieces);

	const FLevelGeometry Geometry{GetDefault<ULevelGenSettings>()->TileSize, GetDefault<ULevelGenSettings>()->HeightStep};
	const FHhAxialCoord Entrance = First.Points.Entrance;
	const FVector Expected = Geometry.GetTileLocation(Entrance, First.Heights.FindRef(Entrance));
	TestTrue(TEXT("The entrance tile stands at its place and level"), Builder->GetBuiltActors().ContainsByPredicate([&Expected](const AActor* Actor)
	{
		return IsValid(Actor) && Actor->ActorHasTag(ALevelBuilder::TileTag) && Actor->GetActorLocation().Equals(Expected, 1.f);
	}));

	const TArray<TObjectPtr<AActor>> OldActors = Builder->GetBuiltActors();
	const FLevelLayout Second = Generate(4, Templates);
	Builder->Build(Second, EdgeSet);
	TestFalse(TEXT("Rebuild destroys the old level"), OldActors.ContainsByPredicate([](const AActor* Actor) { return IsValid(Actor); }));
	TestEqual(TEXT("Rebuild spawns the new level"), CountTagged(*Builder, ALevelBuilder::TileTag), Second.Graph.GetTiles().Num());

	Builder->Clear();
	TestEqual(TEXT("Clear leaves nothing"), Builder->GetBuiltActors().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGeneratesOnBeginPlayTest, "TypicalShooter.LevelGen.Build.GeneratesOnBeginPlay", LevelGenBuildTest::Flags)
bool FLevelGenGeneratesOnBeginPlayTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = NewObject<ULevelBiome>();
	for (const ULevelTileTemplate* Template : MakeTemplatesWithPrefab())
	{
		Biome->Templates.Add(Template);
	}
	Biome->EdgeSet = MakeEdgeSet();

	APlayerStart* Start = Fixture.World->SpawnActor<APlayerStart>(FVector(0.f, 0.f, -5000.f), FRotator::ZeroRotator);
	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 7;
	Builder->FinishSpawning(FTransform::Identity);

	const FLevelLayout& Layout = Builder->GetLayout();
	TestEqual(TEXT("BeginPlay generated with the given seed"), Layout.Seed, 7);
	TestEqual(TEXT("BeginPlay built every tile"), CountTagged(*Builder, ALevelBuilder::TileTag), Layout.Graph.GetTiles().Num());
	TestTrue(TEXT("Edge pieces come from the biome's edge set"), CountTagged(*Builder, ALevelBuilder::EdgeTag) > 0);
	TestTrue(TEXT("Markers placed"), Layout.SpawnTiles.Num() > 0);

	const FLevelGeometry Geometry{GetDefault<ULevelGenSettings>()->TileSize, GetDefault<ULevelGenSettings>()->HeightStep};
	TestTrue(TEXT("Entrance location = entrance tile floor"), Builder->GetEntranceLocation().Equals(
		Geometry.GetTileLocation(Layout.Points.Entrance, Layout.Heights.FindRef(Layout.Points.Entrance)), 1.f));

	TestTrue(TEXT("Random seed works too"), Builder->GenerateAndBuild(0));
	TestNotEqual(TEXT("Random seed is not 0"), Builder->GetLayout().Seed, 0);

	AddExpectedError(TEXT("Level generation failed"), EAutomationExpectedErrorFlags::Contains, 0);
	Builder->Biome = NewObject<ULevelBiome>();
	TestFalse(TEXT("A biome without templates cannot generate"), Builder->GenerateAndBuild(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenWavesFromLayoutTest, "TypicalShooter.LevelGen.Build.WavesFromLayout", LevelGenBuildTest::Flags)
bool FLevelGenWavesFromLayoutTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = NewObject<ULevelBiome>();
	for (const ULevelTileTemplate* Template : MakeTemplatesWithPrefab())
	{
		Biome->Templates.Add(Template);
	}
	Biome->EdgeSet = MakeEdgeSet();
	FEnemyWave Wave;
	Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 3});
	Biome->Waves = {Wave, Wave};

	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 11;
	Builder->FinishSpawning(FTransform::Identity);

	const AEnemyWaveSpawner* Spawner = Builder->GetWaveSpawner();
	if (!TestNotNull(TEXT("The builder sets up a wave spawner"), Spawner))
	{
		return false;
	}
	TestFalse(TEXT("Waves of a level do not loop"), Spawner->bLoopWaves);
	TestEqual(TEXT("Waves come from the biome"), Spawner->Waves.Num(), 2);
	const FLevelLayout& Layout = Builder->GetLayout();
	const FLevelGeometry Geometry{GetDefault<ULevelGenSettings>()->TileSize, GetDefault<ULevelGenSettings>()->HeightStep};
	TestEqual(TEXT("A spawn location per spawn tile"), Spawner->SpawnLocations.Num(), Layout.SpawnTiles.Num());
	for (int32 Index = 0; Index < Layout.SpawnTiles.Num() && Index < Spawner->SpawnLocations.Num(); ++Index)
	{
		const FHhAxialCoord& Tile = Layout.SpawnTiles[Index];
		TestTrue(TEXT("Spawn location = spawn tile floor"), Spawner->SpawnLocations[Index].Equals(Geometry.GetTileLocation(Tile, Layout.Heights.FindRef(Tile)), 1.f));
	}
	TestTrue(TEXT("Enemies spread within the tile"), Spawner->SpawnRadius > 0.f && Spawner->SpawnRadius < GetDefault<ULevelGenSettings>()->TileSize / 2.f);

	const TWeakObjectPtr<const AEnemyWaveSpawner> Old = Spawner;
	Builder->GenerateAndBuild(12);
	TestFalse(TEXT("A rebuild replaces the spawner"), Old.IsValid());
	TestNotNull(TEXT("New spawner"), Builder->GetWaveSpawner());
	Builder->Clear();
	TestNull(TEXT("Clear removes the spawner"), Builder->GetWaveSpawner());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenClientBuildsFromInfoTest, "TypicalShooter.LevelGen.Build.ClientBuildsFromInfo", LevelGenBuildTest::Flags)
bool FLevelGenClientBuildsFromInfoTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = NewObject<ULevelBiome>();
	for (const ULevelTileTemplate* Template : MakeTemplatesWithPrefab())
	{
		Biome->Templates.Add(Template);
	}
	Biome->EdgeSet = MakeEdgeSet();

	ALevelBuilder* Server = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Server->Biome = Biome;
	Server->Shape = LevelGenTest::MakeShapeParams();
	Server->Seed = 17;
	Server->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("The builder replicates"), Server->GetIsReplicated() && Server->bAlwaysRelevant);

	const FLevelBuildInfo First = Server->GetBuildInfo();
	TestEqual(TEXT("Build number of the first level"), First.BuildNumber, 1);
	TestEqual(TEXT("Info carries the layout's seed"), First.Seed, Server->GetLayout().Seed);
	TestTrue(TEXT("Info carries the biome"), First.Biome == Biome);
	TestEqual(TEXT("Info carries the shape"), First.Shape.Radius, Server->Shape.Radius);

	// A client: a builder that does not generate itself, fed with the replicated info.
	ALevelBuilder* Client = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Client->bGenerateOnBeginPlay = false;
	Client->FinishSpawning(FTransform::Identity);
	Client->ApplyBuildInfo(First);
	const FLevelLayout& Layout = Client->GetLayout();
	TestEqual(TEXT("The client builds the same layout"), Layout.Seed, Server->GetLayout().Seed);
	TestEqual(TEXT("Same tiles"), Layout.Placements.Num(), Server->GetLayout().Placements.Num());
	bool bSamePlacements = true;
	for (const TPair<FHhAxialCoord, FLevelTilePlacement>& Placement : Server->GetLayout().Placements)
	{
		const FLevelTilePlacement* Other = Layout.Placements.Find(Placement.Key);
		bSamePlacements &= Other && Other->Template == Placement.Value.Template && Other->Rotation == Placement.Value.Rotation;
	}
	TestTrue(TEXT("Same templates and rotations"), bSamePlacements);
	TestEqual(TEXT("Same tile geometry"), CountTagged(*Client, ALevelBuilder::TileTag), CountTagged(*Server, ALevelBuilder::TileTag));
	TestEqual(TEXT("Same edge geometry"), CountTagged(*Client, ALevelBuilder::EdgeTag), CountTagged(*Server, ALevelBuilder::EdgeTag));
	TestNull(TEXT("Gameplay actors come from the server: no spawner"), Client->GetWaveSpawner());
	TestEqual(TEXT("No exits"), Client->GetExits().Num(), 0);
	TestEqual(TEXT("No containers"), Client->GetContainers().Num(), 0);

	const TArray<TObjectPtr<AActor>> Built = Client->GetBuiltActors();
	Client->ApplyBuildInfo(First);
	TestTrue(TEXT("The same build number is not rebuilt"), Client->GetBuiltActors() == Built);

	Server->GenerateAndBuild(18);
	TestEqual(TEXT("A rebuild bumps the build number"), Server->GetBuildInfo().BuildNumber, 2);
	Client->ApplyBuildInfo(Server->GetBuildInfo());
	TestEqual(TEXT("The client follows the rebuild"), Client->GetLayout().Seed, Server->GetLayout().Seed);
	return true;
}

#endif

