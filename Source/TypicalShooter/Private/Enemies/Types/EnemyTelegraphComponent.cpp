#include "Enemies/Types/EnemyTelegraphComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UI/Style/HudStyle.h"

namespace EnemyTelegraphLook
{
	const TCHAR* const MarkerMaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit");
	constexpr float Glow = 2.f;
	constexpr float EndGlow = 10.f;
}

UEnemyTelegraphComponent::UEnemyTelegraphComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UEnemyTelegraphComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyTelegraphComponent, Telegraph);
}

void UEnemyTelegraphComponent::Start(const EEnemyTelegraphKind Kind, const float Duration, const FVector& Location, AActor* Target)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Kind == EEnemyTelegraphKind::None)
	{
		return;
	}
	FEnemyTelegraph Next;
	Next.Kind = Kind;
	Next.StartTime = GetServerTime();
	Next.Duration = FMath::Max(Duration, 0.f);
	Next.Location = Location;
	Next.Target = Target;
	Next.Serial = Telegraph.Serial + 1;
	SetTelegraph(Next);
}

void UEnemyTelegraphComponent::Cancel()
{
	if (GetOwner() && GetOwner()->HasAuthority() && IsTelegraphing())
	{
		FEnemyTelegraph Ended;
		Ended.Serial = Telegraph.Serial;
		SetTelegraph(Ended);
	}
}

float UEnemyTelegraphComponent::GetRemaining() const
{
	if (!IsTelegraphing())
	{
		return 0.f;
	}
	return FMath::Clamp(static_cast<float>(Telegraph.StartTime + Telegraph.Duration - GetServerTime()), 0.f, Telegraph.Duration);
}

float UEnemyTelegraphComponent::GetProgress() const
{
	if (!IsTelegraphing())
	{
		return 0.f;
	}
	return Telegraph.Duration > 0.f ? 1.f - GetRemaining() / Telegraph.Duration : 1.f;
}

void UEnemyTelegraphComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildMarker();
	}
	HandleChanged(); // a telegraph replicated before BeginPlay
}

void UEnemyTelegraphComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Marker)
	{
		Marker->DestroyComponent();
		Marker = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UEnemyTelegraphComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwner()->HasAuthority() && IsTelegraphing() && GetRemaining() <= 0.f)
	{
		const EEnemyTelegraphKind Kind = Telegraph.Kind;
		FEnemyTelegraph Ended;
		Ended.Serial = Telegraph.Serial;
		SetTelegraph(Ended);
		FinishedNative.Broadcast(Kind);
		return;
	}
	UpdateMarker();
}

void UEnemyTelegraphComponent::OnRep_Telegraph()
{
	HandleChanged();
}

void UEnemyTelegraphComponent::SetTelegraph(const FEnemyTelegraph& NewTelegraph)
{
	Telegraph = NewTelegraph;
	HandleChanged();
}

void UEnemyTelegraphComponent::HandleChanged()
{
	if (!HasBegunPlay())
	{
		return;
	}
	SetComponentTickEnabled(IsTelegraphing());
	UpdateMarker();
	ChangedNative.Broadcast();
	OnTelegraphChanged.Broadcast(Telegraph.Kind);
}

double UEnemyTelegraphComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UEnemyTelegraphComponent::BuildMarker()
{
	if (Marker || !GetOwner() || !GetOwner()->GetRootComponent())
	{
		return;
	}
	Marker = NewObject<UStaticMeshComponent>(GetOwner());
	Marker->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetupAttachment(GetOwner()->GetRootComponent());
	Marker->SetRelativeLocation(MarkerOffset);
	Marker->SetVisibility(false);
	Marker->RegisterComponent();
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, EnemyTelegraphLook::MarkerMaterialPath))
	{
		MarkerMaterial = Marker->CreateDynamicMaterialInstance(0, Material);
	}
}

void UEnemyTelegraphComponent::UpdateMarker() const
{
	if (!Marker)
	{
		return;
	}
	Marker->SetVisibility(IsTelegraphing());
	if (!IsTelegraphing())
	{
		return;
	}
	// Grows and brightens towards the end: the player reads how soon it goes off.
	const float Progress = GetProgress();
	Marker->SetRelativeScale3D(FVector(MarkerSize * (1.f + Progress) / 100.f));
	if (MarkerMaterial)
	{
		const FLinearColor Color = HudStyle::Color(MarkerColor);
		MarkerMaterial->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Color);
		MarkerMaterial->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter,
			Color * FMath::Lerp(EnemyTelegraphLook::Glow, EnemyTelegraphLook::EndGlow, Progress));
	}
}
