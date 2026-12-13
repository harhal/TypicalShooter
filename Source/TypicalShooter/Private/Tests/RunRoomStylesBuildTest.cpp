// Room styles in the built level (LevelGenerationRules A9): every room's pieces take its style's theme and tile set;
// corridors and elevators keep the biome's.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextRenderActor.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RunRoomStylesBuildTest
{
	FLinearColor GetBaseColor(const AStaticMeshActor& Piece)
	{
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece.GetStaticMeshComponent()->GetMaterial(0));
		const FVectorParameterValue* Found = Instance ? Instance->VectorParameterValues.FindByPredicate([](const FVectorParameterValue& Value)
		{
			return Value.ParameterInfo.Name == FLevelVisualTheme::BaseParameter;
		}) : nullptr;
		return Found ? Found->ParameterValue : FLinearColor::Transparent;
	}

	TArray<FLevelArenaStyleEntry> MakeStyle(const FLinearColor& Color, const ULevelTileSet* TileSet = nullptr)
	{
		ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
		Style->Theme.bBaseColor = true;
		Style->Theme.BaseColor = Color;
		Style->BlendWeight = 1.f;
		Style->TileSet = TileSet;
		FLevelArenaStyleEntry Entry;
		Entry.Style = Style;
		return {Entry};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesBuiltTest, "TypicalShooter.Run.RoomStyles.Built", RunBuildTest::Flags)
bool FRunRoomStylesBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace RunRoomStylesBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Fixture.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
	{
		if (AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor))
		{
			Mesh->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mesh->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}
	}));
	ULevelBiome* Biome = MakeBiome();
	Biome->Theme.bBaseColor = true;
	Biome->Theme.BaseColor = FLinearColor::Red;
	// The shop's style brings its own floor tile.
	ULevelTileSet* ShopTiles = NewObject<ULevelTileSet>();
	ULevelTile* ShopFloor = NewObject<ULevelTile>(ShopTiles);
	ShopFloor->Role = ELevelTileRole::Floor;
	ShopFloor->Prefab = ATextRenderActor::StaticClass();
	ShopTiles->Tiles.Add(ShopFloor);
	const TMap<ELevelRoomKind, FLinearColor> Colors = {
		{ELevelRoomKind::BigArena, FLinearColor::Blue}, {ELevelRoomKind::SmallArena, FLinearColor::Blue},
		{ELevelRoomKind::Normal, FLinearColor::Green}, {ELevelRoomKind::Shop, FLinearColor::Yellow},
		{ELevelRoomKind::Secret, FLinearColor(1.f, 0.f, 1.f)}};
	Biome->Rooms.BigArenaStyles = MakeStyle(Colors[ELevelRoomKind::BigArena]);
	Biome->Rooms.SmallArenaStyles = Biome->Rooms.BigArenaStyles;
	Biome->Rooms.NormalRoomStyles = MakeStyle(Colors[ELevelRoomKind::Normal]);
	Biome->Rooms.ShopStyles = MakeStyle(Colors[ELevelRoomKind::Shop], ShopTiles);
	Biome->Rooms.RewardRoomStyles = MakeStyle(Colors[ELevelRoomKind::Secret]);
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	// Floors stand on their cell's centre.
	TMap<FVector, ELevelRoomKind> CellKinds;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		for (const FLevelCell& Cell : Block.Cells)
		{
			CellKinds.Add(Builder->GetGeometry().GetCellLocation(Cell), Block.Kind);
		}
	}
	TMap<ELevelRoomKind, int32> Floors;
	int32 ShopFloors = 0;
	for (const AActor* Actor : Builder->GetPieces())
	{
		const ELevelRoomKind* Kind = IsValid(Actor) ? CellKinds.Find(Actor->GetActorLocation()) : nullptr;
		if (!Kind)
		{
			continue;
		}
		if (Actor->IsA<ATextRenderActor>())
		{
			TestEqual(TEXT("The shop style's floor tile only in the shop"), *Kind, ELevelRoomKind::Shop);
			++ShopFloors;
			continue;
		}
		const AStaticMeshActor* Piece = Cast<AStaticMeshActor>(Actor);
		if (!Piece || Piece->GetStaticMeshComponent()->GetStaticMesh() != Cube)
		{
			continue;
		}
		const FLinearColor Expected = Colors.Contains(*Kind) ? Colors[*Kind] : FLinearColor::Red;
		TestTrue(FString::Printf(TEXT("Floor colour of a room of kind %d"), int32(*Kind)), GetBaseColor(*Piece).Equals(Expected, 0.01f));
		Floors.FindOrAdd(*Kind)++;
	}
	TestTrue(TEXT("Normal rooms styled"), Floors.FindRef(ELevelRoomKind::Normal) > 0);
	TestTrue(TEXT("Reward rooms styled"), Floors.FindRef(ELevelRoomKind::Secret) > 0);
	TestTrue(TEXT("Corridors keep the biome's look"), Floors.FindRef(ELevelRoomKind::Corridor) > 0);
	TestTrue(TEXT("The shop's floors from its style's tile set"), ShopFloors > 0);
	return true;
}

