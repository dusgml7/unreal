#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukItemSpawnPoint.generated.h"

class AChukItemPickup;
class AChukItemSpawnPoint;
class UArrowComponent;
class UBillboardComponent;

UENUM(BlueprintType)
enum class EChukSpawnZone : uint8
{
	Any		UMETA(DisplayName = "상관없음"),
	Indoor	UMETA(DisplayName = "실내 (건물 안)"),
	Outdoor	UMETA(DisplayName = "실외 (건물 밖)")
};

UCLASS()
class GAME_API AChukItemSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AChukItemSpawnPoint();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	EChukSpawnZone Zone = EChukSpawnZone::Any;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	TArray<TSubclassOf<AChukItemPickup>> AllowedPickupClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn|Editor", meta = (ClampMin = "100"))
	float RoofCheckHeight = 2000.f;

	bool AllowsClass(TSubclassOf<AChukItemPickup> PickupClass) const;

	bool MatchesZone(EChukSpawnZone Wanted) const;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Chuk|Spawn", meta = (DisplayName = "실내/실외 자동 판정"))
	void AutoDetectZone();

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

USTRUCT(BlueprintType)
struct FChukSpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AChukItemPickup> PickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0"))
	int32 Count = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EChukSpawnZone Zone = EChukSpawnZone::Any;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn")
	bool bRespawn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn", ClampMin = "1", Units = "Seconds"))
	float RespawnDelay = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn", ClampMin = "0", Units = "Seconds"))
	float RespawnRandomRange = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn"))
	bool bFasterWithDifficulty = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Respawn", meta = (EditCondition = "bRespawn && bFasterWithDifficulty", ClampMin = "0.1", ClampMax = "1"))
	float DifficultyDelayMultiplier = 0.85f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FChukItemSpawnedEvent, AChukItemPickup*, Item, AChukItemSpawnPoint*, Point, bool, bIsRespawn);

UCLASS()
class GAME_API AChukItemSpawner : public AActor
{
	GENERATED_BODY()

public:
	AChukItemSpawner();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool bLiftAboveRaisedFloor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "bLiftAboveRaisedFloor", ClampMin = "10"))
	float MaxRaisedFloorHeight = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	TArray<FChukSpawnEntry> SpawnEntries;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Spawn")
	bool bSpawnOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn", meta = (ClampMin = "0", Units = "Centimeters"))
	float MinDistanceFromPlayer = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn")
	bool bAvoidPlayerView = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn", meta = (ClampMin = "0.5", Units = "Seconds"))
	float RetryInterval = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Respawn")
	bool bStopRespawnOnFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bLogSpawns = true;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Spawn")
	FChukItemSpawnedEvent OnItemSpawned;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Spawn")
	TArray<AChukItemPickup*> SpawnItems();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Respawn")
	void StopRespawning();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Respawn")
	void ResumeRespawning();

	UFUNCTION(BlueprintPure, Category = "Chuk|Respawn")
	bool IsRespawning() const { return !bRespawnStopped; }

	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "지점 점검"))
	void CheckSpawnPoints();

	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "레벨 전체 실내/실외 자동 판정"))
	void AutoDetectAllZones();

	UFUNCTION(CallInEditor, Category = "Chuk|Spawn", meta = (DisplayName = "레벨 전체 바닥에 붙이기"))
	void SnapAllPointsToFloor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FActiveSpawn
	{
		int32 EntryIndex = INDEX_NONE;
		TWeakObjectPtr<AChukItemSpawnPoint> Point;
	};

	TMap<const AActor*, FActiveSpawn> ActiveSpawns;

	TSet<TWeakObjectPtr<AChukItemSpawnPoint>> OccupiedPoints;

	TArray<TWeakObjectPtr<AChukItemSpawnPoint>> AllPoints;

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
