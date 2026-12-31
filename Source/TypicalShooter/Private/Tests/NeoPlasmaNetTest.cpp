// A NeoPlasma core over the network (NeoPlasma R8) in Play In Editor on Lvl_TestSandbox as a listen server with a client: the client
// takes it with its interact key, a third player joins and sees it in the hands, the client's fire key puts it down, it goes off for everybody.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/NeoPlasmaNetScene.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaNetTest, "TypicalShooter.NeoPlasma.Replicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNeoPlasmaNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	WaitUntil(this, Scene, TEXT("A core before the client's player"), 5.0, [Scene]() { return Scene->Drop(); });
	WaitUntil(this, Scene, TEXT("The client is offered it"), 10.0, [Scene]() { return Scene->IsOffered(); });
	WaitUntil(this, Scene, TEXT("It presses the interact key"), 1.0, []() { FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Pressed); return true; });
	WaitUntil(this, Scene, TEXT("Both see it in the hands"), 5.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItCarried(World); }); });
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []()
	{
		FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Released);
		GEditor->RequestLateJoin();
		return true;
	});
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see it in the hands"), 10.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItCarried(World); }); });
	WaitUntil(this, Scene, TEXT("The client presses fire"), 1.0, []() { FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Pressed); return true; });
	WaitUntil(this, Scene, TEXT("All three see it on the floor"), 5.0, [Scene]() { return Scene->Everybody([Scene](const UWorld* World) { return Scene->SeesItLying(World); }); });
	WaitUntil(this, Scene, TEXT("Shot, it goes off"), 1.0, [Scene]()
	{
		FNetScene::Send(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Released);
		NeoPlasmaTest::Shoot(*Scene->Core);
		return true;
	});
	WaitUntil(this, Scene, TEXT("All three see the pool, no core"), 3.0, [Scene]() { return Scene->Everybody(&FNetScene::SeesThePool); });

	Finish(Scene);
	return true;
}

#endif
