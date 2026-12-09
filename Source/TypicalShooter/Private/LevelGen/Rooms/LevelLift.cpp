#include "LevelGen/Rooms/LevelLift.h"

#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelLiftImpl
{
	constexpr int32 PlatformPartCount = 3;

	FVector FaceDir(const int32 Face)
	{
		return FRotator(0.f, 60.f * Face, 0.f).Vector();
	}

	/** Feet of Pawn relative to Origin. */
	FVector GetFeet(const APawn& Pawn, const FVector& Origin)
	{
		return Pawn.GetActorLocation() - FVector(0.f, 0.f, Pawn.GetSimpleCollisionHalfHeight()) - Origin;
	}
}

ALevelLift::ALevelLift()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Platform = CreateDefaultSubobject<USceneComponent>(TEXT("Platform"));
	Platform->SetupAttachment(RootComponent);
	Platform->SetMobility(EComponentMobility::Movable);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto MakeBox = [this, Cube = CubeFinder.Object](const FName Name, USceneComponent* Parent)
	{
		UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(Parent);
		Box->SetStaticMesh(Cube);
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Box->SetCanEverAffectNavigation(false);
		return Box;
	};
	for (int32 Index = 0; Index < LevelLiftImpl::PlatformPartCount; ++Index)
	{
		PlatformParts.Add(MakeBox(FName(*FString::Printf(TEXT("PlatformPart%d"), Index)), Platform));
	}
	for (int32 Floor = 0; Floor < 2; ++Floor)
	{
		for (int32 Face = 0; Face < FaceCount; ++Face)
		{
			Gates.Add(MakeBox(FName(*FString::Printf(TEXT("Gate%d_%d"), Floor, Face)), RootComponent));
		}
	}
	LowerLamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("LowerLamps"));
	LowerLamps->SetupAttachment(RootComponent);
	UpperLamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("UpperLamps"));
	UpperLamps->SetupAttachment(RootComponent);
	PlatformMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	GateMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void ALevelLift::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelLift, TileSize);
	DOREPLIFETIME(ALevelLift, Rise);
	DOREPLIFETIME(ALevelLift, LowerMask);
	DOREPLIFETIME(ALevelLift, UpperMask);
	DOREPLIFETIME(ALevelLift, TargetFloor);
	DOREPLIFETIME(ALevelLift, MoveStartTime);
}

void ALevelLift::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLayout();
	UpdateMotion();
}

void ALevelLift::BeginPlay()
{
	Super::BeginPlay();
	UpdateLayout();
	UpdateMotion();
}

void ALevelLift::SetOpenings(const int32 InLowerMask, const int32 InUpperMask)
{
	LowerMask = InLowerMask;
	UpperMask = InUpperMask;
	UpdateLayout();
}

void ALevelLift::OnRep_Openings()
{
	UpdateLayout();
}

void ALevelLift::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		UpdateServer(DeltaSeconds);
	}
	UpdateMotion();
}

double ALevelLift::GetTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

float ALevelLift::GetPlatformHeight() const
{
	if (MoveStartTime < 0.)
	{
		return TargetFloor * Rise;
	}
	const float Alpha = FMath::Clamp(static_cast<float>((GetTime() - MoveStartTime) / TravelTime), 0.f, 1.f);
	const float From = (1 - TargetFloor) * Rise;
	return FMath::Lerp(From, TargetFloor * Rise, FMath::SmoothStep(0.f, 1.f, Alpha));
}

int32 ALevelLift::GetRestingFloor() const
{
	return MoveStartTime < 0. || GetTime() - MoveStartTime >= TravelTime ? TargetFloor : INDEX_NONE;
}

bool ALevelLift::IsGateBlocking(const int32 Floor) const
{
	return GetRestingFloor() != Floor;
}

void ALevelLift::UpdateServer(const float DeltaSeconds)
{
	const int32 Resting = GetRestingFloor();
	if (Resting == INDEX_NONE)
	{
		return;
	}
	if (!IsPawnOnPlatform())
	{
		bWaitForEmpty = false;
		StandTime = 0.f;
		if (IsPawnAtOpening(1 - Resting))
		{
			StartMove(1 - Resting);
		}
		return;
	}
	if (!bWaitForEmpty)
	{
		StandTime += DeltaSeconds;
		if (StandTime >= Delay)
		{
			StartMove(1 - Resting);
		}
	}
}

void ALevelLift::StartMove(const int32 Floor)
{
	TargetFloor = Floor;
	MoveStartTime = GetTime();
	StandTime = 0.f;
	bWaitForEmpty = true;
}

