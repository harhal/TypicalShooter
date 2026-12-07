// Tests for level exits (LevelGeneration R16): placed on the exit gates, closed until the waves are cleared, carry the
// next level's parameters.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "ItemsContainer.h"
#include "LevelGenTestFixture.h"
#include "LootTestFixture.h"
#include "Loot/LootTable.h"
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

	/** A table rolling exactly Count connectors. */
	ULootTable* MakeLootTable(const int32 Count)
	{
		ULootTable* Table = NewObject<ULootTable>();
		Table->ItemCount = FLootIntRange(Count, Count);
		FLootTemplateEntry& Entry = Table->Templates.AddDefaulted_GetRef();
		Entry.Template = LootTestFixture::MakeTemplate(EPowerItemType::Connector, {}, true);
		return Table;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenRebuildKeepsInventoryTest, "TypicalShooter.LevelGen.Build.RebuildKeepsInventory", LevelGenExitTest::Flags)
bool FLevelGenRebuildKeepsInventoryTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	EnemiesTest::SpawnFloor(Fixture);
	const ULevelBiome* Calm = MakeBiome(TEXT("Calm"), 0);
	const ULevelBiome* Hostile = MakeBiome(TEXT("Hostile"), 1);

	// A player: a controller possessing a character with an item in its inventory.
	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	ACharacter* Player = Fixture.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 3000.0), FRotator::ZeroRotator);
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Player);
	Inventory->RegisterComponent();
	const UInventoryItem* Item = Inventory->AddItem(FInventoryItemManifest(), FHhAxialCoord(0, 0));
	Controller->Possess(Player);

	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Calm;
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 21;
	Builder->NextLevelOptions = {MakeParams(Hostile, TEXT("Enemies"))};
	Builder->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("The first level is level 0"), Builder->GetLevelNumber(), 0);
	TestEqual(TEXT("The run seed is the first level's seed"), Builder->GetRunSeed(), 21);
	const int32 FirstSeed = Builder->GetLayout().Seed;

	Fixture.Tick(2.2f);
	if (!TestTrue(TEXT("Exits of a level without waves open"), Builder->GetExits().Num() > 1 && Builder->GetExits()[1]->IsOpen()))
	{
		return false;
	}
	ALevelExit* Exit = Builder->GetExits()[1];
	IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Open);
	Fixture.Tick(0.05f);

	TestEqual(TEXT("Next level"), Builder->GetLevelNumber(), 1);
	TestTrue(TEXT("Built with the exit's biome"), Builder->Biome == Hostile);
	TestEqual(TEXT("Seed = hash(run seed, level number, exit index)"), Builder->GetLayout().Seed, ALevelBuilder::MakeLevelSeed(21, 1, 1));
	TestNotEqual(TEXT("A new layout"), Builder->GetLayout().Seed, FirstSeed);
	TestTrue(TEXT("The player is the same pawn"), Controller->GetPawn() == Player && IsValid(Player));
	TestTrue(TEXT("The inventory keeps its item"), Item && Inventory->GetPlacedItems().ContainsByPredicate([Item](const TPair<UInventoryItem*, FHhAxialCoord>& Placed) { return Placed.Key == Item; }));
	TestTrue(TEXT("The player stands at the new entrance"), FVector::Dist2D(Player->GetActorLocation(), Builder->GetEntranceLocation()) < 1.0);
	TestTrue(TEXT("Exits lead on from the new level"), Builder->GetExits().Num() > 0 && !Builder->GetExits()[0]->IsOpen());

	Fixture.Tick(2.2f);
	UEnemyDirectorSubsystem* Director = Fixture.World->GetSubsystem<UEnemyDirectorSubsystem>();
	TestEqual(TEXT("The hostile level's wave came"), Director->GetEnemies().Num(), 1);
	ALevelExit* Forced = Builder->GetExits()[0];
	Forced->Open();
	IPlayerInteractive::Execute_Interact(Forced, EInteractionType::Open);
	Fixture.Tick(0.05f);
	TestEqual(TEXT("Level 2"), Builder->GetLevelNumber(), 2);
	TestEqual(TEXT("Enemies of the previous level are removed"), Director->GetEnemies().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenContainersLootTest, "TypicalShooter.LevelGen.Build.ContainersLoot", LevelGenExitTest::Flags)
