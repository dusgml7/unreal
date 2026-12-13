#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChukRoomGraphSubsystem.generated.h"

class AChukRoomVolume;
class AChukDoor;
class AChukEscapePoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukRoomGraphChanged);

USTRUCT()
struct FChukRoomEdge
{
	GENERATED_BODY()
	int32 To = INDEX_NONE;
	float Weight = 0.f;
	int32 Door = INDEX_NONE;
};

// 궁궐 방 그래프 (인접 리스트). 블루프린트: "Get ChukRoomGraphSubsystem" 노드로 꺼내 쓴다.
// 콘솔 chuk.RoomGraph.Debug 1 → 플레이 중 방·문 연결을 화면에 그림.
UCLASS()
class GAME_API UChukRoomGraphSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UChukRoomGraphSubsystem* Get(const UObject* WorldContext);

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Room")
	FChukRoomGraphChanged OnRoomGraphChanged;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	AChukRoomVolume* FindRoomAt(FVector Location);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	AChukRoomVolume* GetRoomOfActor(const AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	AChukRoomVolume* FindRoomById(FName RoomId);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukRoomVolume*> GetRooms();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukRoomVolume*> GetRoomsInZone(FName Zone);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukRoomVolume*> GetNeighborRooms(AChukRoomVolume* Room, bool bIncludeLocked = false);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukDoor*> GetDoors();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukEscapePoint*> GetEscapePoints();

	// 두 방 사이 최단 이동 거리(cm, 플로이드 표). 같은 방 0, 갈 수 없으면 -1. 잠긴 문은 못 지남
	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	float GetRoomDistance(AChukRoomVolume* From, AChukRoomVolume* To);

	// 디버그: 모든 방에서 다익스트라를 돌려 플로이드 표와 같은지 확인. 다르면 로그에 적고 false
	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	bool VerifyFloydWithDijkstra();

	// 다익스트라: 이 방에서 가까운 순서의 방 목록 (첫 번째 = 자기 자신, 갈 수 없는 방은 빠짐)
	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukRoomVolume*> GetRoomsInDistanceOrder(AChukRoomVolume* From);

	// 다익스트라: From → To 최단 경로의 방 순서 (From, ..., To). 갈 수 없으면 빈 목록
	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	TArray<AChukRoomVolume*> GetShortestRoomPath(AChukRoomVolume* From, AChukRoomVolume* To);

	// 두 방 사이 칸 수(지나는 문 개수, BFS). 같은 방 0, 갈 수 없으면 -1. 잠긴 문은 못 지남
	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	int32 GetRoomHopCount(AChukRoomVolume* From, AChukRoomVolume* To);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	void RebuildGraph();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	bool HasRooms();

	void MarkDirty();
	void NotifyDoorChanged(AChukDoor* Door);

	int32 GetRoomIndex(const AChukRoomVolume* Room);
	int32 NumRooms() const { return Rooms.Num(); }
	AChukRoomVolume* GetRoomByIndex(int32 Index) const;
	const TArray<FChukRoomEdge>& GetEdges(int32 Room) const { return Adjacency[Room]; }
	bool IsEdgeOpen(const FChukRoomEdge& Edge) const;
	TArray<TArray<int32>> GetOpenNeighbors();
	TArray<TArray<struct FChukWeightedEdge>> GetOpenWeightedGraph();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void EnsureBuilt();
	void Build(bool bReport);
	void ReportProblems();
	void DrawDebug();
	void RecomputeFloyd();
	TArray<float> FloydDist;

	TArray<TWeakObjectPtr<AChukRoomVolume>> Rooms;
	TArray<TWeakObjectPtr<AChukDoor>> Doors;
	TArray<TWeakObjectPtr<AChukEscapePoint>> EscapePoints;
	TArray<TArray<FChukRoomEdge>> Adjacency;
	TMap<TWeakObjectPtr<AChukRoomVolume>, int32> IndexOfRoom;
	TArray<FString> Problems;
	bool bDirty = true;
	FTimerHandle BuildTimer;
	FTimerHandle DebugTimer;
};
