#include "ChukZoneBlocker.h"

#include "ChukGameDirector.h"
#include "ChukInteractable.h"
#include "ChukSisterBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AChukZoneBlocker::AChukZoneBlocker()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(200.f, 200.f, 400.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box->SetCollisionObjectType(ECC_WorldStatic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Box->SetGenerateOverlapEvents(false);
	Box->ShapeColor = FColor(255, 120, 0);
	Box->SetHiddenInGame(true);
	Box->bDynamicObstacle = true;
	Box->SetUseSystemDefaultObstacleAreaClass();
}

void AChukZoneBlocker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Box->SetCanEverAffectNavigation(bBlockSisters && bAffectNavigation);
	Box->ShapeColor = bBlockPlayer ? (bBlockSisters ? FColor(255, 120, 0) : FColor(255, 220, 0)) : FColor(255, 80, 200);
}

void AChukZoneBlocker::BeginPlay()
{
	Super::BeginPlay();
	ApplyRules();
	LockScanUntil = GetWorld()->GetTimeSeconds() + 15.f;
	GetWorldTimerManager().SetTimer(RefreshTimer, this, &AChukZoneBlocker::Refresh, RefreshInterval, true);
}

void AChukZoneBlocker::ApplyRules()
{
	if (!bBlockSisters) Tags.AddUnique(TEXT("ChukDoor"));
	Refresh();
}

void AChukZoneBlocker::Refresh()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (bOnlyBeforeFinalChase)
	{
		bool bChase = false;
		for (TActorIterator<AChukGameDirector> It(World); It; ++It)
		{
			bChase = It->GetPhase() == EChukGamePhase::FinalChase;
			break;
		}
		Box->SetCollisionEnabled(bChase ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (!bBlockPlayer)
	{
		if (ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0)) Player->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
	}

	if (!bBlockSisters)
	{
		for (TActorIterator<AChukSisterBase> It(World); It; ++It) It->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
	}

	if (bLockDoorsInside && !LockedTag.IsNone() && World->GetTimeSeconds() < LockScanUntil)
	{
		const FBox Bounds = Box->Bounds.GetBox();
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (Actor == this || !Actor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass())) continue;
			if (Bounds.IsInsideOrOn(Actor->GetActorLocation())) Actor->Tags.AddUnique(LockedTag);
		}
	}
}
