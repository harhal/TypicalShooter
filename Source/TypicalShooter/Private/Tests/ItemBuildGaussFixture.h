// The design's example for TypicalShooter.ItemBuild.* tests: gauss, battery, radiator, rockets (ItemUpgrades, "Пример").

#pragma once

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildFixture
{
	struct FGaussItems
	{
		FItem Gauss{ TEXT("Weapon"), { Port(EHexFace::TopLeft, TEXT("Power")), Port(EHexFace::BottomLeft, TEXT("Radiator")), Port(EHexFace::Right, TEXT("Ammo")) } };
		FItem Battery{ TEXT("Power"), {} };
		FItem Radiator{ TEXT("Radiator"), {} };
		FItem Rockets{ TEXT("Ammo"), { Port(EHexFace::Right, TEXT("Power")) } };

		FGaussItems()
		{
			Gauss.Own(TEXT("Power"), 100.f);
			Gauss.Own(TEXT("Damage"), 10.f);
			Gauss.Own(TEXT("ExplosionDamage"), 0.f);
			Gauss.Own(TEXT("HeatPerShot"), 10.f);
			Gauss.Own(TEXT("MaxHeat"), 100.f);
			Gauss.Own(TEXT("Cooling"), 15.f);
			Gauss.Build.Traits.AddTag(Trait(TEXT("Piercing")));

			Battery.Give(TEXT("Power"), 100.f);
			Radiator.Give(TEXT("Cooling"), 15.f);

			Rockets.Own(TEXT("Power"), 100.f, true);
			FItemContribution& Powered = Rockets.Give(TEXT("ExplosionDamage"), 100.f);
			Powered.Conditions = { AtLeast(TEXT("Power"), 300.f) };
			Powered.Changes.Add(Change(TEXT("HeatPerShot"), 10.f));
			Powered.DisabledTraits.AddTag(Trait(TEXT("Piercing")));
		}
	};
}

#endif
