// Looks of the destructible puzzle trigger (PuzzleSlots R11): a variant sets mesh, size and durability, replicates; the
// builder picks variants by weight from the arena's style, else from the biome.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

namespace ArenaPuzzlesDestructibleVariantsTest
{
	const TCHAR* CylinderPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

	FArenaDestructibleVariant MakeVariant(const TCHAR* Name, const float Weight = 1.f)
	{
		FArenaDestructibleVariant Variant;
		Variant.Name = Name;
		Variant.Weight = Weight;
		return Variant;
	}

	/** Arenas whose puzzles are "destroy all objects"; Style (if any) on every arena. */
	ALevelRoomsBuilder* Build(UWorld& World, const TArray<FArenaDestructibleVariant>& BiomeList, const ULevelArenaStyle* Style, const int32 Seed)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		Biome->Rooms.DestructibleVariants = BiomeList;
		// Slot decor on every arena (in Style if given): puzzles need slots.
		PuzzleSlotsTestDecor::AddSlotDecor(*Biome, const_cast<ULevelArenaStyle*>(Style));
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms.BigArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.RewardRoomCount = {0, 0};
		Builder->Rooms.BonusElevatorCount = {0, 0};
		FArenaPuzzleChances& Chances = Builder->Rooms.Puzzles.UpgradedReward;
		Chances.Kinds = {{EArenaPuzzleKind::DestroyAllObjects, 1.f}};
		Chances.WaveChance = Chances.BossChance = 0.f;
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(Seed);
		return Builder;
	}

	/** Names of the built destructibles' variants, counted. */
	TMap<FName, int32> CountVariants(const ALevelRoomsBuilder& Builder)
	{
		TMap<FName, int32> Counts;
		for (const AArenaPuzzle* Puzzle : Builder.GetPuzzles())
		{
			// None where a reward room's wall is destructible instead (LevelGenerationRules A8).
			if (!Puzzle)
			{
				continue;
			}
			for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				if (const AArenaDestructibleTrigger* Object = Cast<AArenaDestructibleTrigger>(Trigger))
				{
					++Counts.FindOrAdd(Object->GetVariant().Name);
				}
			}
		}
		return Counts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesDestructibleVariantsTest, "TypicalShooter.ArenaPuzzles.Triggers.DestructibleVariants", RunBuildTest::Flags)
bool FArenaPuzzlesDestructibleVariantsTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesDestructibleVariantsTest;
	ShootingTest::FWorldFixture Fixture(true);

	// A variant: mesh, size, durability; a reset restores its durability.
	FArenaDestructibleVariant Barrel = MakeVariant(TEXT("Barrel"));
	Barrel.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(CylinderPath));
	Barrel.Size = FVector(50.0, 50.0, 90.0);
	Barrel.Durability = 40.f;
	AArenaDestructibleTrigger* Object = Fixture.World->SpawnActorDeferred<AArenaDestructibleTrigger>(AArenaDestructibleTrigger::StaticClass(), FTransform::Identity);
	Object->SetVariant(Barrel);
	Object->FinishSpawning(FTransform::Identity);
	TestNotNull(TEXT("The test mesh loads"), Barrel.Mesh.LoadSynchronous());
	TestEqual(TEXT("The variant's mesh"), Object->GetBody()->GetStaticMesh().Get(), Barrel.Mesh.LoadSynchronous());
	TestTrue(TEXT("Scaled to its size"), Object->GetBody()->GetRelativeScale3D().Equals(FVector(0.5, 0.5, 0.9), 0.001));
	TestTrue(TEXT("Standing on the floor"), FMath::IsNearlyEqual(Object->GetBody()->GetRelativeLocation().Z, 45.0, 0.01));
	TestEqual(TEXT("Its durability"), Object->GetDamageReceiver()->MaxDurability, 40.f);
	TestEqual(TEXT("... full"), Object->GetDamageReceiver()->GetDurability(), 40.f);
	Object->ResetTrigger();
	TestEqual(TEXT("Reset: its durability"), Object->GetDamageReceiver()->GetDurability(), 40.f);

	// Replicated with a notify, so clients show the same look.
	const FProperty* Property = AArenaDestructibleTrigger::StaticClass()->FindPropertyByName(TEXT("Variant"));
	TestTrue(TEXT("The variant replicates"), Property && Property->HasAnyPropertyFlags(CPF_Net | CPF_RepNotify));

	// Pick: weights, the style's list over the biome's.
	FRandomStream Random(3);
	const TArray<FArenaDestructibleVariant> Biome = {MakeVariant(TEXT("Crate")), MakeVariant(TEXT("Urn")), MakeVariant(TEXT("Never"), 0.f)};
	TMap<FName, int32> Picked;
	for (int32 Index = 0; Index < 200; ++Index)
	{
		const FArenaDestructibleVariant* Variant = ArenaDestructibleVariants::Pick({}, Biome, Random);
		++Picked.FindOrAdd(Variant ? Variant->Name : NAME_None);
	}
	TestTrue(TEXT("Both weighted variants"), Picked.FindRef(TEXT("Crate")) > 50 && Picked.FindRef(TEXT("Urn")) > 50);
	TestEqual(TEXT("Never the weightless one"), Picked.FindRef(TEXT("Never")), 0);
	const TArray<FArenaDestructibleVariant> StyleList = {MakeVariant(TEXT("Crystal"))};
	const FArenaDestructibleVariant* Styled = ArenaDestructibleVariants::Pick(StyleList, Biome, Random);
	TestEqual(TEXT("The style's list first"), Styled ? Styled->Name : NAME_None, FName(TEXT("Crystal")));
	TestNull(TEXT("No lists: none"), ArenaDestructibleVariants::Pick({}, {}, Random));

	// Built: the biome's variants; the style's where it has them.
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome, nullptr, 4);
	const TMap<FName, int32> FromBiome = CountVariants(*Builder);
	TestTrue(TEXT("Built from the biome's list"), FromBiome.Num() > 0 && !FromBiome.Contains(NAME_None) && !FromBiome.Contains(TEXT("Never")));
	Builder->Destroy();
	ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
	Style->DestructibleVariants = {MakeVariant(TEXT("Crystal"))};
	Builder = Build(*Fixture.World, Biome, Style, 4);
	const TMap<FName, int32> FromStyle = CountVariants(*Builder);
	FString Names;
	for (const TPair<FName, int32>& Entry : FromStyle)
	{
		Names += FString::Printf(TEXT("%s x%d "), *Entry.Key.ToString(), Entry.Value);
	}
	TestTrue(FString::Printf(TEXT("Built from the style's list (%s)"), *Names), FromStyle.Num() == 1 && FromStyle.Contains(TEXT("Crystal")));
	return true;
}

#endif
