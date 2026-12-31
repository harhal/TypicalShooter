// The items of the game that fire a linked weapon from another slot in Play In Editor (ItemUpgrades R52): the stomp jump on landing,
// the nova shield when it overheats.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/WeaponExampleFlow.h"

namespace ItemSlotTriggersFlowTest
{
	struct FShots
	{
		int32 Num = 0;
		int32 Slot = INDEX_NONE;
	};

	/** The item in the slot of Role with a gauss at its weapon port; the area of the slot is open. */
	int32 PutWithGauss(const WeaponExampleFlow::FState& State, const TCHAR* Name, const FGameplayTag& Role)
	{
		const UItemDefinition* Definition = ItemExampleContent::Load(Name);
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		const FItemPort* Port = Build ? Build->Ports.FindByPredicate([](const FItemPort& Each) { return Each.Role == ItemBuildTags::Item_Role_Weapon; }) : nullptr;
		const int32 Slot = State.Inventory->GetOwner()->FindComponentByClass<UItemBuildComponent>()->FindSlot(Role);
		if (!Port || Slot == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		State.Inventory->OpenArea(Slot);
		const FHhAxialCoord Location = State.Inventory->GetSlotLayout()->Slots[Slot].Location;
		return State.Put(Name, Location) && State.Put(TEXT("Gauss"), HexFaces::GetNeighbor(Location, Port->Face)) ? Slot : INDEX_NONE;
	}

	USlotHeatComponent* FindHeat(const WeaponExampleFlow::FState& State)
	{
		return State.Inventory->GetOwner()->FindComponentByClass<USlotHeatComponent>();
	}

	void CountShots(const WeaponExampleFlow::FState& State, const TSharedRef<FShots>& Shots)
	{
		const TWeakObjectPtr<const AActor> Player = State.Inventory->GetOwner();
		State.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Shots, Player](const AActor* Spawned)
		{
			Shots->Num += Spawned->IsA<AShotProjectile>() && Spawned->GetOwner() == Player.Get() ? 1 : 0;
		}));
	}

	void Jump(const TSharedRef<WeaponExampleFlow::FState>& State)
	{
		using namespace WeaponExampleFlow;
		const FKey Key = InputTestKeys::Keyboard(TEXT("IA_Jump"));
		Step(State, [State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.3f);
		Step(State, [State, Key]() { State->SendKey(Key, IE_Released); }, 0.1f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersFlowTest, "TypicalShooter.ItemAbilities.SlotTriggers.ExamplesFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FItemSlotTriggersFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponExampleFlow;
	using namespace ItemSlotTriggersFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	const TSharedRef<FShots> Shots = MakeShared<FShots>();
	Start(*this, State);
	Step(State, [this, State, Shots]()
	{
		CountShots(*State, Shots);
		Shots->Slot = PutWithGauss(*State, TEXT("StompJump"), ItemBuildTags::Item_Role_Jump);
		TestTrue(TEXT("The stomp jump lies in its slot with a gauss"), Shots->Slot != INDEX_NONE);
	}, 0.3f);
	Jump(State);
	Step(State, [this, Shots]() { TestEqual(TEXT("Nothing is fired in the air"), Shots->Num, 0); }, 0.05f);
	Step(State, [this, State, Shots]()
	{
		TestTrue(TEXT("The landing fires the gauss around the player"), Shots->Num > 1);
		USlotHeatComponent* Heat = FindHeat(*State);
		TestTrue(TEXT("... and heats the slot of the jump"), Heat->GetHeat(Shots->Slot) > 0.f);
		Shots->Num = 0;
		Heat->AddHeat(Shots->Slot, Heat->GetRoom(Shots->Slot));
		TestTrue(TEXT("The slot is jammed"), Heat->IsJammed(Shots->Slot));
	}, 1.5f);
	Jump(State);
	Step(State, [this, State, Shots]()
	{
		TestEqual(TEXT("A jammed slot fires nothing"), Shots->Num, 0);
		Shots->Slot = PutWithGauss(*State, TEXT("NovaShield"), ItemBuildTags::Item_Role_Shield);
		TestTrue(TEXT("The nova shield lies in its slot with a gauss"), Shots->Slot != INDEX_NONE);
	}, 1.5f);
	Step(State, [this, State, Shots]()
	{
		USlotHeatComponent* Heat = FindHeat(*State);
		const float Room = Heat->GetRoom(Shots->Slot);
		Heat->AddHeat(Shots->Slot, Room / 2.f);
		TestEqual(TEXT("A hot shield fires nothing"), Shots->Num, 0);
		Heat->AddHeat(Shots->Slot, Room);
		TestTrue(TEXT("An overheated one fires the gauss around the player"), Shots->Num > 1);
	}, 0.3f);
	Finish();
	return true;
}

#endif