bool ALevelLift::IsPawnOnPlatform() const
{
	const FVector Top = GetActorLocation() + FVector(0.f, 0.f, GetPlatformHeight());
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const FVector Feet = LevelLiftImpl::GetFeet(**It, Top);
		if (FVector2D(Feet).Size() < TileSize * 0.5f && FMath::Abs(Feet.Z) <= StandTolerance)
		{
			return true;
		}
	}
	return false;
}

bool ALevelLift::IsPawnAtOpening(const int32 Floor) const
{
	for (int32 Face = 0; Face < FaceCount; ++Face)
	{
		if (!(GetOpenMask(Floor) & 1 << Face))
		{
			continue;
		}
		const FVector Opening = GetActorTransform().TransformPosition(GetOpening(Floor, Face));
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			const FVector Feet = LevelLiftImpl::GetFeet(**It, Opening);
			if (FVector2D(Feet).Size() <= CallRadius && FMath::Abs(Feet.Z) <= StandTolerance)
			{
				return true;
			}
		}
	}
	return false;
}

FVector ALevelLift::GetOpening(const int32 Floor, const int32 Face) const
{
	return LevelLiftImpl::FaceDir(Face) * (TileSize * 0.5f) + FVector(0.f, 0.f, Floor * Rise);
}

void ALevelLift::UpdateLayout()
{
	const float Side = TileSize / UE_SQRT_3;
	UMaterialInterface* PartMaterial = PlatformMaterial.LoadSynchronous();
	for (int32 Index = 0; Index < PlatformParts.Num(); ++Index)
	{
		// Three slabs across opposite faces, turned by 60 degrees, cover the hex.
		UStaticMeshComponent* Part = PlatformParts[Index];
		Part->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -PlatformThickness * 0.5f), FRotator(0.f, 60.f * Index, 0.f));
		Part->SetRelativeScale3D(FVector(TileSize * 0.98f, Side * 0.98f, PlatformThickness) / 100.f);
		Part->SetMaterial(0, PartMaterial);
	}
	UMaterialInterface* GateLook = GateMaterial.LoadSynchronous();
	for (int32 Index = 0; Index < Gates.Num(); ++Index)
	{
		const int32 Floor = Index / FaceCount;
		const int32 Face = Index % FaceCount;
		UStaticMeshComponent* Gate = Gates[Index];
		Gate->SetRelativeLocationAndRotation(GetOpening(Floor, Face) + FVector(0.f, 0.f, Rise * 0.5f), FRotator(0.f, 60.f * Face, 0.f));
		Gate->SetRelativeScale3D(FVector(GateThickness, Side, Rise) / 100.f);
		Gate->SetMaterial(0, GateLook);
	}
	UpdateGates(true);
	PlaceLamps();
}

void ALevelLift::PlaceLamps()
{
	UStateIndicatorComponent* Rows[] = { LowerLamps, UpperLamps };
	for (int32 Floor = 0; Floor < 2; ++Floor)
	{
		const int32 Mask = GetOpenMask(Floor);
		const int32 Face = Mask ? FMath::CountTrailingZeros(static_cast<uint32>(Mask)) : 0;
		const FVector Out = LevelLiftImpl::FaceDir(Face) * LampOut;
		// Lamps lie along the row's Y: yaw of the face lays them along its side.
		Rows[Floor]->SetRelativeLocationAndRotation(GetOpening(Floor, Face) + Out + FVector(0.f, 0.f, LampHeight), FRotator(0.f, 60.f * Face, 0.f));
		Rows[Floor]->SetState(Mask ? EStateIndicator::Working : EStateIndicator::Hidden);
	}
}

void ALevelLift::UpdateMotion()
{
	const FVector Location(0.f, 0.f, GetPlatformHeight());
	if (!Platform->GetRelativeLocation().Equals(Location, 0.01f))
	{
		Platform->SetRelativeLocation(Location);
	}
	UpdateGates(false);
}

void ALevelLift::UpdateGates(const bool bForce)
{
	for (int32 Index = 0; Index < Gates.Num(); ++Index)
	{
		const int32 Floor = Index / FaceCount;
		const bool bShut = (GetOpenMask(Floor) & 1 << (Index % FaceCount)) && IsGateBlocking(Floor);
		UStaticMeshComponent* Gate = Gates[Index];
		if (bForce || Gate->IsVisible() != bShut)
		{
			Gate->SetVisibility(bShut);
			Gate->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}
