// Grey box content of layered levels (LevelRooms R14, R21), run by -run=ApplyLevelGenContent: room pieces, the biome's
// rooms data (arena waves, boss stub) and the map Lvl_Rooms with an ALevelRoomsBuilder playing the test run.

#include "LevelGen/LevelGenContentUtils.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "Components/CapsuleComponent.h"
#include "Hex/HexFaces.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/GreyBox/LevelGreyRamp.h"
#include "LevelGen/GreyBox/LevelGreyStripe.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Shooting/HealthComponent.h"

namespace LevelRoomsContentImpl
{
	const TCHAR* MapPath = TEXT("/Game/LevelGen/Lvl_Rooms");
	const TCHAR* EnemyClass = TEXT("/Game/Enemies/Blueprints/BP_Enemy.BP_Enemy_C");
	const TCHAR* BossPath = TEXT("/Game/LevelGen/Test/BP_Boss");
	const TCHAR* Materials = TEXT("/Game/LevelPrototyping/Materials/");
	/** Floors are thin: they are the ceilings of the cells below. */
	constexpr float FloorDepth = 40.f;
	constexpr float BossHealthScale = 6.f;
	constexpr float BossDamageScale = 2.f;
	constexpr float BossSize = 1.4f;
	/** Corridor stripes (R22): a narrow bar along, a door stripe wider with a bar across, almost as wide as the door. */
	constexpr float StripeWidth = 30.f;
	constexpr float DoorStripeWidth = 50.f;
	constexpr float DoorCrossShare = 0.8f;
	const TCHAR* StripeMaterial = TEXT("MI_DefaultColorway");

