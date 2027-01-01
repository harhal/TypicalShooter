// The weapons and the ammo of the game push and stun (push and stun R14, "Источники"): rules of the hand-edited items, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Hex/HexFaces.h"
#include "Loot/LootTable.h"
#include "Loot/LootVarietyFragment.h"
#include "Push/PushMeter.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Push/StunMeter.h"
#include "Shooting/AttackTypes.h"
#include "Tests/ItemExampleContent.h"
#include "Tests/PushEnemyTypes.h"

namespace PushWeaponContentTest
{
	using namespace ItemBuildFixture;

	const FItemBuild_ItemFragment* GetBuild(const TCHAR* Name)
	{
		const UItemDefinition* Item = ItemExampleContent::Load(Name);
		return Item ? Item->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	}

	/** All port layouts the weapon may have. */
	TArray<FItemBuild_ItemFragment> GetVariants(const TCHAR* Name)
	{
		const FItemBuild_ItemFragment* Own = GetBuild(Name);
		TArray<FItemBuild_ItemFragment> Variants;
		if (!Own)
		{
			return Variants;
		}
		Variants.Add(*Own);
		const FLootVariety_ItemFragment* Variety = ItemExampleContent::Load(Name)->Manifest.GetFragmentOfType<FLootVariety_ItemFragment>();
		for (const FLootPortLayout& Layout : Variety ? Variety->PortLayouts : TArray<FLootPortLayout>())
		{
			Variants.Add_GetRef(*Own).Ports = Layout.Ports;
		}
		return Variants;
	}

	FItemBuildValues SolveWith(const FItemBuild_ItemFragment& Weapon, const FItemBuild_ItemFragment& Ammo)
	{
		const FItemPort* Port = Weapon.Ports.FindByPredicate([](const FItemPort& Each) { return Each.Role == Role(TEXT("Ammo")); });
		const FHhAxialCoord Beside = Port ? HexFaces::GetNeighbor(FHhAxialCoord(0, 0), Port->GetFace(0)) : FHhAxialCoord(5, 5);
		return SolveFrom({ { FHhAxialCoord(0, 0), 0, &Weapon }, { Beside, 0, &Ammo } })[0];
	}

