#include "Tests/TestItemAbility.h"

#include "Tests/TestShooting.h"

namespace TestItemTags
{
	UE_DEFINE_GAMEPLAY_TAG(State, "Test.Item.State");
}

UTestItemAttackAbility::UTestItemAttackAbility()
{
	ProjectileClass = ATestShotProjectile::StaticClass();
	FRadialDamageExplosion Even;
	Even.EdgeDamageShare = 1.f;
	Explosion = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Even);
}
