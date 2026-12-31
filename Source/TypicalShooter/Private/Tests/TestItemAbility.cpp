#include "Tests/TestItemAbility.h"

#include "ItemBuild/ItemBuildTags.h"
#include "Tests/TestShooting.h"

namespace TestItemTags
{
	UE_DEFINE_GAMEPLAY_TAG(State, "Test.Item.State");
}

void UTestItemAttackAbility::OnTrigger_Implementation(const FItemTrigger& Trigger)
{
	Triggers.Add(Trigger);
	for (UInventoryItem* Weapon : GetUpgrades(ItemBuildTags::Item_Role_Weapon))
	{
		const int32 Shots = FireLinked(Weapon, Trigger.Location, GetDirectionsAround(Trigger.Normal, LinkedShotsPerHit), Trigger.Target);
		AddHeat(Shots * GetUpgradeProperty(Weapon, ItemBuildTags::Item_Property_HeatPerShot));
	}
}

UTestItemAttackAbility::UTestItemAttackAbility()
{
	ProjectileClass = ATestShotProjectile::StaticClass();
	FRadialDamageExplosion Even;
	Even.EdgeDamageShare = 1.f;
	Explosion = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Even);
}
