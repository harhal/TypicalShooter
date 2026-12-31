// The first item with a weapon link in Play In Editor (ItemUpgrades R41, R44): the splitter's hit fires the gauss connected to it to
// the sides, the splitter takes their heat; without the gauss it only hits. An overheat (R20a) fires the gauss around the player.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Tests/WeaponExampleFlow.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsSplitterFlowTest, "TypicalShooter.Weapons.SplitterFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeaponsSplitterFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponExampleFlow;
	const UItemDefinition* Splitter = ItemExampleContent::Load(TEXT("Splitter"));
	const FItemBuild_ItemFragment* Build = Splitter ? Splitter->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	const FItemPort* Port = Build ? Build->Ports.FindByPredicate([](const FItemPort& Each) { return Each.Role == ItemBuildTags::Item_Role_Weapon; }) : nullptr;
	if (!TestNotNull(TEXT("The splitter takes a weapon"), Port))
	{
		return false;
	}
	const EHexFace Face = Port->Face;
	const float OwnHeat = Build->FindProperty(ItemBuildTags::Item_Property_HeatPerShot)->Value;
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto HeatNow = [State]
	{
		const USlotHeatComponent* Heat = State->Inventory->GetOwner()->FindComponentByClass<USlotHeatComponent>();
		const UActiveWeaponComponent* Weapons = State->Inventory->GetOwner()->FindComponentByClass<UActiveWeaponComponent>();
		return Heat && Weapons ? Heat->GetHeat(Weapons->GetActiveSlot()) : 0.f;
	};
	Start(*this, State);
	Step(State, [this, State, Face]()
	{
		TestNotNull(TEXT("The splitter lies in the slot"), State->Put(TEXT("Splitter"), State->Slot));
		State->Cell = State->Put(TEXT("Gauss"), HexFaces::GetNeighbor(State->Slot, Face));
		TestTrue(TEXT("The gauss is connected"), State->Cell.IsValid());
	}, 0.3f);
	Fire(State);
	Step(State, [this, State, HeatNow, OwnHeat]()
	{
		TestTrue(TEXT("The shot hits"), State->Target->GetTotalDamageTaken() > 0.f);
		State->SavedBeside = State->Beside->GetTotalDamageTaken();
		TestTrue(TEXT("The gauss fires from there to the sides"), State->SavedBeside > 0.f);
		TestTrue(TEXT("The splitter is hotter than from its own shot"), HeatNow() > OwnHeat);
		State->SavedBehind = State->Target->GetTotalDamageTaken();
		if (State->Cell.IsValid())
		{
			State->Inventory->DestroyItem(State->Cell.Get());
		}
	}, 0.3f);
	Fire(State);
	Step(State, [this, State]()
	{
		TestTrue(TEXT("Alone it still hits"), State->Target->GetTotalDamageTaken() > State->SavedBehind);
		TestEqual(TEXT("... and nothing goes to the sides"), State->Beside->GetTotalDamageTaken(), State->SavedBeside);
	}, 0.6f);

	const auto CountShots = [State]
	{
		int32 Shots = 0;
		for (TActorIterator<AShotProjectile> It(State->World.Get()); It; ++It)
		{
			Shots += It->GetOwner() == State->Controller->GetPawn() ? 1 : 0;
		}
		return Shots;
	};
	Step(State, [this, State, Face, CountShots]()
	{
		State->Put(TEXT("Gauss"), HexFaces::GetNeighbor(State->Slot, Face));
		const APawn* Pawn = State->Controller->GetPawn();
		const int32 Slot = Pawn->FindComponentByClass<UActiveWeaponComponent>()->GetActiveSlot();
		USlotHeatComponent* Heat = Pawn->FindComponentByClass<USlotHeatComponent>();
		Heat->AddHeat(Slot, Heat->GetRoom(Slot));
		TestTrue(TEXT("The slot jams"), Heat->IsJammed(Slot));
		TestEqual(TEXT("... which fires nothing: only hits and overheats do"), CountShots(), 0);
	}, 0.1f);
	const TSharedRef<double> Since = MakeShared<double>(0.0);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Since, CountShots]()
	{
		if (!State->IsReady())
		{
			return true;
		}
		*Since = *Since == 0.0 ? FPlatformTime::Seconds() : *Since;
		const APawn* Pawn = State->Controller->GetPawn();
		USlotHeatComponent* Heat = Pawn->FindComponentByClass<USlotHeatComponent>();
		if (!Heat->PressOverheat(Pawn->FindComponentByClass<UActiveWeaponComponent>()->GetActiveSlot()))
		{
			return !TestTrue(TEXT("The window of the overheat comes"), FPlatformTime::Seconds() - *Since < 15.0);
		}
		TestTrue(TEXT("An overheat fires the gauss around the player"), CountShots() > 1);
		return true;
	}));
	Finish();
	return true;
}

#endif
