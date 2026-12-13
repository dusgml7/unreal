#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukPatrolPoint.generated.h"

// 자매 배회(순찰) 지점. 맵에 하나도 없으면 숨는 곳 + 자매 생성 지점 위치를 대신 쓴다.
UCLASS(Blueprintable)
class GAME_API AChukPatrolPoint : public AActor
{
	GENERATED_BODY()

public:
	AChukPatrolPoint();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Patrol")
	TObjectPtr<USceneComponent> Root;

	// 모든 배회 지점 위치. 맵에 배회 지점이 없으면 숨는 곳 + 자매 생성 지점 (폴백, 로그 한 번)
	static TArray<FVector> GatherLocations(const UObject* WorldContext);

	// 두 지점 사이 거리: 둘 다 방 안이고 이어져 있으면 플로이드 방 거리, 아니면 직선거리
	static float Distance(const UObject* WorldContext, const FVector& A, const FVector& B);

	// 지점 N 개의 N×N 거리 표 (행 우선)
	static TArray<float> DistanceTable(const UObject* WorldContext, const TArray<FVector>& Points);
};
