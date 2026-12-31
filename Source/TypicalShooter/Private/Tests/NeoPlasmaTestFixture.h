// A loose core of NeoPlasma as authored (BP_NeoPlasmaCore) in a bare world, for its tests.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "AssetCompilingManager.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Enemies/Types/EnemyPlasmaPool.h"
#include "NeoPlasma/NeoPlasmaContainer.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace NeoPlasmaTest
{
	inline TSubclassOf<ANeoPlasmaCore> LoadCoreClass()
	{
		return LoadClass<ANeoPlasmaCore>(nullptr, TEXT("/Game/NeoPlasma/Blueprints/Common/Common/Common/BP_NeoPlasmaCore.BP_NeoPlasmaCore_C"));
	}

	/** Lying on the floor at Location (its middle over it). */
	inline ANeoPlasmaCore* Drop(const ShootingTest::FWorldFixture& F, const FVector& Location, const FVector& Velocity = FVector::ZeroVector, const float DamageScale = 1.f)
	{
		const TSubclassOf<ANeoPlasmaCore> Class = LoadCoreClass();
		const double Lift = Class ? Class.GetDefaultObject()->GetBall()->Bounds.BoxExtent.Z : 0.0;
		return ANeoPlasmaCore::Drop(*F.World, Class, FTransform(Location + FVector(0.0, 0.0, FMath::Max(Lift, 20.0) + 1.0)), Velocity, DamageScale);
	}

	/** The container as authored, standing at Place with so many cores in it. */
	inline ANeoPlasmaContainer* SpawnContainer(UWorld& World, const FTransform& Place, const int32 Cores)
	{
		UClass* Class = LoadClass<ANeoPlasmaContainer>(nullptr, TEXT("/Game/NeoPlasma/Blueprints/Common/Common/Common/BP_NeoPlasmaContainer.BP_NeoPlasmaContainer_C"));
		FAssetCompilingManager::Get().FinishAllCompilation(); // meshes just loaded have no bodies before
		ANeoPlasmaContainer* Container = Class ? World.SpawnActorDeferred<ANeoPlasmaContainer>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
		if (Container)
		{
			Container->Battery.Cores = Cores;
			Container->FinishSpawning(Place);
		}
		return Container;
	}

	/** Something that takes damage and counts it; plasma covers it. */
	inline USimpleDamageReceiverComponent* SpawnVictim(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		AActor* Victim = F.World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Victim);
		Box->SetBoxExtent(FVector(20.0, 20.0, 60.0));
		Box->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
		Victim->SetRootComponent(Box);
		Box->RegisterComponent();
		Box->SetWorldLocation(Location + FVector(0.0, 0.0, 62.0));
		USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Victim);
		Receiver->MaxDurability = 10000.f;
		Receiver->RegisterComponent();
		UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(Victim);
		Asc->RegisterComponent();
		Asc->InitAbilityActorInfo(Victim, Victim);
		return Receiver;
	}

	inline float Lost(const USimpleDamageReceiverComponent& Victim) { return Victim.MaxDurability - Victim.GetDurability(); }

	/** A shot that strikes the core itself. */
	inline void Shoot(const ANeoPlasmaCore& Core, const float Amount = 1.f)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		IShotDamageReceiver::FindOnActor(&Core)->ReceiveShotDamage(Damage, FHitResult(const_cast<ANeoPlasmaCore*>(&Core), Core.GetBall(), Core.GetActorLocation(), FVector::UpVector));
	}

	template <typename T>
	TArray<T*> FindAll(const ShootingTest::FWorldFixture& F)
	{
		TArray<T*> Found;
		for (TActorIterator<T> It(F.World); It; ++It)
		{
			Found.Add(*It);
		}
		return Found;
	}
}

#endif
