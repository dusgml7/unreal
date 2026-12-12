// 축영(逐影) - 아이템 랜덤 생성 지점 / 생성기 (실내·실외 구분 + 리스폰)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukItemSpawnPoint.generated.h"

class AChukItemPickup;
class AChukItemSpawnPoint;
class UArrowComponent;
class UBillboardComponent;

/** 생성 지점이 건물 안인지 밖인지 */
UENUM(BlueprintType)
enum class EChukSpawnZone : uint8
{
	Any		UMETA(DisplayName = "상관없음"),
	Indoor	UMETA(DisplayName = "실내 (건물 안)"),
	Outdoor	UMETA(DisplayName = "실외 (건물 밖)")
};

/**
 * 아이템이 생길 수 있는 자리 표시. 레벨에 여러 개 배치만 하면 된다 (게임 중에는 안 보임).
 * 실제 생성은 레벨에 하나 놓는 AChukItemSpawner 가 한다.
 *
 * ■ 사용법: Place Actors 패널에서 "Chuk Item Spawn Point" 검색 → 궁 안 여기저기에 끌어다 놓기.
 *   - 화살표 방향 = 생성될 아이템의 방향.
 *   - Zone: 실내(건물 안) / 실외(건물 밖). 화살표 색 = 파랑(실내) / 초록(실외) / 회색(상관없음).
 *     "상관없음" 지점은 실내·실외 아이템 모두에게 쓰이므로, 배치 후 꼭 실내/실외를 정해 주는 게 좋다.
 *   - Details 의 [실내/실외 자동 판정] 버튼: 위로 선을 쏴서 지붕에 맞으면 실내, 안 맞으면 실외로 지정.
 *     (지붕 메시에 콜리전이 없으면 실외로 나오므로 그때는 손으로 고친다)
 *   - [바닥에 붙이기] 버튼: 아래 바닥 높이에 맞춘다.
 */
UCLASS()
class GAME_API AChukItemSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AChukItemSpawnPoint();

	/** 이 지점이 건물 안(실내)인지 밖(실외)인지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	EChukSpawnZone Zone = EChukSpawnZone::Any;

	/** 이 지점에 생성될 수 있는 아이템 종류. 비워 두면 아무 아이템이나 가능 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	TArray<TSubclassOf<AChukItemPickup>> AllowedPickupClasses;

	/** 자동 판정 때 위로 몇 cm 까지 지붕을 찾을지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn|Editor", meta = (ClampMin = "100"))
	float RoofCheckHeight = 2000.f;

	bool AllowsClass(TSubclassOf<AChukItemPickup> PickupClass) const;

	/** 원하는 구역(Wanted)에 이 지점을 쓸 수 있는지. 둘 중 하나라도 "상관없음"이면 가능 */
	bool MatchesZone(EChukSpawnZone Wanted) const;

	/** 위로 선을 쏴서 지붕이 있으면 실내, 없으면 실외로 Zone 을 정한다 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chuk|Spawn", meta = (DisplayName = "실내/실외 자동 판정"))
	void AutoDetectZone();

	/** 아래로 선을 쏴서 바닥 높이에 맞춘다 */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chuk|Spawn", meta = (DisplayName = "바닥에 붙이기"))
	void SnapToFloor();

	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void UpdateEditorColor();

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;

	UPROPERTY()
	TObjectPtr<UArrowComponent> Arrow;
#endif
};

/** 생성기에서 아이템 한 종류를 몇 개 만들지 + 다시 생기는 규칙 */
USTRUCT(BlueprintType)
struct FChukSpawnEntry
{
	GENERATED_BODY()