	TSoftObjectPtr<UMaterialInterface> Material(const TCHAR* Name)
	{
		return TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(FString::Printf(TEXT("%s%s.%s"), Materials, Name, Name)));
	}

	TSoftClassPtr<AActor> MakeFloor(const FString& Name, const TCHAR* MaterialName)
	{
		return TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyTile>(Name, [MaterialName](ALevelGreyTile& Tile)
		{
			Tile.FaceRise.Init(0, HexFaces::Num);
			Tile.SlabDepth = FloorDepth;
			if (MaterialName)
			{
				Tile.Material = Material(MaterialName);
			}
		}));
	}

	TSoftClassPtr<AActor> MakeWall(const FString& Name, const FVector2D& Doorway)
	{
		return TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyEdge>(Name, [Doorway](ALevelGreyEdge& Edge)
		{
			Edge.WallHeight = GetDefault<ULevelGenSettings>()->LayerHeight;
			Edge.Doorway = Doorway;
		}));
	}

	TSoftClassPtr<AActor> MakeStripe(const FString& Name, const float Width, const float CrossLength)
	{
		return TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyStripe>(Name, [Width, CrossLength](ALevelGreyStripe& Stripe)
		{
			Stripe.Width = Width;
			Stripe.CrossLength = CrossLength;
			Stripe.Material = Material(StripeMaterial);
		}));
	}

	TSoftObjectPtr<UMaterialInterface> RunMaterial(const TCHAR* Name)
	{
		return TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(FString::Printf(TEXT("/Game/LevelGen/Run/%s.%s"), Name, Name)));
	}

	/** A wall niche of a cut corridor corner (LevelStructures R1a) with one prop box against its back wall. */
	TSoftClassPtr<AActor> MakeNiche(const FString& Name, const FVector& PropSize, const float PropHeight, const TSoftObjectPtr<UMaterialInterface>& PropMaterial)
	{
		return TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyNiche>(Name, [&](ALevelGreyNiche& Niche)
		{
			Niche.Material = GetDefault<ALevelGreyEdge>()->Material;
			Niche.PropSize = PropSize;
			Niche.PropHeight = PropHeight;
			Niche.PropMaterial = PropMaterial;
		}));
	}

	/** Grey niches: a lit lamp up high, pipes from floor to lintel, a panel at hand height, a low altar, a lit screen. */
	void MakeCorridorDecor(FLevelRoomsBiome& Rooms)
	{
		Rooms.CorridorWallDecor = {
			MakeNiche(TEXT("BP_GreyNiche_Lamp"), FVector(30.0, 60.0, 40.0), 180.f, RunMaterial(TEXT("MI_LevelTheme_Lit"))),
			MakeNiche(TEXT("BP_GreyNiche_Pipes"), FVector(30.0, 100.0, 260.0), 0.f, Material(TEXT("MI_PrototypeGrid_TopDark"))),
			MakeNiche(TEXT("BP_GreyNiche_Panel"), FVector(20.0, 90.0, 70.0), 100.f, RunMaterial(TEXT("MI_LevelTheme_Accent"))),
			MakeNiche(TEXT("BP_GreyNiche_Altar"), FVector(40.0, 90.0, 90.0), 0.f, RunMaterial(TEXT("MI_LevelTheme_Accent"))),
			MakeNiche(TEXT("BP_GreyNiche_Screen"), FVector(10.0, 80.0, 50.0), 140.f, RunMaterial(TEXT("MI_LevelTheme_Lit"))),
		};
	}

	void MakePieces(FLevelRoomsBiome& Rooms)
	{
		Rooms.Floor = MakeFloor(TEXT("BP_GreyRoom_Floor"), nullptr);
		Rooms.KindFloors = {
			{ELevelRoomKind::BigArena, MakeFloor(TEXT("BP_GreyRoom_Floor_BigArena"), TEXT("MI_PrototypeGrid_TopDark"))},
			{ELevelRoomKind::SmallArena, MakeFloor(TEXT("BP_GreyRoom_Floor_SmallArena"), TEXT("MI_PrototypeGrid_Gray_Round"))},
			{ELevelRoomKind::Secret, MakeFloor(TEXT("BP_GreyRoom_Floor_Secret"), TEXT("MI_DefaultColorway"))},
			{ELevelRoomKind::Entrance, MakeFloor(TEXT("BP_GreyRoom_Floor_Elevator"), TEXT("MI_DefaultColorway"))},
			{ELevelRoomKind::MainExit, MakeFloor(TEXT("BP_GreyRoom_Floor_Elevator"), TEXT("MI_DefaultColorway"))},
			{ELevelRoomKind::BonusElevator, MakeFloor(TEXT("BP_GreyRoom_Floor_Elevator"), TEXT("MI_DefaultColorway"))},
		};
		Rooms.Ramp = TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyRamp>(TEXT("BP_GreyRoom_Ramp"), [](ALevelGreyRamp&) {}));
		Rooms.Wall = MakeWall(TEXT("BP_GreyRoom_Wall"), FVector2D::ZeroVector);
		Rooms.Doorway = MakeWall(TEXT("BP_GreyRoom_Doorway"), GetDefault<ALevelDoor>()->Size);
		Rooms.Stripe = MakeStripe(TEXT("BP_GreyRoom_Stripe"), StripeWidth, 0.f);
		Rooms.DoorStripe = MakeStripe(TEXT("BP_GreyRoom_DoorStripe"), DoorStripeWidth, GetDefault<ALevelDoor>()->Size.X * DoorCrossShare);
		// Corridor chamfers (LevelStructures R1, R2): wall material, so they read as walls of the corridor.
		Rooms.Chamfer = TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyChamfer>(TEXT("BP_GreyRoom_Chamfer"), [](ALevelGreyChamfer& Chamfer)
		{
			Chamfer.Material = GetDefault<ALevelGreyEdge>()->Material;
		}));
		MakeCorridorDecor(Rooms);
	}

	/** A stronger, bigger BP_Enemy (R14). */
	UClass* MakeBoss(UClass* Enemy)
	{
		UPackage* Package = CreatePackage(BossPath);
		Package->FullyLoad();
		const FString Name = FPackageName::GetLongPackageAssetName(BossPath);
		UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *Name);
		if (!Blueprint)
		{
			Blueprint = FKismetEditorUtilities::CreateBlueprint(Enemy, Package, FName(*Name), BPTYPE_Normal);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		AEnemyCharacter* Boss = CastChecked<AEnemyCharacter>(Blueprint->GeneratedClass->GetDefaultObject());
		const AEnemyCharacter* Base = CastChecked<AEnemyCharacter>(Enemy->GetDefaultObject());
		Boss->FindComponentByClass<UHealthComponent>()->MaxHealth = Base->FindComponentByClass<UHealthComponent>()->MaxHealth * BossHealthScale;
		Boss->AttackStats = Base->AttackStats;
		for (FAttackStatBonus& Stat : Boss->AttackStats)
		{
			if (Stat.Attribute == EAttackAttribute::DamagePhysical)
			{
				Stat.Value *= BossDamageScale;
			}
		}
		Boss->GetRootComponent()->SetRelativeScale3D(FVector(BossSize));
		HudAssetPackages::Save(*Blueprint);
		return Blueprint->GeneratedClass;
	}

	void MakeFights(FLevelRoomsBiome& Rooms)
	{
		UClass* Enemy = LoadClass<AEnemyCharacter>(nullptr, EnemyClass);
		Rooms.ArenaWavePool.Reset();
		if (!Enemy)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no enemy class %s"), EnemyClass);
			return;
		}
		for (const TArray<int32>& Sizes : TArray<TArray<int32>>{{2}, {3}, {2, 2}})
		{
			FLevelArenaWaves& Fight = Rooms.ArenaWavePool.AddDefaulted_GetRef();
			for (const int32 Size : Sizes)
			{
				FEnemyWave& Wave = Fight.Waves.AddDefaulted_GetRef();
				Wave.Enemies.Add({Enemy, Size});
			}
		}
		Rooms.BossClass = TSoftClassPtr<AEnemyCharacter>(MakeBoss(Enemy));
	}
}

void LevelRoomsContent::FillBiome(ULevelBiome& Biome)
{
	using namespace LevelRoomsContentImpl;
	MakePieces(Biome.Rooms);
	MakeFights(Biome.Rooms);
	HudAssetPackages::Save(Biome);
}

bool LevelRoomsContent::MakeMap(ULevelBiome& Biome, const URunDefinition* Run)
{
	const FVector NavCenter(0.0, 0.0, GetDefault<ULevelGenSettings>()->LayerHeight);
	return LevelGenContent::MakeMap(LevelRoomsContentImpl::MapPath, ALevelRoomsBuilder::StaticClass(), NavCenter, [&Biome, Run](AActor& Actor)
	{
		ALevelRoomsBuilder* Builder = CastChecked<ALevelRoomsBuilder>(&Actor);
		Builder->Biome = &Biome;
		Builder->Run = Run;
		return true;
	});
}

#endif
