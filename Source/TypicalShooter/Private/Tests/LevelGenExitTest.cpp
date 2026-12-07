// Tests for level exits (LevelGeneration R16): placed on the exit gates, closed until the waves are cleared, carry the
// next level's parameters.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/StaticMeshActor.h"
#include "InteractionComponent.h"
#include "LevelGenTestFixture.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "Tests/EnemiesTestFixture.h"

namespace LevelGenExitTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelBiome* MakeBiome(const FString& Name, const int32 WaveSize)
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		Biome->DisplayName = FText::FromString(Name);
		for (const ULevelTileTemplate* Template : LevelGenTest::MakeTemplateSet())
		{
			Biome->Templates.Add(Template);
		}
		if (WaveSize > 0)
		{
			FEnemyWave Wave;
			Wave.Enemies.Add({AEnemyCharacter::StaticClass(), WaveSize});
			Biome->Waves.Add(Wave);
		}
		return Biome;
	}

	FLevelParams MakeParams(const ULevelBiome* Biome, const FString& Reward)
	{
		FLevelParams Params;
		Params.Biome = Biome;
		Params.RewardName = FText::FromString(Reward);
		Params.Shape = LevelGenTest::MakeShapeParams();
		return Params;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitOpensAfterWavesTest, "TypicalShooter.LevelGen.Build.ExitOpensAfterWaves", LevelGenExitTest::Flags)
bool FLevelGenExitOpensAfterWavesTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	EnemiesTest::SpawnFloor(Fixture);
	const ULevelBiome* ServerRoom = MakeBiome(TEXT("Server Room"), 0);
	const ULevelBiome* Furnace = MakeBiome(TEXT("Furnace"), 0);

	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = MakeBiome(TEXT("Start"), 2);
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 5;
	Builder->NextLevelOptions = {MakeParams(ServerRoom, TEXT("Power Sources")), MakeParams(Furnace, TEXT("Weapons"))};
	Builder->FinishSpawning(FTransform::Identity);

	const FLevelLayout& Layout = Builder->GetLayout();
	const TArray<TObjectPtr<ALevelExit>>& Exits = Builder->GetExits();
	if (!TestEqual(TEXT("An exit per exit gate"), Exits.Num(), Layout.Points.Exits.Num()) || Exits.Num() < 2)
	{
		return false;
	}
	const FLevelGeometry Geometry{GetDefault<ULevelGenSettings>()->TileSize, GetDefault<ULevelGenSettings>()->HeightStep};
	TSet<const ULevelBiome*> Destinations;
	for (int32 Index = 0; Index < Exits.Num(); ++Index)
	{
		const ALevelExit* Exit = Exits[Index];
		const FLevelEdge* Gate = Layout.Edges.FindByPredicate([&Layout, Index](const FLevelEdge& Edge)
		{
			return Edge.Kind == ELevelEdgeKind::ExitGate && Edge.Tile == Layout.Points.Exits[Index] && Edge.Face == Layout.Points.ExitFaces[Index];
		});
		TestTrue(TEXT("The exit stands in its gate"), Gate && Exit->GetActorLocation().Equals(Geometry.GetEdgeTransform(*Gate).GetLocation(), 1.f));
		TestFalse(TEXT("Closed while the waves are not cleared"), Exit->IsOpen());
		TestTrue(TEXT("Leads to one of the options"), Exit->GetNextParams().Biome == ServerRoom || Exit->GetNextParams().Biome == Furnace);
		Destinations.Add(Exit->GetNextParams().Biome);
		TestTrue(TEXT("Implements the interaction interface"), Exit->Implements<UPlayerInteractive>());
	}
	TestEqual(TEXT("Different exits lead to different options while there are enough"), Destinations.Num(), 2);

	ALevelExit* First = Exits[0];
	const FString Name = IPlayerInteractive::Execute_GetInteractionName(First).ToString();
	TestTrue(TEXT("The name tells the destination biome and reward"), Name.Contains(First->GetNextParams().Biome->DisplayName.ToString())
		&& Name.Contains(First->GetNextParams().RewardName.ToString()));

	TArray<const ALevelExit*> Used;
	for (ALevelExit* Exit : Exits)
	{
		Exit->GetUsedDelegate().AddLambda([&Used](const ALevelExit* UsedExit) { Used.Add(UsedExit); });
	}
	IPlayerInteractive::Execute_Interact(First, IPlayerInteractive::Execute_GetInteractionType(First));
	TestEqual(TEXT("A closed exit cannot be used"), Used.Num(), 0);

	Fixture.Tick(2.2f);
	const TArray<AEnemyCharacter*> Enemies = Fixture.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies();
	TestEqual(TEXT("The wave came"), Enemies.Num(), 2);
	EnemiesTest::Hit(Enemies[0], 10000.f);
	TestFalse(TEXT("Still closed while an enemy lives"), First->IsOpen());
	EnemiesTest::Hit(Enemies[1], 10000.f);
	for (const ALevelExit* Exit : Exits)
	{
		TestTrue(TEXT("All exits open once the waves are cleared"), Exit->IsOpen());
	}
	TestNotEqual(TEXT("The name shows the exit opened"), IPlayerInteractive::Execute_GetInteractionName(First).ToString(), Name);

	IPlayerInteractive::Execute_Interact(First, IPlayerInteractive::Execute_GetInteractionType(First));
	TestTrue(TEXT("An open exit is used"), Used.Num() == 1 && Used[0] == First);

	const TWeakObjectPtr<ALevelExit> OldExit = First;
	Builder->Clear();
	TestFalse(TEXT("Clear removes the exits"), OldExit.IsValid());
	TestEqual(TEXT("No exits after Clear"), Builder->GetExits().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitDefaultParamsTest, "TypicalShooter.LevelGen.Build.ExitDefaultParams", LevelGenExitTest::Flags)
bool FLevelGenExitDefaultParamsTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = MakeBiome(TEXT("Start"), 0);
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 3;
	Builder->FinishSpawning(FTransform::Identity);
	for (const ALevelExit* Exit : Builder->GetExits())
	{
		TestTrue(TEXT("Without options an exit leads to the same biome and shape"),
			Exit->GetNextParams().Biome == Builder->Biome && Exit->GetNextParams().Shape.Radius == Builder->Shape.Radius);
	}
	TestTrue(TEXT("Exits exist"), Builder->GetExits().Num() > 0);
	return true;
}

#endif
