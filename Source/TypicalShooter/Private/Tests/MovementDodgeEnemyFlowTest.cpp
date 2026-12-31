// A client of a listen server dodges through an enemy and into it in Play In Editor (ItemUpgrades R53): the client and the server end
// in the same place, the server alone tells the item.

#include "Tests/MovementNetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Input/GameInputDefinitions.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Tests/TestDodgeAbility.h"
#include "Tests/TestEnemies.h"

namespace MovementDodgeEnemyFlowTest
{
	/** The dodge of the game, with an ability that remembers its triggers. */
	bool GiveDodge(const MovementNetTest::FState& State, const bool bPasses)
	{
		UInventoryComponent* Inventory = State.Server->FindComponentByClass<UInventoryComponent>();
		const FHhAxialCoord Location = Inventory->GetSlotLayout()->Slots[State.OpenSlot(ItemBuildTags::Item_Role_Dodge)].Location;
		if (UInventoryItem* Old = Inventory->GetItemAt(Location))
		{
			Inventory->DestroyItem(Old);
		}
		FItemBuild_ItemFragment Build = *ItemExampleContent::Load(TEXT("Dodge"))->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
		Build.Ability = UTestDodgeAbility::StaticClass();
		if (bPasses)
		{
			Build.Traits.AddTag(ItemBuildTags::Item_Trait_PassesEnemies);
		}
		FInventoryItemManifest Manifest;
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Build));
		return Inventory->AddItem(Manifest, Location) != nullptr;
	}

	UTestDodgeAbility* FindDodge(const ACharacter& Character)
	{
		for (const FGameplayAbilitySpec& Spec : UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Character)->GetActivatableAbilities())
		{
			if (UTestDodgeAbility* Dodge = Cast<UTestDodgeAbility>(Spec.GetPrimaryInstance()))
			{
				return Dodge;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeEnemyFlowTest, "TypicalShooter.Movement.Dodge.EnemyClientFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMovementDodgeEnemyFlowTest::RunTest(const FString& Parameters)
{
	using namespace MovementNetTest;
	using namespace MovementDodgeEnemyFlowTest;
	struct FScene
	{
		FVector From = FVector::ZeroVector;
		FVector Ahead = FVector::ZeroVector;
		TWeakObjectPtr<AEnemyCharacter> Enemy;
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	const TSharedRef<FScene> Scene = MakeShared<FScene>();
	const auto Hold = [State]() { State->Hold(GameInput::LoadAction(EGameInputAction::Dodge)); };
	const auto Check = [this, State, Scene](const TCHAR* What, const FGameplayTag& Kind)
	{
		TestTrue(FString::Printf(TEXT("%s: the server agrees (%.0f cm apart)"), What, State->GetGap()), State->GetGap() < 10.0);
		const UTestDodgeAbility* OnServer = FindDodge(*State->Server);
		const TArray<FItemTrigger> Met = OnServer ? OnServer->GetEnemyTriggers() : TArray<FItemTrigger>();
		TestTrue(FString::Printf(TEXT("%s: the server tells the item once"), What), Met.Num() == 1 && Met[0].Kind == Kind && Met[0].Target == Scene->Enemy.Get());
		const UTestDodgeAbility* OnClient = FindDodge(*State->Client);
		TestTrue(FString::Printf(TEXT("%s: the client tells nothing"), What), OnClient && OnClient->Triggers.IsEmpty());
		TestFalse(FString::Printf(TEXT("%s: it is over"), What), !OnServer || !OnClient || OnServer->IsActive() || OnClient->IsActive());
	};

	Start(*this, State, [this, State, Scene]()
	{
		TestTrue(TEXT("The dodge lies in its slot"), GiveDodge(*State, true));
		Scene->Ahead = State->Server->GetActorForwardVector().GetSafeNormal2D();
		Scene->From = State->Server->GetActorLocation();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Scene->Enemy = State->Server->GetWorld()->SpawnActor<ATestEnemy>(Scene->From + 200.0 * Scene->Ahead, FRotator::ZeroRotator, Params);
	});
	For(State, 1.0, []() {}); // the item and the enemy reach the client
	For(State, 0.05, Hold);
	For(State, 0.6, []() {});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Scene, Check]()
	{
		const double Moved = (State->Client->GetActorLocation() - Scene->From) | Scene->Ahead;
		TestTrue(FString::Printf(TEXT("The client dodges through the enemy (%.0f cm)"), Moved), Moved > 300.0);
		Check(TEXT("Through"), ItemTriggerTags::Item_Trigger_Dodge_Pass);
		TestTrue(TEXT("Another dodge"), GiveDodge(*State, false));
		return true;
	}));
	For(State, 2.5, []() {}); // the slot cools
	For(State, 0.05, [State, Scene, Hold]()
	{
		State->Client->AddMovementInput(-Scene->Ahead);
		Hold();
	});
	For(State, 0.6, []() {});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Scene, Check]()
	{
		const double Place = (State->Client->GetActorLocation() - Scene->From) | Scene->Ahead;
		TestTrue(FString::Printf(TEXT("The client stops at the enemy (%.0f cm)"), Place), Place > 200.0 && Place < 330.0);
		Check(TEXT("Into"), ItemTriggerTags::Item_Trigger_Dodge_Collision);
		return true;
	}));
	Finish(State);
	return true;
}

#endif
