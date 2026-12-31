// The overheat of a client (ItemUpgrades R20a): its own machine says whether the press was in the window, the server believes it.
// A listen server PIE with a client; the play settings are switched for the test and restored afterwards.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shooting/AttackInputComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"
#include "Weapons/ActiveWeaponComponent.h"

namespace WeaponsOverheatClientFlowTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		double StepStarted = 0.0;
		bool bFailed = false;

		/** The client's pawn, on the client or on the server. */
		static const APawn* FindPawn(const ENetMode NetMode)
		{
			UWorld* World = NetPIETest::FindWorld(NetMode);
			if (!World)
			{
				return nullptr;
			}
			for (const ATypicalShooterCharacter* Pawn : TActorRange<ATypicalShooterCharacter>(World))
			{
				if (Pawn->GetController() && Pawn->IsLocallyControlled() == (NetMode == NM_Client))
				{
					return Pawn;
				}
			}
			return nullptr;
		}

		static USlotHeatComponent* FindHeat(const ENetMode NetMode)
		{
			const APawn* Pawn = FindPawn(NetMode);
			return Pawn ? Pawn->FindComponentByClass<USlotHeatComponent>() : nullptr;
		}

		static int32 GetSlot(const ENetMode NetMode)
		{
			const APawn* Pawn = FindPawn(NetMode);
			return Pawn ? Pawn->FindComponentByClass<UActiveWeaponComponent>()->GetActiveSlot() : INDEX_NONE;
		}
	};

	/** Polls Done; fails with What after 20 s. */
	void WaitFor(FAutomationTestBase& Test, const TSharedRef<FState>& State, const FString& What, TFunction<bool()> Done)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State, What, Done = MoveTemp(Done)]()
		{
			State->StepStarted = State->StepStarted == 0.0 ? FPlatformTime::Seconds() : State->StepStarted;
			const bool bDone = State->bFailed || Done();
			if (!bDone && FPlatformTime::Seconds() - State->StepStarted > 20.0)
			{
				Test.AddError(FString::Printf(TEXT("Not within 20 s: %s"), *What));
				State->bFailed = true;
			}
			if (bDone || State->bFailed)
			{
				State->StepStarted = 0.0;
			}
			return bDone || State->bFailed;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsOverheatClientFlowTest, "TypicalShooter.Weapons.OverheatClientFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWeaponsOverheatClientFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponsOverheatClientFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitFor(*this, State, TEXT("the client's pawn holds a weapon"), []()
	{
		return FState::GetSlot(NM_Client) != INDEX_NONE && FState::GetSlot(NM_ListenServer) != INDEX_NONE;
	});
	WaitFor(*this, State, TEXT("the weapon jams"), []()
	{
		const int32 Slot = FState::GetSlot(NM_ListenServer);
		USlotHeatComponent* Heat = FState::FindHeat(NM_ListenServer);
		Heat->AddHeat(Slot, Heat->GetRoom(Slot));
		return Heat->IsJammed(Slot);
	});
	WaitFor(*this, State, TEXT("the client sees the window and presses"), [this]()
	{
		const int32 Slot = FState::GetSlot(NM_Client);
		const USlotHeatComponent* Heat = FState::FindHeat(NM_Client);
		if (!Heat->CanOverheat(Slot))
		{
			return false;
		}
		const float Before = Heat->GetHeat(Slot);
		FState::FindPawn(NM_Client)->FindComponentByClass<UAttackInputComponent>()->HandlePressed(EAttackInputID::Cooling);
		TestTrue(TEXT("The client sees the loss at once"), Heat->HasOverheated(Slot) && Heat->GetHeat(Slot) < Before - 1.f);
		return true;
	});
	WaitFor(*this, State, TEXT("the server overheats the slot"), []()
	{
		return FState::FindHeat(NM_ListenServer)->HasOverheated(FState::GetSlot(NM_ListenServer));
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