// A biome's override of a style (LevelGenerationRules A10): biome theme -> style theme -> the biome's override for it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRoomStylesBiomeOverrideTest, "TypicalShooter.Run.RoomStyles.BiomeOverride", RunBuildTest::Flags)
bool FRunRoomStylesBiomeOverrideTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	using namespace RunRoomStylesBuildTest;
	UMaterialInterface* Carpet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	ULevelArenaStyle* OpenSpace = NewObject<ULevelArenaStyle>();
	OpenSpace->Theme.bBaseColor = OpenSpace->Theme.bAccentColor = true;
	OpenSpace->Theme.BaseColor = FLinearColor::Green;
	OpenSpace->Theme.AccentColor = FLinearColor::White;
	OpenSpace->BlendWeight = 1.f;
	ULevelTileSet* OwnTiles = NewObject<ULevelTileSet>();
	OpenSpace->TileSet = NewObject<ULevelTileSet>();
	FLevelVisualTheme BiomeTheme;
	BiomeTheme.bBaseColor = true;
	BiomeTheme.BaseColor = FLinearColor::Red;

	// Pure: no override = the style as it is.
	FLevelRoomsBiome Plain;
	TestTrue(TEXT("No override: the style's colour"), LevelRoomStyles::GetTheme(BiomeTheme, Plain, OpenSpace).BaseColor.Equals(FLinearColor::Green));
	TestTrue(TEXT("No override: the style's tiles"), LevelRoomStyles::GetTileSet(Plain, OpenSpace) == OpenSpace->TileSet);
	TestTrue(TEXT("No style: the biome's theme"), LevelRoomStyles::GetTheme(BiomeTheme, Plain, nullptr).BaseColor.Equals(FLinearColor::Red));
	FLevelRoomsBiome Coworking;
	FLevelRoomStyleOverride Override;
	Override.Style = OpenSpace;
	Override.Theme.bBaseColor = true;
	Override.Theme.BaseColor = FLinearColor::Blue;
	Override.Theme.FloorMaterial = Carpet;
	Override.bBlendWeight = true;
	Override.BlendWeight = 0.5f;
	Override.TileSet = OwnTiles;
	Coworking.StyleOverrides = {Override};
	const FLevelVisualTheme Theme = LevelRoomStyles::GetTheme(BiomeTheme, Coworking, OpenSpace);
	TestTrue(TEXT("The override's colour, at its weight over the biome's"), Theme.BaseColor.Equals(FLinearColor::LerpUsingHSV(FLinearColor::Red, FLinearColor::Blue, 0.5f), 0.01f));
	TestTrue(TEXT("What it does not set comes from the style"), Theme.bAccentColor && Theme.AccentColor.Equals(FLinearColor::White, 0.01f));
	TestTrue(TEXT("Its own floor material"), Theme.FloorMaterial == TSoftObjectPtr<UMaterialInterface>(Carpet));
	TestTrue(TEXT("Its own tiles"), LevelRoomStyles::GetTileSet(Coworking, OpenSpace) == OwnTiles);

	// Built: two biomes with the same style, one overriding it, colour their normal rooms differently.
	for (const bool bOverride : {false, true})
	{
		ShootingTest::FWorldFixture Fixture(true);
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		Fixture.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
		{
			if (AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor))
			{
				Mesh->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Mesh->GetStaticMeshComponent()->SetStaticMesh(Cube);
			}
		}));
		ULevelBiome* Biome = MakeBiome();
		Biome->Theme = BiomeTheme;
		FLevelArenaStyleEntry Entry;
		Entry.Style = OpenSpace;
		Biome->Rooms.NormalRoomStyles = {Entry};
		FLevelRoomStyleOverride BuiltOverride = Override;
		BuiltOverride.TileSet = nullptr;
		BuiltOverride.Theme.FloorMaterial.Reset();
		BuiltOverride.bBlendWeight = false;
		Biome->Rooms.StyleOverrides = bOverride ? TArray<FLevelRoomStyleOverride>{BuiltOverride} : TArray<FLevelRoomStyleOverride>();
		const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
		TSet<FVector> NormalCells;
		for (const FLevelBlock& Block : Builder->GetLayout().Blocks)
		{
			for (const FLevelCell& Cell : Block.Kind == ELevelRoomKind::Normal ? Block.Cells : TArray<FLevelCell>())
			{
				NormalCells.Add(Builder->GetGeometry().GetCellLocation(Cell));
			}
		}
		int32 Floors = 0;
		for (const AActor* Actor : Builder->GetPieces())
		{
			const AStaticMeshActor* Piece = Cast<AStaticMeshActor>(Actor);
			if (Piece && NormalCells.Contains(Piece->GetActorLocation()))
			{
				TestTrue(TEXT("A normal room's floor in the biome's version of the style"),
					GetBaseColor(*Piece).Equals(bOverride ? FLinearColor::Blue : FLinearColor::Green, 0.01f));
				++Floors;
			}
		}
		TestTrue(TEXT("Normal room floors checked"), Floors > 0);
	}
	return true;
}

#endif
