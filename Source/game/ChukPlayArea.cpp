// 축영(逐影) - 플레이 구역 경계

#include "ChukPlayArea.h"

#include "ChukInteractable.h"
#include "Components/SplineComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AChukPlayArea::AChukPlayArea()
{
	PrimaryActorTick.bCanEverTick = false;
	Outline = CreateDefaultSubobject<USplineComponent>(TEXT("Outline"));
	SetRootComponent(Outline);
	Outline->SetClosedLoop(true);
}

AChukPlayArea* AChukPlayArea::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AChukPlayArea> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

bool AChukPlayArea::IsInside(const FVector& Location) const
{
	const int32 Num = Outline ? Outline->GetNumberOfSplinePoints() : 0;
	if (Num < 3)
	{
		return true;
	}
	// 바닥 평면에서 반직선 교차 횟수로 안/밖 판정
	bool bInside = false;
	for (int32 i = 0, j = Num - 1; i < Num; j = i++)
	{
		const FVector A = Outline->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
		const FVector B = Outline->GetLocationAtSplinePoint(j, ESplineCoordinateSpace::World);
		if ((A.Y > Location.Y) != (B.Y > Location.Y))
		{
			const double CrossX = (B.X - A.X) * (Location.Y - A.Y) / (B.Y - A.Y) + A.X;
			if (Location.X < CrossX)
			{
				bInside = !bInside;
			}
		}
	}
	return bInside;
}

bool AChukPlayArea::CrossesBoundary(const FVector& Center, const FVector& Normal) const
{
	const FVector N = Normal.GetSafeNormal2D();
	return IsInside(Center + N * SideProbeDistance) != IsInside(Center - N * SideProbeDistance);
}

bool AChukPlayArea::CrossesBoundary(const FBox& DoorBounds) const
{
	const FVector Extent = DoorBounds.GetExtent();
	const FVector Normal = Extent.X < Extent.Y ? FVector::XAxisVector : FVector::YAxisVector;
	return CrossesBoundary(DoorBounds.GetCenter(), Normal);
}

void AChukPlayArea::BeginPlay()
{
	Super::BeginPlay();
	if (bLockExitDoors)
	{
		// 맵 일부(레벨 인스턴스)가 늦게 불러와져도 놓치지 않게 몇 번 반복
		GetWorldTimerManager().SetTimer(LockTimer, this, &AChukPlayArea::LockExitDoors, 1.f, true, 0.5f);
	}
}

void AChukPlayArea::LockExitDoors()
{
	int32 NewlyLocked = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Door = *It;
		if (!Door || LockedDoors.Contains(Door))
		{
			continue;
		}
		const FString ClassName = Door->GetClass()->GetName();
		bool bIsDoor = false;
		for (const FString& Keyword : DoorClassKeywords)
		{
			bIsDoor |= !Keyword.IsEmpty() && ClassName.Contains(Keyword);
		}
		if (!bIsDoor)
		{
			continue;
		}

		const FBox Bounds = Door->GetComponentsBoundingBox(false, true);
		if (!Bounds.IsValid || !CrossesBoundary(Bounds))
		{
			continue;
		}
		Door->Tags.AddUnique(LockedTag);
		LockedDoors.Add(Door);
		++NewlyLocked;
		UE_LOG(LogTemp, Log, TEXT("[ChukPlayArea] 구역 밖으로 나가는 문 잠금: %s (%.0f, %.0f)"),
			*Door->GetActorNameOrLabel(), Bounds.GetCenter().X, Bounds.GetCenter().Y);
	}
	if (NewlyLocked > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukPlayArea] 이번에 잠근 문 %d 개 (누적 %d 개)"), NewlyLocked, LockedDoors.Num());
	}
	if (++LockPasses >= 5)
	{
		GetWorldTimerManager().ClearTimer(LockTimer);
	}
}
