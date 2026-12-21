#include "LevelGen/LevelExit.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/ExitHologramComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UI/Style/HudStyle.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelExitText
{
	/** "<biome>" or "<biome> · N / M" in a run; RunComplete for an exit ending the run (Run R4). */
	FText Destination(const FLevelParams& Params, const FText& RunComplete)
	{
		if (Params.bEndsRun)
		{
			return RunComplete;
		}
		const FText Biome = Params.Biome ? Params.Biome->DisplayName : FText::GetEmpty();
		return Params.RunLevelCount > 0
			? FText::Format(INVTEXT("{0} · {1} / {2}"), Biome, FText::AsNumber(Params.RunLevelNumber), FText::AsNumber(Params.RunLevelCount))
			: Biome;
	}

	/** The sign's last line. */
	FText State(const ETileState State)
	{
		switch (State)
		{
		case ETileState::Broken: return INVTEXT("OUT OF ORDER");
		case ETileState::Sealed: return INVTEXT("SEALED");
		case ETileState::AwaitingPower: return INVTEXT("NO POWER");
		default: return INVTEXT("OPEN");
		}
	}
}

ALevelExit::ALevelExit()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Door->SetStaticMesh(Cube.Object);
	Door->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	// Faces into the level: the player stands on the -X side.
	Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Sign"));
	Sign->SetupAttachment(RootComponent);
	Sign->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextBottom);
	Sign->SetWorldSize(40.f);
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Reward icon over the text sign, facing the same way (R16).
	Hologram = CreateDefaultSubobject<UExitHologramComponent>(TEXT("Hologram"));
	Hologram->SetupAttachment(RootComponent);
	Hologram->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	BiomeIcon = CreateDefaultSubobject<UExitHologramComponent>(TEXT("BiomeIcon"));
	BiomeIcon->SetupAttachment(RootComponent);
	BiomeIcon->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	BiomeIcon->SetDrawSize(FVector2D(96.f, 96.f));

	// State lamps between the door and the sign, on the player's side (StateIndicators R6).
	Lamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(RootComponent);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(250.f);
	InteractionSphere->SetRelativeLocation(FVector(-200.f, 0.f, 100.f));
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);

	// Usable unless something is linked to it: the main exit from the start (TileStates R17).
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	// Broken: a run lift with no biome left to go to (RunBiomes R9).
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});

	RewardContainerClass = LevelRewards::GetDefaultContainerClass();
	ClosedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	OpenMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_DefaultColorway.MI_DefaultColorway")));
}

void ALevelExit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelExit, NextParams);
	DOREPLIFETIME(ALevelExit, bWaiting);
}

void ALevelExit::BeginPlay()
{
	Super::BeginPlay();
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*)
	{
		UpdateDoor();
		UpdateSign();
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: %s"), *GetName(), *GetInteractionName_Implementation().ToString());
	});
	UpdateDoor();
	UpdateSign();
}

bool ALevelExit::IsOpen() const
{
	return States->CanUse();
}

AItemsContainer* ALevelExit::GiveReward(const FLevelRewardSettings& Settings)
{
	if (!HasAuthority())
	{
		return nullptr;
	}
	const FTransform At(GetActorRotation(), GetActorTransform().TransformPosition(RewardOffset));
	return LevelRewards::SpawnContainer(*this, RewardContainerClass, At, Settings);
}

void ALevelExit::Interact_Implementation(const EInteractionType InteractionType)
{
	// Clients reach the server through the player controller (rebuild iteration).
	if (!HasAuthority())
	{
		return;
	}
	if (!IsOpen())
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s cannot be used now"), *GetName());
		return;
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s used"), *GetName());
	Used.Broadcast(this);
}

FText ALevelExit::GetInteractionName_Implementation() const
{
	const FText Biome = LevelExitText::Destination(NextParams, INVTEXT("Run complete"));
	const FText Destination = NextParams.RewardName.IsEmpty() ? Biome : FText::Format(INVTEXT("{0} · {1}"), Biome, NextParams.RewardName);
	return States->AddStateTo(Destination);
}

void ALevelExit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// The engine cube is 100 cm with its pivot in the centre.
	Door->SetRelativeLocation(FVector(0.f, 0.f, DoorSize.Y / 2.f));
	Door->SetRelativeScale3D(FVector(0.2f, DoorSize.X / 100.f, DoorSize.Y / 100.f));
	Sign->SetRelativeLocation(FVector(-30.f, 0.f, DoorSize.Y + 40.f));
	Hologram->SetRelativeLocation(FVector(-30.f, 0.f, DoorSize.Y + 240.f)); // above the up to three sign lines
	// Beside the door's left edge seen from the level (the sign faces -X), level with the first sign line.
	BiomeIcon->SetRelativeLocation(FVector(-30.f, DoorSize.X * 0.5f + 80.f, DoorSize.Y + 80.f));
	Lamps->SetRelativeLocation(FVector(-30.f, 0.f, DoorSize.Y + 15.f));
	UpdateDoor();
	UpdateSign();
}

void ALevelExit::SetNextParams(const FLevelParams& Params)
{
	NextParams = Params;
	UpdateSign();
}

void ALevelExit::OnRep_NextParams()
{
	UpdateSign();
}

void ALevelExit::UpdateSign()
{
	const FText Biome = LevelExitText::Destination(NextParams, INVTEXT("RUN COMPLETE"));
	const FText State = LevelExitText::State(States->GetState());
	Sign->SetText(NextParams.RewardName.IsEmpty()
		? FText::Format(INVTEXT("{0}\n[{1}]"), Biome, State)
		: FText::Format(INVTEXT("{0}\n{1}\n[{2}]"), Biome, NextParams.RewardName, State));
	// The biome's icon replaces a colour per biome (BiomeSettings R2): sign and holograms keep the interactive gold.
	const FLinearColor Color = HudStyle::Color(EHudColor::Interactive);
	Sign->SetTextRenderColor(Color.ToFColor(true));
	Hologram->SetContent(NextParams.RewardIcon, Color);
	BiomeIcon->SetContent(NextParams.Biome ? NextParams.Biome->Icon.Get() : nullptr, Color);
}

void ALevelExit::SetWaiting(const bool bInWaiting)
{
	if (HasAuthority() && bWaiting != bInWaiting)
	{
		bWaiting = bInWaiting;
		UpdateDoor();
	}
}

void ALevelExit::OnRep_Waiting()
{
	UpdateDoor();
}

void ALevelExit::UpdateDoor()
{
	Door->SetMaterial(0, (IsOpen() ? OpenMaterial : ClosedMaterial).LoadSynchronous());
	Lamps->SetState(StateIndicatorMapping::ForExit(States->GetState(), bWaiting));
}
