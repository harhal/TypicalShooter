#include "Carry/HandsComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Abilities/GameplayAbility.h"
#include "Carry/Carriable.h"
#include "Carry/CarriableHolder.h"
#include "Carry/CarryTags.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"

UHandsComponent::UHandsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHandsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHandsComponent, Carried);
}

UHandsComponent* UHandsComponent::Find(const AActor* Pawn)
{
	return Pawn ? Pawn->FindComponentByClass<UHandsComponent>() : nullptr;
}

bool UHandsComponent::Take(AActor* Thing)
{
	ICarriable* Carriable = Cast<ICarriable>(Thing);
	if (!Carriable || IsFull() || !GetOwner()->HasAuthority() || Thing->IsActorBeingDestroyed() || Thing->GetAttachParentActor())
	{
		return false;
	}
	Carriable->SetCarried(true);
	Thing->AttachToActor(GetOwner(), FAttachmentTransformRules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false));
	Thing->SetActorRelativeLocation(HoldOffset);
	Thing->OnDestroyed.AddDynamic(this, &UHandsComponent::HandleCarriedDestroyed);
	SetCarried(Thing);
	return true;
}

void UHandsComponent::PutDown()
{
	if (IsFull() && GetOwner()->HasAuthority())
	{
		Release(FindPlaceInFront());
	}
}

void UHandsComponent::Drop()
{
	if (!IsFull() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const AActor* Thing = Release(Carried->GetActorLocation());
	if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Thing->GetRootComponent()))
	{
		Body->SetPhysicsLinearVelocity(GetOwner()->GetVelocity());
	}
}

AActor* UHandsComponent::Release(const FVector& Place)
{
	AActor* Thing = Carried;
	Thing->OnDestroyed.RemoveDynamic(this, &UHandsComponent::HandleCarriedDestroyed);
	Thing->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Thing->SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
	CastChecked<ICarriable>(Thing)->SetCarried(false);
	SetCarried(nullptr);
	return Thing;
}

FVector UHandsComponent::FindPlaceInFront() const
{
	const FCollisionShape Shape = FCollisionShape::MakeSphere(Carried->GetRootComponent()->CalcLocalBounds().BoxExtent.GetMax());
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(PutDown), false, GetOwner());
	const auto Reach = [this, &Shape, &Params](const FVector& From, const FVector& To)
	{
		FHitResult Hit;
		return GetWorld()->SweepSingleByObjectType(Hit, From, To, FQuat::Identity, ECC_WorldStatic, Shape, Params) ? Hit.Location : To;
	};
	const FVector Front = Reach(GetOwner()->GetActorLocation(), Carried->GetActorLocation());
	const FVector Bottom = Front - FVector(0.0, 0.0, FloorProbe);
	const FVector Floor = Reach(Front, Bottom);
	return Floor == Bottom ? Front : Floor;
}

bool UHandsComponent::CanUse(const AActor* Pawn, const AActor* Target)
{
	const UHandsComponent* Hands = Find(Pawn);
	const ICarriableHolder* Holder = Cast<ICarriableHolder>(Target);
	if (Hands && Hands->IsFull())
	{
		return Holder && Holder->Accepts(*Hands->Carried, *Pawn);
	}
	return Target && (!Holder || (Pawn && Holder->Offers(*Pawn)));
}

void UHandsComponent::UseOn(const AActor* Pawn, AActor* Target)
{
	UHandsComponent* Hands = Find(Pawn);
	if (!Hands || !Pawn->HasAuthority() || !CanUse(Pawn, Target))
	{
		return;
	}
	ICarriableHolder* Holder = Cast<ICarriableHolder>(Target);
	if (Hands->IsFull())
	{
		Holder->PutIn(*Hands->Carried, *Pawn); // gone, so the hands are empty
		return;
	}
	Hands->Take(Holder ? Holder->TakeOut(*Pawn) : Target);
}

bool UHandsComponent::RequestPutDown(const AActor* Pawn)
{
	UHandsComponent* Hands = Find(Pawn);
	if (!Hands || !Hands->IsFull())
	{
		return false;
	}
	Hands->ServerPutDown();
	return true;
}

void UHandsComponent::ServerPutDown_Implementation()
{
	PutDown();
}

void UHandsComponent::HandleCarriedDestroyed(AActor* Destroyed)
{
	SetCarried(nullptr);
}

void UHandsComponent::SetCarried(AActor* Thing)
{
	Carried = Thing;
	GetOwner()->ForceNetUpdate();
	ApplyCarried();
}

void UHandsComponent::ApplyCarried()
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (Asc && bTagged != IsFull())
	{
		bTagged = IsFull();
		Asc->SetLooseGameplayTagCount(CarryTags::State_HandsFull, bTagged ? 1 : 0);
		TArray<FGameplayAbilitySpecHandle> NeedHands;
		for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
		{
			if (Spec.IsActive() && Spec.Ability && !Spec.Ability->DoesAbilitySatisfyTagRequirements(*Asc))
			{
				NeedHands.Add(Spec.Handle);
			}
		}
		for (const FGameplayAbilitySpecHandle& Handle : NeedHands)
		{
			Asc->CancelAbilityHandle(Handle);
		}
	}
	OnHandsChanged.Broadcast(Carried);
}

void UHandsComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	// The garbage collector ends the play of what is left of a gone world with the same reason.
	const UWorld* World = GetWorld();
	if (Reason == EEndPlayReason::Destroyed && World && !World->bIsTearingDown && IsValid(Carried))
	{
		Drop();
	}
	Super::EndPlay(Reason);
}

#if WITH_EDITOR
EDataValidationResult UHandsComponent::IsDataValid(FDataValidationContext& Context) const
{
	if (HoldOffset.IsNearlyZero() || FloorProbe <= 0.f)
	{
		Context.AddError(INVTEXT("The hands hold things inside the body or drop them: Hold Offset, Floor Probe."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
