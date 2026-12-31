// Shared PIE state for the HUD interaction list tests (ListWidget, ListScroll).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Components/ShapeComponent.h"
#include "InteractionComponent.h"
#include "Interaction/InteractionHighlight.h"
#include "ItemsContainer.h"
#include "TypicalShooterCharacter.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "UI/Widget/InteractionListRowWidget.h"
#include "UI/Widget/InteractionListWidget.h"
#include "UObject/UObjectIterator.h"

namespace InteractionListTest
{
	struct FListState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<UInteractionListWidget> List;
		TWeakObjectPtr<AItemsContainer> First;
		TWeakObjectPtr<AItemsContainer> Second;
		FVector FirstLocation = FVector::ZeroVector;
		FVector SecondLocation = FVector::ZeroVector;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			if (!Controller.IsValid() || !Cast<ATypicalShooterCharacter>(Controller->GetPawn()))
			{
				return false;
			}
			for (TObjectIterator<UInteractionListWidget> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->GetRows().Num() > 0)
				{
					List = *It;
				}
			}
			TArray<AItemsContainer*> Containers;
			for (TActorIterator<AItemsContainer> It(World.Get()); It; ++It)
			{
				Containers.Add(*It);
			}
			if (!List.IsValid() || Containers.Num() < 2)
			{
				return false;
			}
			First = Containers[0];
			Second = Containers[1];
			return true;
		}

		UInteractionComponent* Interaction() const
		{
			const ATypicalShooterCharacter* Character = Cast<ATypicalShooterCharacter>(Controller->GetPawn());
			return Character ? Character->GetInteractionComponent() : nullptr;
		}

		/** No key does it (Interaction R3). */
		void StepSelection(const int32 Delta) const
		{
			if (UInteractionComponent* Component = Interaction())
			{
				Component->StepSelection(Delta);
			}
		}

		/** List row label of the candidate at Index ("<action> · <name>"), or empty. */
		FString CandidateName(const int32 Index) const
		{
			const UInteractionComponent* Component = Interaction();
			if (!Component || !Component->GetCandidates().IsValidIndex(Index))
			{
				return FString();
			}
			return UInteractionComponent::GetCandidateLabel(Component->GetCandidates()[Index].Get()).ToString();
		}

		/** Per row: shown name, "-" for an empty row, "*" suffix when the key hint is shown. */
		TArray<FString> Rows() const
		{
			TArray<FString> Result;
			for (const UInteractionListRowWidget* Row : List->GetRows())
			{
				const FString Hint = Row->IsKeyHintShown() ? TEXT("*") : TEXT("");
				Result.Add(Row->IsEntryShown() ? Row->GetShownName().ToString() + Hint : FString(TEXT("-")));
			}
			return Result;
		}

		/** The candidate at Index is outlined: some visible primitive renders custom depth with the outline stencil. */
		bool IsHighlighted(const int32 Index) const
		{
			const UInteractionComponent* Component = Interaction();
			const AActor* Actor = Component && Component->GetCandidates().IsValidIndex(Index) ? Component->GetCandidates()[Index].Get() : nullptr;
			TArray<UPrimitiveComponent*> Primitives;
			if (Actor)
			{
				Actor->GetComponents(Primitives);
			}
			return Primitives.ContainsByPredicate([](const UPrimitiveComponent* Primitive)
			{
				return !Primitive->IsA<UShapeComponent>() && Primitive->bRenderCustomDepth
					&& Primitive->CustomDepthStencilValue == InteractionHighlight::StencilValue;
			});
		}

		/** Puts the second container next to the first and the player between them (both in reach). */
		void PlaceTwoContainersInReach()
		{
			FirstLocation = First->GetActorLocation();
			SecondLocation = Second->GetActorLocation();
			Second->SetActorLocation(FirstLocation + FVector(0.f, 80.f, 0.f));
			APawn* Pawn = Controller->GetPawn();
			Pawn->TeleportTo(FirstLocation + FVector(-60.f, 40.f, 50.f), Pawn->GetActorRotation());
		}

		void RestoreContainers() const
		{
			First->SetActorLocation(FirstLocation);
			Second->SetActorLocation(SecondLocation);
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (ViewportClient)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}
	};
}

#endif
