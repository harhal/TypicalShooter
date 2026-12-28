#include "Enemies/Types/EnemyShockwave.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyShape.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

bool EnemyShockwaves::Touches(const FEnemyShockwaveStep& Step, const FVector& Feet, const float Radius)
{
	const FVector To = Feet - Step.Origin;
	const double Distance = To.Size2D();
	if (To.Z > Step.Height || Distance + Radius < Step.From - Step.Thickness || Distance - Radius > Step.To)
	{
		return false;
	}
	// A body half in the sector is in it.
	const double Margin = Distance > Radius ? FMath::RadiansToDegrees(FMath::Asin(Radius / Distance)) : UE_DOUBLE_BIG_NUMBER;
	const double Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(To.GetSafeNormal2D() | Step.Forward.GetSafeNormal2D(), -1.0, 1.0)));
	return Angle <= Step.HalfAngle + Margin;
}

AEnemyShockwave::AEnemyShockwave()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AEnemyShockwave::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyShockwave, StartTime);
	DOREPLIFETIME(AEnemyShockwave, Source);
}

AEnemyShockwave* AEnemyShockwave::Launch(const TSubclassOf<AEnemyShockwave> Class, AEnemyCharacter& Source, const FVector& Floor, const float Yaw)
{
	const FTransform Transform(FRotator(0.f, Yaw, 0.f), Floor);
	AEnemyShockwave* Wave = Class ? Source.GetWorld()->SpawnActorDeferred<AEnemyShockwave>(Class, Transform, &Source, &Source,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (Wave)
	{
		Wave->Source = &Source;
		Wave->StartTime = Wave->GetServerTime();
		Wave->ScaledDamage = Wave->Damage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Source.GetEnemyLevel());
		Source.GetDiedDelegate().AddUObject(Wave, &AEnemyShockwave::HandleSourceDied);
		Wave->FinishSpawning(Transform);
	}
	return Wave;
}

void AEnemyShockwave::HandleSourceDied(AEnemyCharacter* Dead)
{
	Destroy();
}

double AEnemyShockwave::GetServerTime() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

float AEnemyShockwave::GetFront() const
{
	return FMath::Clamp(static_cast<float>(GetServerTime() - StartTime) * Speed, 0.f, MaxDistance);
}

void AEnemyShockwave::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildBlocks();
	}
}

void AEnemyShockwave::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Front = GetFront();
	PlaceBlocks();
	if (HasAuthority())
	{
		HurtPlayers(LastFront, Front);
		LastFront = Front;
		if (Front >= MaxDistance)
		{
			Destroy();
		}
	}
}

void AEnemyShockwave::HurtPlayers(const float From, const float To)
{
	const FEnemyShockwaveStep Step{GetActorLocation(), GetActorForwardVector(), HalfAngle, From, To, Thickness, Height};
	for (APawn* Player : EnemyPrey::FindLiving(*GetWorld()))
	{
		IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Player);
		if (!Receiver || Hurt.Contains(Player))
		{
			continue;
		}
		const FVector Feet = Player->GetActorLocation() - FVector(0.0, 0.0, Player->GetSimpleCollisionHalfHeight());
		if (EnemyShockwaves::Touches(Step, Feet, Player->GetSimpleCollisionRadius()) && Reaches(Player->GetActorLocation()))
		{
			Hurt.Add(Player);
			FShotDamage Taken;
			Taken.Amounts.Add(ShootingTags::Damage_Type_Physical, ScaledDamage);
			Taken.Instigator = Source;
			Receiver->ReceiveShotDamage(Taken, FHitResult(Player, nullptr, Player->GetActorLocation(), (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()));
		}
	}
}

bool AEnemyShockwave::Reaches(const FVector& Point) const
{
	// At the wave's own height over the floor: low things stop it too.
	const FVector From = GetActorLocation() + FVector(0.0, 0.0, Height);
	const FVector To(Point.X, Point.Y, From.Z);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyShockwave), false, Source);
	FCollisionObjectQueryParams Level;
	Level.AddObjectTypesToQuery(ECC_WorldStatic);
	Level.AddObjectTypesToQuery(ECC_WorldDynamic);
	return !GetWorld()->LineTraceTestByObjectType(From, To, Level, Params);
}

void AEnemyShockwave::BuildBlocks()
{
	for (int32 Index = 0; Index < Blocks; ++Index)
	{
		UStaticMeshComponent* Block = EnemyShape::Make(*this, EEnemyLookShape::Cube, GetRootComponent());
		Block->SetCastShadow(false);
		Block->RegisterComponent();
		EnemyShape::Paint(EnemyShape::CreateMaterial(*Block), Color, Glow);
		BlockMeshes.Add(Block);
	}
	PlaceBlocks();
}

void AEnemyShockwave::PlaceBlocks() const
{
	const float Front = GetFront();
	const float Step = 2.f * HalfAngle / FMath::Max(1, Blocks);
	for (int32 Index = 0; Index < BlockMeshes.Num(); ++Index)
	{
		const FRotator Turn(0.f, 0.5f * Step * (2.f * Index + 1.f) - HalfAngle, 0.f);
		const FVector Location = Turn.RotateVector(FVector(Front, 0.0, 0.5f * Height));
		UStaticMeshComponent& Block = *BlockMeshes[Index];
		Block.SetRelativeLocationAndRotation(Location, Turn);
		Block.SetRelativeScale3D(EnemyShape::GetScale(Block, FVector(Thickness, 2.f * Front * FMath::Tan(FMath::DegreesToRadians(0.5f * Step)), Height)));
		Block.SetVisibility(Front > 0.f && Reaches(GetActorTransform().TransformPosition(Location)));
	}
}

#if WITH_EDITOR
EDataValidationResult AEnemyShockwave::IsDataValid(FDataValidationContext& Context) const
{
	if (HalfAngle <= 0.f || Speed <= 0.f || MaxDistance <= 0.f || Height <= 0.f || Thickness <= 0.f || Damage <= 0.f)
	{
		Context.AddError(INVTEXT("The wave hurts nobody: Half Angle, Speed, Max Distance, Height, Thickness, Damage."));
	}
	if (Color.GetLuminance() <= 0.f)
	{
		Context.AddError(INVTEXT("The wave cannot be seen: Color."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
