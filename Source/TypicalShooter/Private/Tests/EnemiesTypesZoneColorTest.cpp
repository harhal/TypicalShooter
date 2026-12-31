// Tests for the colours of the circles on the floor (Docs/Features/CasterBody.md R14): the caster's mark and fire are in the
// caster's own colour; the summoner's circle hurts nobody and is not in the colour of that fire. It is in the summoner's own,
// acid pink (Docs/Features/SummonerBody.md R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Enemies/Abilities/EnemyMarkAbility.h"
#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemySummoner.h"
#include "LevelGen/LevelThemeSettings.h"
#include "Materials/MaterialInterface.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesTypesZoneColorTest
{
	FLinearColor Painted(const AEnemyHazardZone& Zone, const FName Parameter)
	{
		FLinearColor Color = FLinearColor::Black;
		const UMaterialInterface* Material = Zone.GetCircle() ? Zone.GetCircle()->GetMaterial(0) : nullptr;
		return Material && Material->GetVectorParameterValue(Parameter, Color) ? Color : FLinearColor::Black;
	}

	FLinearColor Glow(const AEnemyHazardZone& Zone)
	{
		return Painted(Zone, ULevelThemeSettings::Get().EmissiveParameter);
	}

	/** Degrees between the hues of the circle and of Color, for its surface and its glow, whichever is further. */
	float HueOff(const AEnemyHazardZone& Zone, const FLinearColor& Color)
	{
		const float Hue = EnemyLooks::Hue(Color);
		return FMath::Max(EnemyLooks::HueDistance(EnemyLooks::Hue(Painted(Zone, ULevelThemeSettings::Get().AccentParameter)), Hue),
			EnemyLooks::HueDistance(EnemyLooks::Hue(Glow(Zone)), Hue));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesZoneColorTest, "TypicalShooter.Enemies.Types.Caster.ZoneColor", ShootingTest::Flags)
bool FEnemiesTypesZoneColorTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesZoneColorTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCaster* Caster = RockedEnemies::Spawn<AEnemyCaster>(F, EnemyTypesTestContent::Caster);
	const AEnemySummoner* Summoner = RockedEnemies::Spawn<AEnemySummoner>(F, EnemyTypesTestContent::Summoner, FVector(0.f, 1000.f, 0.f));
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	const FLinearColor Own = Caster->GetLook()->Look.Accent;
	Caster->GetAbilities()->Use(EnemyTags::Ability_Mark, Target);
	Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
	F.Tick(0.1f);

	const UEnemyMarkAbility* Mark = TestEnemies::Ability<UEnemyMarkAbility>(*Caster, EnemyTags::Ability_Mark);
	const TWeakObjectPtr<AEnemyHazardZone> Zone = Mark->GetZone();
	const TWeakObjectPtr<AEnemyHazardZone> Circle = TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->GetCircle();
	if (!TestTrue(TEXT("A mark and a ritual circle"), Zone.IsValid() && Circle.IsValid()))
	{
		return false;
	}
	TestTrue(FString::Printf(TEXT("The mark is in the caster's colour (%.0f deg off)"), HueOff(*Zone, Own)), HueOff(*Zone, Own) < 5.f);
	TestTrue(FString::Printf(TEXT("The summoner's harmless circle is not (%.0f deg off)"), HueOff(*Circle, Own)), HueOff(*Circle, Own) > 45.f);
	const float MarkGlow = Glow(*Zone).GetLuminance();
	F.Tick(Mark->MarkDelay);
	if (!TestTrue(TEXT("Burning"), Zone.IsValid() && Zone->IsBurning()))
	{
		return false;
	}
	TestTrue(FString::Printf(TEXT("... in the same colour (%.0f deg off)"), HueOff(*Zone, Own)), HueOff(*Zone, Own) < 5.f);
	TestTrue(TEXT("... brighter than the mark"), Glow(*Zone).GetLuminance() > 2.f * MarkGlow);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCircleColorTest, "TypicalShooter.Enemies.Types.Summoner.CircleColor", ShootingTest::Flags)
bool FEnemiesTypesCircleColorTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesZoneColorTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemySummoner* Summoner = RockedEnemies::Spawn<AEnemySummoner>(F, EnemyTypesTestContent::Summoner);
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
	F.Tick(0.1f);
	const TWeakObjectPtr<AEnemyHazardZone> Circle = TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->GetCircle();
	if (!TestTrue(TEXT("A ritual circle"), Circle.IsValid()))
	{
		return false;
	}
	const FLinearColor Own = Summoner->GetLook()->Look.Accent;
	TestTrue(FString::Printf(TEXT("The circle is in the summoner's colour (%.0f deg off)"), HueOff(*Circle, Own)), HueOff(*Circle, Own) < 5.f);
	return true;
}

#endif
