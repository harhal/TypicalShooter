#include "GameLoop/ApplyGameLoopContentCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerStart.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/LobbyRunLift.h"
#include "GameLoop/LobbyStation.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "Misc/PackageName.h"

namespace GameLoopContent
{
	FString ObjectPath(const TCHAR* PackagePath)
	{
		return FString::Printf(TEXT("%s.%s"), PackagePath, *FPackageName::GetShortName(PackagePath));
	}

	/** A 30 x 30 m grey plate, its top at z = 0. */
	void AddFloor(UWorld& World)
	{
		AStaticMeshActor* Floor = World.SpawnActor<AStaticMeshActor>(FVector(0.0, 0.0, -10.0), FRotator::ZeroRotator);
		Floor->SetActorLabel(TEXT("LobbyFloor"));
		Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Floor->SetActorScale3D(FVector(30.0, 30.0, 0.2));
	}

	/** The stations in an arc 8 m in front of the player start (it looks along +X), facing it. */
	void AddStations(UWorld& World)
	{
		const ELobbyStationKind Kinds[] = {ELobbyStationKind::MetaShop, ELobbyStationKind::Wardrobe, ELobbyStationKind::Npc,
			ELobbyStationKind::Archive, ELobbyStationKind::Contracts};
		const int32 Count = UE_ARRAY_COUNT(Kinds);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double Angle = FMath::DegreesToRadians(-60.0 + 120.0 * Index / (Count - 1));
			const FVector Location(800.0 * FMath::Cos(Angle), 800.0 * FMath::Sin(Angle), 75.0);
			const FRotator Facing = (-Location * FVector(1.0, 1.0, 0.0)).Rotation();
			ALobbyStation* Station = World.SpawnActor<ALobbyStation>(Location, Facing);
			Station->Kind = Kinds[Index];
			Station->SetActorLabel(TEXT("Station_") + LobbyStations::GetDefaultName(Kinds[Index]).ToString().Replace(TEXT(" "), TEXT("")));
		}
	}

	bool MakeLobbyMap()
	{
		if (FPackageName::DoesPackageExist(LobbyMapPath))
		{
			UE_LOG(LogTypicalShooter, Display, TEXT("ApplyGameLoopContent: %s exists, kept"), LobbyMapPath);
			return true;
		}
		UWorld* World = LevelGenContent::CreateMap(LobbyMapPath, FVector::ZeroVector);
		AddFloor(*World);
		AddStations(*World);
		ALobbyRunLift* Lift = World->SpawnActor<ALobbyRunLift>(FVector(-900.0, 0.0, 150.0), FRotator::ZeroRotator);
		Lift->SetActorLabel(TEXT("RunLift"));
		const bool bSaved = LevelGenContent::SaveMap(*World);
		World->DestroyWorld(false);
		return bSaved;
	}

	void ApplySettings()
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		Settings->LobbyMap = FSoftObjectPath(ObjectPath(LobbyMapPath));
		Settings->RunMap = FSoftObjectPath(ObjectPath(RunMapPath));
		Settings->TryUpdateDefaultConfigFile();
		UE_LOG(LogTypicalShooter, Display, TEXT("ApplyGameLoopContent: lobby %s, run map %s"),
			*Settings->LobbyMap.ToString(), *Settings->RunMap.ToString());
	}
}

int32 UApplyGameLoopContentCommandlet::Main(const FString& Params)
{
	const bool bMap = GameLoopContent::MakeLobbyMap();
	if (bMap)
	{
		GameLoopContent::ApplySettings();
	}
	return bMap ? 0 : 1;
}

#else

int32 UApplyGameLoopContentCommandlet::Main(const FString& Params)
{
	return 1;
}

#endif
