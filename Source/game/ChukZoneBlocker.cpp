// 축영(逐影) - 구역 막기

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
	Box->SetUseSystemDefaultObstacleAreaClass();	// 기본 = 갈 수 없는 곳(NavArea_Null)
}

void AChukZoneBlocker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// 자매를 막는 상자만 길찾기에서 빠진다
	Box->SetCanEverAffectNavigation(bBlockSisters && bAffectNavigation);
	Box->ShapeColor = bBlockPlayer ? (bBlockSisters ? FColor(255, 120, 0) : FColor(255, 220, 0)) : FColor(255, 80, 200);
}

void AChukZoneBlocker::BeginPlay()
{
	Super::BeginPlay();
	ApplyRules();
	GetWorldTimerManager().SetTimer(RefreshTimer, this, &AChukZoneBlocker::Refresh, RefreshInterval, true);
}

void AChukZoneBlocker::ApplyRules()
{
	// 자매를 안 막는 상자: 자매가 통과하는 태그를 붙인다 (Chuk Sister Base 의 Pass Through Tag)
	if (!bBlockSisters)
	{
		Tags.AddUnique(TEXT("ChukDoor"));
	}
	Refresh();
}

void AChukZoneBlocker::Refresh()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 최종 추격전부터는 끈다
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

	// 플레이어를 안 막는 상자: 플레이어 캡슐이 이 상자를 무시
	if (!bBlockPlayer)
	{
		if (ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0))
		{
			Player->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
		}
	}

	// 자매를 안 막는 상자: 이미 나온 자매 캡슐도 무시하게
	if (!bBlockSisters)
	{
		for (TActorIterator<AChukSisterBase> It(World); It; ++It)
		{
			It->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
		}
	}

	// 상자 안 문 잠금
	if (bLockDoorsInside && !LockedTag.IsNone())
	{
		const FBox Bounds = Box->Bounds.GetBox();
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (Actor == this || !Actor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass()))
			{
				continue;
			}
			if (Bounds.IsInsideOrOn(Actor->GetActorLocation()))
			{
				Actor->Tags.AddUnique(LockedTag);
			}
		}
	}
}