	/** 생성할 아이템 블루프린트 (예: BP_Pickup_OilLamp, BP_Hazard_StrawDoll) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AChukItemPickup> PickupClass;

	/** 맵에 동시에 있는 개수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0"))
	int32 Count = 1;

	/** 어느 구역의 지점에 생성할지 (제웅·쥐 사체 = 실외, 등잔 = 실내) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EChukSpawnZone Zone = EChukSpawnZone::Any;

	/** 켜면 줍거나 발동해서 사라진 뒤 일정 시간이 지나면 다른 랜덤 자리에 다시 생긴다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
	bool bRespawn = false;

	/** 사라진 뒤 다시 생기기까지 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn", ClampMin = "1", Units = "Seconds"))
	float RespawnDelay = 60.f;

	/** 위 시간에 ± 로 더하는 랜덤 폭(초). 15 면 60초 → 45~75초 사이 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn", ClampMin = "0", Units = "Seconds"))
	float RespawnRandomRange = 15.f;

	/** 켜면 난이도(찾은 유품 수)가 오를수록 더 빨리 다시 생긴다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn"))
	bool bFasterWithDifficulty = false;

	/**
	 * 난이도 1단계마다 리스폰 시간에 곱하는 값. 0.85 면 단계마다 15% 빨라짐
	 * (난이도 4 = 0.85^4 ≈ 0.52배 → 60초가 약 31초)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn && bFasterWithDifficulty", ClampMin = "0.1", ClampMax = "1"))
	float DifficultyDelayMultiplier = 0.85f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FChukItemSpawnedEvent, AChukItemPickup*, Item, AChukItemSpawnPoint*, Point, bool, bIsRespawn);

/**
 * 게임 시작 시 레벨의 AChukItemSpawnPoint 중에서 랜덤으로 골라 아이템을 생성하고,
 * (Respawn 을 켠 종류는) 사라지면 일정 시간 뒤 다른 랜덤 자리에 다시 생성한다.
 * 한 지점에는 아이템 하나만 생긴다. 지점이 모자라면 생길 수 있는 만큼만 생기고 로그에 경고.
 *
 * ■ 사용법
 *   1. Place Actors 에서 "Chuk Item Spawner" 를 레벨에 하나 놓는다 (위치는 상관없음).
 *   2. Details 의 Spawn Entries 에 [+] → Pickup Class, Count, Zone, Respawn 설정.
 *      개수·시간은 여기 숫자만 바꾸면 된다 (다시 빌드할 필요 없음).
 *   3. [지점 점검] 버튼으로 구역별 지점 수와 부족한 종류를 확인.
 *
 * ■ 리스폰 규칙
 *   - 아이템 액터가 사라지는 순간(등잔 = 주웠을 때, 제웅·쥐 = 보고 발동했을 때)을 신호로 삼는다.
 *     → 제웅·쥐 블루프린트(ChukSightHazard)는 Destroy After Seen 이 켜져 있어야 한다.
 *   - 다시 생길 자리: 같은 구역의 빈 지점 중 · 방금 비운 자리 아님 · 플레이어에게서 Min Distance From Player 이상
 *     · (Avoid Player View 면) 플레이어 화면에 보이지 않는 곳. 조건에 맞는 곳이 없으면 Retry Interval 뒤 다시 시도.
 *   - 유품 4개를 모두 찾으면(최종 추격) 리스폰이 멈춘다 (Stop Respawn On Final Chase).
 *   - 세이브에는 저장하지 않는다 (불러오면 새로 랜덤 배치).
 */
UCLASS()
class GAME_API AChukItemSpawner : public AActor
{
	GENERATED_BODY()

public:
	AChukItemSpawner();

