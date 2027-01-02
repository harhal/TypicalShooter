#include "OfficeWorkers/OfficeWorker.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Content/ProblemText.h"
#include "Engine/CollisionProfile.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "OfficeWorkers/OfficeWorkerActivity.h"
#include "OfficeWorkers/OfficeWorkerDressing.h"
#include "Materialization/MaterializationComponent.h"
#include "OfficeWorkers/OfficeWorkerKit.h"
#include "OfficeWorkers/OfficeWorkerLooks.h"

AOfficeWorker::AOfficeWorker()
{
	bReplicates = true;
	SetReplicatingMovement(true);

	Materialization = CreateDefaultSubobject<UMaterializationComponent>(TEXT("Materialization"));

	Obstacle = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Obstacle"));
	Obstacle->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Obstacle->SetCanEverAffectNavigation(true);
	Obstacle->CanCharacterStepUpOn = ECB_No;
	SetRootComponent(Obstacle);

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Obstacle);
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	Hair = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Hair"));
	Beard = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Beard"));
	Glasses = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Glasses"));
	Accessory = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Accessory"));
	NeckImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NeckImplant"));
	HeadImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeadImplant"));
	EyeImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("EyeImplant"));
	JawImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("JawImplant"));
	ArmImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ArmImplant"));
	LegImplant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("LegImplant"));
	for (USkeletalMeshComponent* Part : {Hair.Get(), Beard.Get(), Glasses.Get(), Accessory.Get(), NeckImplant.Get(), HeadImplant.Get(), EyeImplant.Get(),
		JawImplant.Get(), ArmImplant.Get(), LegImplant.Get()})
	{
		Part->SetupAttachment(Body);
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	}
}

void AOfficeWorker::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AOfficeWorker, Look);
	DOREPLIFETIME(AOfficeWorker, Activity);
	DOREPLIFETIME(AOfficeWorker, bNeckGlowing);
	DOREPLIFETIME(AOfficeWorker, bLed);
}

void AOfficeWorker::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && !Look.IsPicked())
	{
		PickLook(Seed != 0 ? Seed : FMath::Rand());
	}
}

void AOfficeWorker::PickLook(int32 WithSeed)
{
	if (HasAuthority() && ensure(Kit))
	{
		Look = OfficeWorkerLooks::Pick(*Kit, HandSet, WithSeed);
		OnRep_Look();
	}
}

void AOfficeWorker::SetActivity(UOfficeWorkerActivity* NewActivity)
{
	if (HasAuthority())
	{
		Activity = NewActivity;
	}
}

void AOfficeWorker::SetNeckGlowing(bool bGlowing)
{
	if (HasAuthority() && bNeckGlowing != bGlowing)
	{
		bNeckGlowing = bGlowing;
		OnRep_NeckGlowing();
	}
}

void AOfficeWorker::SetLed(const bool bNowLed)
{
	if (HasAuthority())
	{
		bLed = bNowLed;
	}
}

USkeletalMeshComponent* AOfficeWorker::GetPartMesh(EOfficeWorkerSlot Slot) const
{
	switch (Slot)
	{
	case EOfficeWorkerSlot::Hair: return Hair;
	case EOfficeWorkerSlot::Beard: return Beard;
	case EOfficeWorkerSlot::Glasses: return Glasses;
	case EOfficeWorkerSlot::Accessory: return Accessory;
	case EOfficeWorkerSlot::NeckImplant: return NeckImplant;
	case EOfficeWorkerSlot::HeadImplant: return HeadImplant;
	case EOfficeWorkerSlot::EyeImplant: return EyeImplant;
	case EOfficeWorkerSlot::JawImplant: return JawImplant;
	case EOfficeWorkerSlot::ArmImplant: return ArmImplant;
	case EOfficeWorkerSlot::LegImplant: return LegImplant;
	default: return Body;
	}
}

void AOfficeWorker::OnRep_Look()
{
	if (Kit && Look.IsPicked())
	{
		OfficeWorkerDressing::Dress(*this, *Kit, Look);
		// Dressing brings new materials, and the light may have come over the network before the look.
		OnRep_NeckGlowing();
	}
}

void AOfficeWorker::OnRep_NeckGlowing()
{
	if (Kit && Look.IsPicked())
	{
		OfficeWorkerDressing::LightNeck(*this, *Kit, bNeckGlowing);
	}
}

#if WITH_EDITOR
EDataValidationResult AOfficeWorker::IsDataValid(FDataValidationContext& Context) const
{
	if (!Kit)
	{
		Context.AddError(FText::FromString(PROBLEM_TEXT(TEXT("The office worker has no kit of parts"))));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Kit ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
#endif
