// The key card in the HUD (BossArena R10): shown from the moment any player takes it until its level is gone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "KeyCardTestActors.h"
#include "UI/CombatHud/KeyCardStatusSubsystem.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/KeyCard_Presenter.h"
#include "UI/CombatHud/KeyCard_View.h"
#include "UI/Slate/KeyCardIcon.h"
#include "UI/Widget/KeyCardWidget.h"
#include "UObject/StrongObjectPtr.h"

namespace KeyCardHudTest
{
	struct FFakeView : IKeyCard_View
	{
		TArray<bool> Shown;
		virtual void SetHasKeyCard(const bool bHasKeyCard) override { Shown.Add(bHasKeyCard); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardHudFollowsCardTest, "TypicalShooter.KeyCard.Hud.FollowsCard", ShootingTest::Flags)
bool FKeyCardHudFollowsCardTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardHudTest;
	const ShootingTest::FWorldFixture Fixture(true);
	UKeyCardStatusSubsystem* Model = Fixture.World->GetSubsystem<UKeyCardStatusSubsystem>();
	const TSharedRef<FFakeView> View = MakeShared<FFakeView>();
	const TStrongObjectPtr<UKeyCard_Presenter> Presenter(NewObject<UKeyCard_Presenter>());
	Presenter->SetView(View);
	Presenter->SetModel(Model);
	ALevelKeyCard* Card = Fixture.World->SpawnActor<AKeyCardTestCard>();
	Card->Fall(FVector::ZeroVector, 0.0);
	Fixture.Tick(1.f);
	TestTrue(TEXT("The card lies there: nothing to show"), Card->GetCardState() == ELevelKeyCardState::Lying && !View->Shown.Last());

	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestTrue(TEXT("Taken: shown"), View->Shown.Last());

	const TSharedRef<FFakeView> LateView = MakeShared<FFakeView>();
	const TStrongObjectPtr<UKeyCard_Presenter> Late(NewObject<UKeyCard_Presenter>());
	Late->SetModel(Model);
	Late->SetView(LateView);
	TestTrue(TEXT("A HUD made later shows it at once"), LateView->Shown.Last());

	ALevelKeyCard* Next = Fixture.World->SpawnActor<AKeyCardTestCard>();
	TestTrue(TEXT("The next level's card changes nothing while the taken one is here"), View->Shown.Last());
	Card->Destroy();
	TestFalse(TEXT("Gone with its level"), View->Shown.Last());
	Next->Take();
	TestTrue(TEXT("The next one shows again"), View->Shown.Last());
	Presenter->SetModel(nullptr);
	TestFalse(TEXT("Without a model: nothing"), View->Shown.Last());

	// The UMG wrapper writes its own visibility into the Slate widget it holds: the icon hides what is inside.
	const TSharedRef<SKeyCardIcon> Icon = SNew(SKeyCardIcon);
	Icon->SetVisibility(EVisibility::SelfHitTestInvisible);
	TestFalse(TEXT("The icon takes no room without the card"), Icon->IsShown());
	Icon->SetHasKeyCard(true);
	TestTrue(TEXT("With it, it is seen"), Icon->IsShown());
	Icon->SetVisibility(EVisibility::Collapsed);
	TestFalse(TEXT("Not while a screen hides the HUD"), Icon->IsShown());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardHudContentTest, "TypicalShooter.KeyCard.Hud.InHud", ShootingTest::Flags)
bool FKeyCardHudContentTest::RunTest(const FString& Parameters)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	TestNotNull(TEXT("Combat HUD settings have the icon"), Settings.KeyCardIcon.LoadSynchronous());
	TestTrue(TEXT("and its size"), Settings.KeyCardIconSize > 0.f);
	const UWidgetBlueprintGeneratedClass* Hud = LoadObject<UWidgetBlueprintGeneratedClass>(nullptr,
		TEXT("/Game/UI/Widgets/Common/Common/Common/BP_HUD.BP_HUD_C"));
	if (TestNotNull(TEXT("BP_HUD"), Hud))
	{
		bool bFound = false;
		Hud->GetWidgetTreeArchetype()->ForEachWidget([&bFound](const UWidget* Widget) { bFound |= Widget->IsA<UKeyCardWidget>(); });
		TestTrue(TEXT("BP_HUD shows the key card"), bFound);
	}
	return true;
}

#endif