bool FLevelGenContainersLootTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome(TEXT("Loot"), 0);
	const ULootTable* BiomeTable = MakeLootTable(2);
	const ULootTable* RewardTable = MakeLootTable(4);
	Biome->LootTable = BiomeTable;
	Biome->LootLevel = 7;

	ALevelBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelBuilder>(ALevelBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Shape = LevelGenTest::MakeShapeParams();
	Builder->Seed = 9;
	Builder->RewardTable = RewardTable;
	Builder->FinishSpawning(FTransform::Identity);

	const FLevelLayout& Layout = Builder->GetLayout();
	const TArray<TObjectPtr<AItemsContainer>>& Containers = Builder->GetContainers();
	if (!TestEqual(TEXT("A container per container tile"), Containers.Num(), Layout.ContainerTiles.Num()) || Containers.Num() < 2)
	{
		return false;
	}
	const FLevelGeometry Geometry{GetDefault<ULevelGenSettings>()->TileSize, GetDefault<ULevelGenSettings>()->HeightStep};
	TSet<int32> Seeds;
	for (int32 Index = 0; Index < Containers.Num(); ++Index)
	{
		const AItemsContainer* Container = Containers[Index];
		const FHhAxialCoord& Tile = Layout.ContainerTiles[Index];
		TestTrue(TEXT("Stands on its tile"), FVector::Dist2D(Container->GetActorLocation(), Geometry.GetTileLocation(Tile, 0)) < 1.0
			&& Container->GetActorLocation().Z >= Geometry.GetTileLocation(Tile, Layout.Heights.FindRef(Tile)).Z - 1.0);
		TestTrue(TEXT("The first container holds the reward, the others the biome's loot"),
			Container->LootTable == (Index == 0 ? RewardTable : BiomeTable));
		TestEqual(TEXT("Loot level comes from the biome"), Container->LootLevel, 7);
		TestNotEqual(TEXT("Loot seed is set"), Container->LootSeed, 0);
		TestEqual(TEXT("Loot seed comes from the level seed"), Container->LootSeed, ALevelBuilder::MakeContainerSeed(Layout.Seed, Index));
		Seeds.Add(Container->LootSeed);
		TestEqual(TEXT("Filled from its table"), Container->GetPlacedItems().Num(), Index == 0 ? 4 : 2);
	}
	TestEqual(TEXT("Different seeds"), Seeds.Num(), Containers.Num());

	const TWeakObjectPtr<AItemsContainer> Old = Containers[0];
	Builder->Clear();
	TestFalse(TEXT("Clear removes the containers"), Old.IsValid());
	TestEqual(TEXT("No containers after Clear"), Builder->GetContainers().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitSignTest, "TypicalShooter.LevelGen.Build.ExitSign", LevelGenExitTest::Flags)
bool FLevelGenExitSignTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Furnace = MakeBiome(TEXT("Furnace"), 0);
	Furnace->SignColor = FLinearColor(1.f, 0.3f, 0.1f);

	ALevelExit* Exit = Fixture.World->SpawnActorDeferred<ALevelExit>(ALevelExit::StaticClass(), FTransform::Identity);
	Exit->SetNextParams(MakeParams(Furnace, TEXT("Weapons")));
	Exit->FinishSpawning(FTransform::Identity);

	const UTextRenderComponent* Sign = Exit->GetSign();
	if (!TestNotNull(TEXT("The exit has a sign"), Sign))
	{
		return false;
	}
	const FString Text = Sign->Text.ToString();
	TestTrue(TEXT("The sign names the destination biome"), Text.Contains(TEXT("Furnace")));
	TestTrue(TEXT("The sign names the reward"), Text.Contains(TEXT("Weapons")));
	TestTrue(TEXT("Biome colour"), Sign->TextRenderColor == Furnace->SignColor.ToFColor(true));
	TestTrue(TEXT("Visible while the exit is closed"), Sign->IsVisible() && !Sign->bHiddenInGame);
	TestTrue(TEXT("Hangs above the door"), Sign->GetRelativeLocation().Z > Exit->DoorSize.Y);
	TestTrue(TEXT("Faces into the level (-X)"), FMath::IsNearlyEqual(FMath::Abs(FRotator::NormalizeAxis(Sign->GetRelativeRotation().Yaw)), 180.0, 0.1));

	Exit->Open();
	TestNotEqual(TEXT("The sign shows that the exit opened"), Sign->Text.ToString(), Text);

	Exit->SetNextParams(MakeParams(MakeBiome(TEXT("Archive"), 0), TEXT("Armor")));
	TestTrue(TEXT("New parameters update the sign"), Sign->Text.ToString().Contains(TEXT("Archive")));
	return true;
}

#endif