	/** 켜면 지점이 마루(올린 바닥) 밑 땅에 있을 때 마루 위로 올려서 아이템을 만든다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bLiftAboveRaisedFloor = true;

	/** 지점 바로 위 이 높이(cm) 안에 바닥이 있으면 마루 밑으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "bLiftAboveRaisedFloor", ClampMin = "10"))
	float MaxRaisedFloorHeight = 250.f;

	/** 생성할 아이템 목록 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	TArray<FChukSpawnEntry> SpawnEntries;

	/** 켜면 게임 시작 시 자동으로 생성 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	bool bSpawnOnBeginPlay = true;

	/** 다시 생길 때 플레이어와 최소 이 거리(cm) 이상 떨어진 지점만 고른다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn", meta = (ClampMin = "0", Units = "Centimeters"))
	float MinDistanceFromPlayer = 1500.f;

	/** 켜면 플레이어 화면에 보이는 지점에는 다시 생기지 않는다 (눈앞에서 갑자기 나타나는 것 방지) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn")
	bool bAvoidPlayerView = true;

	/** 조건에 맞는 지점이 없을 때 다시 시도하는 간격(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn", meta = (ClampMin = "0.5", Units = "Seconds"))
	float RetryInterval = 5.f;

	/** 켜면 유품 4개를 모두 찾았을 때(최종 추격 시작) 리스폰을 멈춘다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn")
	bool bStopRespawnOnFinalChase = true;

	/** 켜면 생성·리스폰될 때마다 Output Log 에 어느 지점에 생겼는지 남긴다 (테스트용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bLogSpawns = true;

	/** 아이템이 생성되거나 다시 생겼을 때 (소리·연출 연결용) */
	UPROPERTY(BlueprintAssignable, Category = "Chuk|Spawn")
	FChukItemSpawnedEvent OnItemSpawned;

	/** 랜덤 생성 실행 (게임 시작 시 자동). 생성된 아이템 목록을 돌려줌 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Spawn")
	TArray<AChukItemPickup*> SpawnItems();

	/** 리스폰 멈춤 (멈춘 동안 사라진 아이템은 Resume 때 다시 생김) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Respawn")
	void StopRespawning();

	/** 리스폰 다시 시작 */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Respawn")
	void ResumeRespawning();

	UFUNCTION(BlueprintPure, Category = "Chuk|Respawn")
	bool IsRespawning() const { return !bRespawnStopped; }

	/** 레벨의 생성 지점 수(구역별)와 종류별로 쓸 수 있는 지점 수를 보여 준다 */
	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "지점 점검"))
	void CheckSpawnPoints();

	/** Zone 이 "상관없음"인 지점만 골라 실내/실외를 자동 판정 (이미 정한 지점은 그대로 둠) */
	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "레벨 전체 실내/실외 자동 판정"))
	void AutoDetectAllZones();

	/** 레벨의 모든 생성 지점을 바닥에 붙인다 */
	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "레벨 전체 바닥에 붙이기"))
	void SnapAllPointsToFloor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** 지금 맵에 있는 아이템 하나의 정보 */
	struct FActiveSpawn
	{
		int32 EntryIndex = INDEX_NONE;
		TWeakObjectPtr<AChukItemSpawnPoint> Point;
	};

	/** 지금 맵에 있는 아이템 → (종류 번호, 지점) */
	TMap<const AActor*, FActiveSpawn> ActiveSpawns; // 키로만 쓰고 역참조하지 않음

	/** 아이템이 있는 지점 */
	TSet<TWeakObjectPtr<AChukItemSpawnPoint>> OccupiedPoints;

	/** 레벨의 모든 생성 지점 (시작 시 수집) */
	TArray<TWeakObjectPtr<AChukItemSpawnPoint>> AllPoints;

	/** 멈춘 동안 생기지 못한 아이템 수 (종류 번호별) */
	TMap<int32, int32> DeferredRespawns;

	bool bRespawnStopped = false;
	bool bShuttingDown = false;

	void CollectPoints();
	AChukItemPickup* SpawnAt(int32 EntryIndex, AChukItemSpawnPoint* Point, bool bIsRespawn);
	void ScheduleRespawn(int32 EntryIndex, AChukItemSpawnPoint* FreedPoint, float Delay);
	void TryRespawn(int32 EntryIndex, TWeakObjectPtr<AChukItemSpawnPoint> FreedPoint);
	AChukItemSpawnPoint* PickRespawnPoint(int32 EntryIndex, const AChukItemSpawnPoint* FreedPoint) const;
	float CalcRespawnDelay(const FChukSpawnEntry& Entry) const;
	bool IsVisibleToPlayer(const FVector& Location) const;

	UFUNCTION()
	void HandleSpawnedActorDestroyed(AActor* DestroyedActor);

	UFUNCTION()
	void HandleAllRelicsFound();

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};
