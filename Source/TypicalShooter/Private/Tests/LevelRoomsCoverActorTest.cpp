// Tests for ALevelCover in a bare world (LevelStructures R3, R5): heights by kind (half cover stands full height until
// crouching exists, TileOccupancy R6), a hexagonal pillar, destructible cover breaks for good at zero durability, the
// rest shrugs damage off.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Components/StaticMeshComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "LevelGen/Rooms/LevelCover.h"

namespace LevelRoomsCoverActorTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ALevelCover* SpawnCover(UWorld& World, const ELevelCoverKind Kind, const FVector& Location)
	{
		const FTransform Transform(Location);
		ALevelCover* Cover = World.SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
		Cover->SetKind(Kind);
		Cover->FinishSpawning(Transform);
		return Cover;
	}

	void Hit(AActor& Actor, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		IShotDamageReceiver::FindOnActor(&Actor)->ReceiveShotDamage(Damage, FHitResult());
	}

	/** A sight line across the cover (along X) at Height above its floor. */
	bool IsSightBlocked(const UWorld& World, const ALevelCover& Cover, const float Height)
	{
		const FVector Base = Cover.GetActorLocation() + FVector(0.f, 0.f, Height);
		FHitResult Result;
		return World.LineTraceSingleByChannel(Result, Base - FVector(300.f, 0.f, 0.f), Base + FVector(300.f, 0.f, 0.f), ECC_Visibility);
	}

	/** A sight line through Offset from the cover's centre (at head height) along Dir. */
	bool IsLineBlocked(const UWorld& World, const ALevelCover& Cover, const FVector2D& Offset, const FVector2D& Dir)
	{
		const FVector Through = Cover.GetActorLocation() + FVector(Offset, 170.f);
		const FVector Along = FVector(Dir.GetSafeNormal(), 0.f) * 300.f;
		FHitResult Result;
		return World.LineTraceSingleByChannel(Result, Through - Along, Through + Along, ECC_Visibility);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverActorTest, "TypicalShooter.LevelRooms.Cover.Destructible", LevelRoomsCoverActorTest::Flags)
bool FLevelRoomsCoverActorTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverActorTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelCover* Full = SpawnCover(World, ELevelCoverKind::Full, FVector(0.f, 0.f, 0.f));
	ALevelCover* Half = SpawnCover(World, ELevelCoverKind::Half, FVector(0.f, 1000.f, 0.f));
	ALevelCover* Pillar = SpawnCover(World, ELevelCoverKind::Pillar, FVector(0.f, 2000.f, 0.f));
	ALevelCover* Breakable = SpawnCover(World, ELevelCoverKind::DestructibleHalf, FVector(0.f, 3000.f, 0.f));
	ALevelCover* BreakableFull = SpawnCover(World, ELevelCoverKind::DestructibleFull, FVector(0.f, 4000.f, 0.f));
	TestTrue(TEXT("Cover replicates"), Full->GetIsReplicated());
	TestTrue(TEXT("Full cover is taller than a pawn"), Full->GetHeight() >= 200.f);
	TestEqual(TEXT("Half cover stands full height (no crouching yet)"), Half->GetHeight(), Full->GetHeight());
	TestFalse(TEXT("so it is no low cover"), Half->IsLow());
	TestEqual(TEXT("A destructible half cover as high as a half cover"), Breakable->GetHeight(), Half->GetHeight());
	TestEqual(TEXT("A destructible full cover as high as a full one"), BreakableFull->GetHeight(), Full->GetHeight());
	TestTrue(TEXT("A pillar reaches the ceiling"), Pillar->GetHeight() >= Pillar->PillarHeight - 1.f);

	TestTrue(TEXT("Full cover blocks sight at head height"), IsSightBlocked(World, *Full, 170.f));
	TestTrue(TEXT("Half cover blocks sight low"), IsSightBlocked(World, *Half, 60.f));
	TestTrue(TEXT("and at head height"), IsSightBlocked(World, *Half, 170.f));
	TestTrue(TEXT("A pillar blocks sight"), IsSightBlocked(World, *Pillar, 170.f));

	// A hexagonal pillar 160 / 1.5 across the flats (flats facing X): a vertex reaches past the flats along Y, a square's
	// corner would not be cut off.
	const float Apothem = Pillar->PillarSize * 0.5f;
	TestTrue(TEXT("Blocks a line beyond its flats, at its vertex"), IsLineBlocked(World, *Pillar, FVector2D(0.f, Apothem * 1.1f), FVector2D(1.f, 0.f)));
	TestFalse(TEXT("Not beyond the vertex"), IsLineBlocked(World, *Pillar, FVector2D(0.f, Apothem * 1.2f), FVector2D(1.f, 0.f)));
	TestFalse(TEXT("A square's corner is cut off"), IsLineBlocked(World, *Pillar, FVector2D(Apothem * 0.92f, Apothem * 0.92f), FVector2D(1.f, -1.f)));

	Hit(*Full, 100000.f);
	Hit(*Pillar, 100000.f);
	TestFalse(TEXT("Plain cover does not break"), Full->IsBroken() || Pillar->IsBroken());
	TestTrue(TEXT("and still blocks"), IsSightBlocked(World, *Full, 170.f));

	const float Durability = Breakable->GetDamageReceiver()->MaxDurability;
	TestTrue(TEXT("Destructible cover has durability"), Durability > 0.f);
	Hit(*Breakable, Durability * 0.5f);
	TestFalse(TEXT("Stands after some damage"), Breakable->IsBroken());
	TestTrue(TEXT("and blocks"), IsSightBlocked(World, *Breakable, 60.f));
	Hit(*Breakable, Durability);
	TestTrue(TEXT("Breaks at zero durability"), Breakable->IsBroken());
	TestFalse(TEXT("A broken cover blocks nothing"), IsSightBlocked(World, *Breakable, 60.f));
	TestFalse(TEXT("A broken cover is hidden"), TileTestContent::GetBody(*Breakable)->IsVisible());
	Hit(*BreakableFull, BreakableFull->GetDamageReceiver()->MaxDurability);
	TestTrue(TEXT("A destructible full cover breaks too"), BreakableFull->IsBroken() && !IsSightBlocked(World, *BreakableFull, 170.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverSmashTest, "TypicalShooter.LevelRooms.Cover.Smash", LevelRoomsCoverActorTest::Flags)
bool FLevelRoomsCoverSmashTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverActorTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	double Y = 0.0;
	for (const ELevelCoverKind Kind : TEnumRange<ELevelCoverKind>())
	{
		ALevelCover* Cover = SpawnCover(World, Kind, FVector(0.0, Y, 0.0));
		Y += 1000.0;
		const FString What = UEnum::GetValueAsString(Kind);
		const bool bBreaks = Kind != ELevelCoverKind::Pillar;
		TestEqual(What + TEXT(": a heavy blow breaks it, only a pillar stands"), Cover->Smash(), bBreaks);
		TestEqual(What + TEXT(": broken"), Cover->IsBroken(), bBreaks);
		TestEqual(What + TEXT(": in the way"), IsSightBlocked(World, *Cover, 170.f), !bBreaks);
		TestFalse(What + TEXT(": not twice"), Cover->Smash());
	}
	return true;
}

#endif
