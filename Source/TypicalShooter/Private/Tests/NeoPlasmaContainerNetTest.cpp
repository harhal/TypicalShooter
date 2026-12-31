// A NeoPlasma container over the network (NeoPlasma R15, R16): the client takes its core out and puts it back with the interact key, a
// third player who joins in between sees the same, it goes off for everybody.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Character.h"
#include "NeoPlasma/NeoPlasmaContainer.h"
#include "Tests/NeoPlasmaNetScene.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaContainerNetTest, "TypicalShooter.NeoPlasma.Container.Replicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNeoPlasmaContainerNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const auto Place = [Scene]()
	{
		const ACharacter* Player = Cast<ACharacter>(Scene->FindCarrier());
		if (!Player)
		{
			return false;
		}
		const FVector Feet = Player->GetNavAgentLocation() + 120.0 * Player->GetActorForwardVector();
		return NeoPlasmaTest::SpawnContainer(*FNetScene::Server(), FTransform(Player->GetActorRotation() + FRotator(0.0, 90.0, 0.0), Feet), 1) != nullptr;
	};
	/** Everybody's container has Cores in it and the client's hands are as full as they should be. */
	const auto Holds = [Scene](const int32 Cores, const bool bCarried)
	{
		return Scene->Everybody([Scene, Cores, bCarried](const UWorld* World)
		{
			const TActorIterator<ANeoPlasmaContainer> It(World);
			const UHandsComponent* Hands = UHandsComponent::Find(Scene->Carrier(World));
			const APawn* Server = Scene->Carrier(FNetScene::Server());
			const UHandsComponent* ServerHands = UHandsComponent::Find(Server);
			const ANeoPlasmaCore* Core = FNetScene::CopyIn(World);
			Scene->Missing = FString::Printf(TEXT("%s: %d cores in it, player %s, hands %d, full %d, a core %d on %s; the server's hands full %d"),
				*ToString(World->GetNetMode()), It ? It->GetCoresLeft() : INDEX_NONE, *GetNameSafe(Scene->Carrier(World)), Hands != nullptr,
				Hands && Hands->IsFull(), Core != nullptr, *GetNameSafe(Core ? Core->GetAttachParentActor() : nullptr), ServerHands && ServerHands->IsFull());
			return It && Hands && It->GetCoresLeft() == Cores && Hands->IsFull() == bCarried && bool(TActorIterator<ANeoPlasmaCore>(World)) == bCarried;
		});
	};

	WaitUntil(this, Scene, TEXT("A container before the client's player"), 5.0, Place);
	WaitUntil(this, Scene, TEXT("The client is offered it"), 10.0, [Scene]() { return Scene->IsOffered<ANeoPlasmaContainer>(); });
	PressKey(this, Scene, TEXT("IA_Interact"));
	WaitUntil(this, Scene, TEXT("Both see the core in the hands"), 5.0, [Holds]() { return Holds(0, true); });
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see it empty"), 10.0, [Holds]() { return Holds(0, true); });
	WaitUntil(this, Scene, TEXT("The client is offered the free place"), 5.0, [Scene]() { return Scene->IsOffered<ANeoPlasmaContainer>(); });
	PressKey(this, Scene, TEXT("IA_Interact"));
	WaitUntil(this, Scene, TEXT("All three see the core back in it"), 5.0, [Holds]() { return Holds(1, false); });
	WaitUntil(this, Scene, TEXT("It is shot"), 1.0, []()
	{
		ANeoPlasmaContainer* Container = *TActorIterator<ANeoPlasmaContainer>(FNetScene::Server());
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Container->Durability);
		UPrimitiveComponent* Part = Container->FindComponentByClass<UStaticMeshComponent>();
		IShotDamageReceiver::FindOnActor(Container)->ReceiveShotDamage(Damage, FHitResult(Container, Part, Container->GetActorLocation(), FVector::UpVector));
		return true;
	});
	WaitUntil(this, Scene, TEXT("All three see it spent, and the pool"), 3.0, [Scene]()
	{
		return Scene->Everybody([](const UWorld* World)
		{
			return (*TActorIterator<ANeoPlasmaContainer>(World))->Battery.HasExploded() && FNetScene::SeesThePool(World);
		});
	});
	Finish(Scene);
	return true;
}

#endif
