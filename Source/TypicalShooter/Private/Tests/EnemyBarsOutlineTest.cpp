// The outline of a stunned body (push and stun R20, R20b, R20c): every seen part of it is marked for the post process while it is
// stunned, blinks with the bar, the boss's as everyone's; the player's post process knows the mark.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Components/ShapeComponent.h"
#include "Engine/Blueprint.h"
#include "Materials/MaterialInterface.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "Tests/PushTestHits.h"

namespace EnemyBarsOutlineTest
{
	/** All of Actor's seen parts carry the mark, or none does; unset when they differ. */
	TOptional<bool> IsOutlined(const AActor& Actor)
	{
		int32 Parts = 0;
		int32 Marked = 0;
		Actor.ForEachComponent<UPrimitiveComponent>(false, [&Parts, &Marked](const UPrimitiveComponent* Part)
		{
			if (!Part->IsA<UShapeComponent>())
			{
				++Parts;
				Marked += Part->bRenderCustomDepth && Part->CustomDepthStencilValue == UCombatHudSettings::Get().StunnedStencil ? 1 : 0;
			}
		});
		return Parts > 0 && (Marked == 0 || Marked == Parts) ? TOptional<bool>(Marked > 0) : TOptional<bool>();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsOutlineTest, "TypicalShooter.CombatHud.EnemyBars.StunnedOutline", ShootingTest::Flags)
bool FEnemyBarsOutlineTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBarsOutlineTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(2000.0, 0.0, 0.0));
	FPushableSettings& Type = Enemy->GetPushable()->Settings;
	Type.StunThreshold = 400.f;
	Type.StunDuration = 2.f;
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.1f);
	for (AEnemyCharacter* Each : TArray<AEnemyCharacter*>{Enemy, Boss})
	{
		const FString Name = Each->GetClass()->GetName();
		PushTest::HitWithStun(*Each, 0.5f);
		F.Tick(0.05f);
		TestTrue(Name + TEXT(": none while it builds up"), IsOutlined(*Each) == TOptional<bool>(false));
		PushTest::Stun(*Each);
		TestTrue(Name + TEXT(": stunned, the whole body is outlined"), IsOutlined(*Each) == TOptional<bool>(true));

		bool bWithTheBar = true;
		int32 Changes = 0;
		const FHudStun& Stun = Each->GetPushable()->GetHudStun();
		for (bool bBefore = true; Stun.IsStunned(ServerClock::Now(F.World)); )
		{
			F.Tick(0.02f, 0.02f);
			const bool bLit = Stun.IsLit(ServerClock::Now(F.World), EnemyBarsTest::Look());
			bWithTheBar &= IsOutlined(*Each) == TOptional<bool>(bLit);
			Changes += bLit != bBefore ? 1 : 0;
			bBefore = bLit;
		}
		TestTrue(Name + TEXT(": blinks with the bar before the end"), bWithTheBar && Changes > 2);
		TestTrue(Name + TEXT(": guarded, none"), IsOutlined(*Each) == TOptional<bool>(false));
	}
	TestTrue(TEXT("Stunned again"), Enemy->GetPushable()->StunAtOnce() && IsOutlined(*Enemy) == TOptional<bool>(true));
	Enemy->GetHealth()->Lose(2.f * Enemy->GetHealth()->GetMaxHealth());
	TestTrue(TEXT("Dead: none"), IsOutlined(*Enemy) == TOptional<bool>(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsOutlineMaterialTest, "TypicalShooter.CombatHud.EnemyBars.OutlineMaterial", ShootingTest::Flags)
bool FEnemyBarsOutlineMaterialTest::RunTest(const FString& Parameters)
{
	const UClass* Player = LoadClass<AActor>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
	if (!TestNotNull(TEXT("The player"), Player))
	{
		return false;
	}
	bool bKnown = false;
	AActor::ForEachComponentOfActorClassDefault<UCameraComponent>(Player->GetDefaultObject<AActor>()->GetClass(), [&bKnown](const UCameraComponent* Camera)
	{
		for (const FWeightedBlendable& Each : Camera->PostProcessSettings.WeightedBlendables.Array)
		{
			const UMaterialInterface* Material = Cast<UMaterialInterface>(Each.Object);
			float Stencil = 0.f;
			bKnown |= Each.Weight > 0.f && Material && Material->GetScalarParameterValue(TEXT("StunnedStencil"), Stencil)
				&& FMath::RoundToInt32(Stencil) == UCombatHudSettings::Get().StunnedStencil;
		}
		return true;
	});
	TestTrue(TEXT("The player's post process outlines what is marked as stunned"), bKnown);
	return true;
}

#endif