	/** Seconds of holding the trigger until Target is stunned by hits alone; unset if the weapon overheats first. */
	TOptional<double> TimeToStun(const FItemBuildValues& Weapon, const FPushableSettings& Target)
	{
		const FPushRules& Rules = GetDefault<UPushSettings>()->Rules;
		const FHitPush Hit = ItemAttackStats::ResolvePush(Weapon);
		const double Interval = ItemAttackStats::Resolve(Weapon).BurstInterval;
		FPushMeter Push;
		FStunMeter Stun;
		float Heat = 0.f;
		for (double Time = 0.0; Heat < Weapon.Get(ItemBuildTags::Item_Property_MaxHeat); Time += Interval)
		{
			if (Stun.Add(Hit.Stun + Push.Add(Hit.Push, Time, Target, Rules).ToStun, Time, Target, Rules))
			{
				return Time;
			}
			Heat += Weapon.Get(ItemBuildTags::Item_Property_HeatPerShot) - Interval * Weapon.Get(ItemBuildTags::Item_Property_Cooling);
		}
		return {};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushWeaponContentTest, "TypicalShooter.Push.Content.WeaponsAndAmmo", ItemBuildFixture::Flags)
bool FPushWeaponContentTest::RunTest(const FString& Parameters)
{
	using namespace PushWeaponContentTest;
	const FItemBuild_ItemFragment* Ammo = GetBuild(TEXT("StunRounds"));
	const FItemBuild_ItemFragment* Rockets = GetBuild(TEXT("Rockets"));
	if (!TestTrue(TEXT("There is ammo that stuns"), Ammo && Ammo->HasRole(Role(TEXT("Ammo")))) || !TestNotNull(TEXT("... and rockets"), Rockets))
	{
		return false;
	}
	const FItemBuildValues Pistol = SolveFrom({ { FHhAxialCoord(0, 0), 0, GetBuild(TEXT("Pistol")) } })[0];
	TestFalse(TEXT("The starting pistol alone neither pushes nor stuns"), ItemAttackStats::ResolvePush(Pistol).IsSet());
	TestTrue(TEXT("A shot of the gauss pushes"), SolveFrom({ { FHhAxialCoord(0, 0), 0, GetBuild(TEXT("Gauss")) } })[0].Get(ItemBuildTags::Item_Property_Push) > 0.f);
	TestTrue(TEXT("The blast of a grenade pushes"), SolveFrom({ { FHhAxialCoord(0, 0), 0, GetBuild(TEXT("GrenadeLauncher")) } })[0].Get(ItemBuildTags::Item_Property_ExplosionPush) > 0.f);
	TestTrue(TEXT("... and that of the rockets"), Rockets->Contributions.ContainsByPredicate([](const FItemUpgradeContribution& Given)
	{
		return Given.Changes.ContainsByPredicate([](const FItemPropertyChange& Each) { return Each.Property == ItemBuildTags::Item_Property_ExplosionPush && Each.Value > 0.f; });
	}));
	TestTrue(TEXT("The gauss has a place for it"), GetBuild(TEXT("Gauss"))->FindProperty(ItemBuildTags::Item_Property_ExplosionPush) != nullptr);

	const TArray<const AEnemyCharacter*> Enemies = PushTest::LoadEnemies();
	for (const TCHAR* Name : {TEXT("Pistol"), TEXT("Gauss"), TEXT("GrenadeLauncher")})
	{
		for (const FItemBuild_ItemFragment& Variant : GetVariants(Name))
		{
			const FItemBuildValues Built = SolveWith(Variant, *Ammo);
			const bool bExplodes = Built.Get(ItemBuildTags::Item_Property_ExplosionRadius) > 0.f;
			TestTrue(FString(Name) + TEXT(" stuns with the ammo, however its ports lie"),
				Built.Get(bExplodes ? ItemBuildTags::Item_Property_ExplosionStun : ItemBuildTags::Item_Property_Stun) > 0.f);
			for (const AEnemyCharacter* Enemy : bExplodes ? TArray<const AEnemyCharacter*>() : Enemies)
			{
				const FPushableSettings& Type = Enemy->GetPushable()->Settings;
				const TOptional<double> Time = TimeToStun(Built, Type);
				TestTrue(FString::Printf(TEXT("%s stuns %s before it overheats"), Name, *Enemy->GetClass()->GetName()), Time.IsSet());
				AddInfo(FString::Printf(TEXT("%s, %s: %.2f s"), Name, *Enemy->GetClass()->GetName(), Time.Get(-1.0)));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushAmmoIsFoundTest, "TypicalShooter.Push.Content.StunAmmoIsFound", ItemBuildFixture::Flags)
bool FPushAmmoIsFoundTest::RunTest(const FString& Parameters)
{
	const UItemDefinition* Ammo = ItemExampleContent::Load(TEXT("StunRounds"));
	const UItemDefinition* Rockets = ItemExampleContent::Load(TEXT("Rockets"));
	TArray<FAssetData> Tables;
	IAssetRegistry::GetChecked().GetAssetsByClass(ULootTable::StaticClass()->GetClassPathName(), Tables);
	int32 Found = 0;
	for (const FAssetData& Asset : Tables)
	{
		const ULootTable* Table = CastChecked<ULootTable>(Asset.GetAsset());
		const auto Gives = [Table](const UItemDefinition* Item) { return Table->Items.ContainsByPredicate([Item](const FLootItemEntry& Each) { return Each.Item == Item && Each.Weight > 0.f; }); };
		if (Gives(Rockets))
		{
			++Found;
			TestTrue(Table->GetName() + TEXT(" gives it beside the rockets"), Ammo && Gives(Ammo));
		}
	}
	TestTrue(TEXT("Some tables do"), Found > 0);
	return true;
}

#endif
