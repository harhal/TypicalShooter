// The weapon items of the game (ItemUpgrades R4): each attacks, and what explodes or burns a fuse has the numbers for it.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Grenade/GrenadeProjectile.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Items/ItemDefinition.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemWeaponContentTest, "TypicalShooter.Weapons.Content.EveryWeaponAttacks", ItemBuildFixture::Flags)
bool FItemWeaponContentTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Launchers = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (!Build || !Build->HasRole(ItemBuildTags::Item_Role_Weapon))
		{
			continue;
		}
		const FString Name = Definition->GetName();
		const TSubclassOf<UItemAttackAbility> Attack(Build->Ability.Get());
		if (!TestTrue(Name + TEXT(" has an attack"), Attack != nullptr))
		{
			continue;
		}
		const FItemBuildValues Values = SolveFrom({ { FHhAxialCoord(0, 0), 0, Build } })[0];
		const FShotExplosion Explosion = ItemAttackStats::ResolveExplosion(Values, Attack.GetDefaultObject()->Explosion);
		TestTrue(Name + TEXT(" hurts"), ItemAttackStats::Resolve(Values).Damage.HasDamage() || Explosion.Damage.HasDamage());
		TestTrue(Name + TEXT(": explosion damage needs a radius and a behaviour"), !Explosion.Damage.HasDamage() || Explosion.CanExplode());

		const FItemProjectile* Replacement = Values.FindReplacement<FItemProjectile>();
		const UClass* Projectile = Replacement ? Replacement->ProjectileClass : Attack.GetDefaultObject()->ProjectileClass;
		if (Projectile && Projectile->IsChildOf<AGrenadeProjectile>())
		{
			++Launchers;
			TestTrue(Name + TEXT(": a grenade explodes after its fuse"),
				Explosion.CanExplode() && Values.Get(ItemBuildTags::Item_Property_FuseTime) > 0.f);
		}
	}
	TestTrue(TEXT("The game has a grenade launcher"), Launchers > 0);
	return true;
}

#endif
