// Tests for UEnemyCoverSubsystem (enemy tactics R7): the arena covers' spots, one enemy per spot, broken / destroyed
// covers lose their spots and their holders' reservations.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "Engine/HitResult.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "TileTestContent.h"

namespace EnemiesCoverRegistryTest
{
	ALevelCover* SpawnCover(const ShootingTest::FWorldFixture& F, const FVector& Location, const ELevelCoverKind Kind)
	{
		const FTransform Transform(FRotator::ZeroRotator, Location);
		ALevelCover* Cover = F.World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
		Cover->SetKind(Kind);
		Cover->FinishSpawning(Transform);
		return Cover;
	}

	void Break(ALevelCover* Cover)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10000.f);
		Cover->GetDamageReceiver()->ReceiveShotDamage(Damage, FHitResult());
	}

	int32 SpotsOf(UEnemyCoverSubsystem& Registry, const ALevelCover* Cover, const AActor* Requester = nullptr)
	{
		return Registry.GetFreeSpots(Requester).FilterByPredicate(
			[Cover](const FEnemyCoverCandidate& Candidate) { return Candidate.Handle.Cover.Get() == Cover; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverRegistryCollectTest, "TypicalShooter.Enemies.Cover.Registry.CollectsCovers", ShootingTest::Flags)
bool FEnemiesCoverRegistryCollectTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverRegistryTest;
	const ShootingTest::FWorldFixture F(true);
	ALevelCover* Half = SpawnCover(F, FVector(500.f, 0.f, 0.f), ELevelCoverKind::Half);
	UEnemyCoverSubsystem* Registry = F.World->GetSubsystem<UEnemyCoverSubsystem>();
	if (!TestNotNull(TEXT("Registry in a game world"), Registry))
	{
		return false;
	}
	const FEnemyCoverSpotSettings& Settings = Registry->GetSpotSettings();
	TestEqual(TEXT("All spots of a cover placed before"), SpotsOf(*Registry, Half), EnemyCoverSpots::FromCover(*Half, Settings).Num());

	ALevelCover* Pillar = SpawnCover(F, FVector(-500.f, 0.f, 0.f), ELevelCoverKind::Pillar);
	TestEqual(TEXT("A cover spawned later (level rebuild) too"), SpotsOf(*Registry, Pillar), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverRegistryReserveTest, "TypicalShooter.Enemies.Cover.Registry.Reserve", ShootingTest::Flags)
bool FEnemiesCoverRegistryReserveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverRegistryTest;
	const ShootingTest::FWorldFixture F(true);
	ALevelCover* Pillar = SpawnCover(F, FVector::ZeroVector, ELevelCoverKind::Pillar);
	AActor* A = F.World->SpawnActor<AActor>();
	AActor* B = F.World->SpawnActor<AActor>();
	UEnemyCoverSubsystem* Registry = F.World->GetSubsystem<UEnemyCoverSubsystem>();
	const TArray<FEnemyCoverCandidate> Spots = Registry->GetFreeSpots(A);
	if (!TestEqual(TEXT("Four pillar spots"), Spots.Num(), 4))
	{
		return false;
	}
	TestTrue(TEXT("A takes the first"), Registry->Reserve(Spots[0].Handle, A));
	TestFalse(TEXT("B cannot take it"), Registry->Reserve(Spots[0].Handle, B));
	TestEqual(TEXT("B sees three free spots"), SpotsOf(*Registry, Pillar, B), 3);
	TestEqual(TEXT("A still sees its own one"), SpotsOf(*Registry, Pillar, A), 4);
	TestTrue(TEXT("A's reservation"), Registry->GetReservation(A).IsSet() && Registry->GetReservation(A)->Index == Spots[0].Handle.Index);

	TestTrue(TEXT("A moves to another"), Registry->Reserve(Spots[1].Handle, A));
	TestTrue(TEXT("... the first is free again"), Registry->Reserve(Spots[0].Handle, B));
	Registry->Release(B);
	TestFalse(TEXT("Released"), Registry->GetReservation(B).IsSet());

	A->Destroy();
	TestEqual(TEXT("A destroyed: its spot is free"), SpotsOf(*Registry, Pillar, B), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverRegistryBrokenTest, "TypicalShooter.Enemies.Cover.Registry.BrokenCover", ShootingTest::Flags)
bool FEnemiesCoverRegistryBrokenTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverRegistryTest;
	const ShootingTest::FWorldFixture F(true);
	ALevelCover* Breakable = SpawnCover(F, FVector::ZeroVector, ELevelCoverKind::DestructibleFull);
	ALevelCover* Other = SpawnCover(F, FVector(1000.f, 0.f, 0.f), ELevelCoverKind::Pillar);
	AActor* A = F.World->SpawnActor<AActor>();
	AActor* B = F.World->SpawnActor<AActor>();
	UEnemyCoverSubsystem* Registry = F.World->GetSubsystem<UEnemyCoverSubsystem>();
	const TArray<FEnemyCoverCandidate> Spots = Registry->GetFreeSpots(A);
	const FEnemyCoverCandidate* OnBreakable = Spots.FindByPredicate(
		[Breakable](const FEnemyCoverCandidate& Candidate) { return Candidate.Handle.Cover.Get() == Breakable; });
	if (!TestNotNull(TEXT("A spot on the breakable cover"), OnBreakable) || !TestTrue(TEXT("Reserved"), Registry->Reserve(OnBreakable->Handle, A)))
	{
		return false;
	}
	TestTrue(TEXT("Valid while standing"), Registry->IsReservationValid(A));

	Break(Breakable);
	TestFalse(TEXT("Broken: the holder's reservation is gone"), Registry->IsReservationValid(A));
	TestEqual(TEXT("Broken: no spots"), SpotsOf(*Registry, Breakable, A), 0);

	const FEnemyCoverCandidate OnOther = Registry->GetFreeSpots(B)[0];
	TestTrue(TEXT("Reserved on the other"), Registry->Reserve(OnOther.Handle, B));
	Other->Destroy();
	TestFalse(TEXT("Destroyed cover: reservation gone"), Registry->IsReservationValid(B));
	TestEqual(TEXT("No spots left"), Registry->GetFreeSpots(B).Num(), 0);
	TestFalse(TEXT("A spot of a destroyed cover cannot be reserved"), Registry->Reserve(OnOther.Handle, B));
	return true;
}

#endif
