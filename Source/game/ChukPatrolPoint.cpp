#include "ChukPatrolPoint.h"
#include "ChukRoomGraphSubsystem.h"
#include "ChukHideSpot.h"
#include "ChukSisterSpawnPoint.h"
#include "Components/ArrowComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AChukPatrolPoint::AChukPatrolPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
#if WITH_EDITORONLY_DATA
	if (UArrowComponent* Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow")))
	{
		Arrow->SetupAttachment(Root);
		Arrow->ArrowColor = FColor(255, 60, 200);
		Arrow->ArrowSize = 1.5f;
	}
#endif
}

TArray<FVector> AChukPatrolPoint::GatherLocations(const UObject* WorldContext)
{
	TArray<FVector> Out;
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World) return Out;
	for (TActorIterator<AChukPatrolPoint> It(World); It; ++It) Out.Add(It->GetActorLocation());
	if (Out.Num() > 0) return Out;

	for (TActorIterator<AChukHideSpot> It(World); It; ++It) Out.Add(It->GetActorLocation());
	for (TActorIterator<AChukSisterSpawnPoint> It(World); It; ++It) Out.Add(It->GetActorLocation());
	static bool bLogged = false;
	if (!bLogged)
	{
		bLogged = true;
		UE_LOG(LogTemp, Log, TEXT("[ChukPatrol] 배회 지점(ChukPatrolPoint)이 없어 숨는 곳 + 자매 생성 지점 %d 곳을 대신 씀"), Out.Num());
	}
	return Out;
}

float AChukPatrolPoint::Distance(const UObject* WorldContext, const FVector& A, const FVector& B)
{
	if (UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(WorldContext))
	{
		if (Graph->HasRooms())
		{
			const float D = Graph->GetRoomDistance(Graph->FindRoomAt(A), Graph->FindRoomAt(B));
			// 다른 방이면 방 거리 + 직선거리 조금 (같은 방 안 지점끼리도 구분되게). 같은 방·방 밖은 직선거리
			if (D > 0.f) return D + FVector::Dist(A, B) * 0.01f;
		}
	}
	return FVector::Dist(A, B);
}

TArray<float> AChukPatrolPoint::DistanceTable(const UObject* WorldContext, const TArray<FVector>& Points)
{
	const int32 N = Points.Num();
	TArray<float> Dist;
	Dist.SetNumZeroed(N * N);
	for (int32 i = 0; i < N; ++i)
	{
		for (int32 j = i + 1; j < N; ++j) Dist[i * N + j] = Dist[j * N + i] = Distance(WorldContext, Points[i], Points[j]);
	}
	return Dist;
}
