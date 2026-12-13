#include "ChukRoomGraphSubsystem.h"
#include "ChukAlgorithms.h"
#include "ChukDoor.h"
#include "ChukEscapePoint.h"
#include "ChukRoomVolume.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

static TAutoConsoleVariable<int32> CVarChukRoomGraphDebug(TEXT("chuk.RoomGraph.Debug"), 0, TEXT("1 = 방 그래프를 화면에 그림"));

UChukRoomGraphSubsystem* UChukRoomGraphSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UChukRoomGraphSubsystem>() : nullptr;
}

bool UChukRoomGraphSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UChukRoomGraphSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	MarkDirty();
	InWorld.GetTimerManager().SetTimer(DebugTimer, FTimerDelegate::CreateUObject(this, &UChukRoomGraphSubsystem::DrawDebug), 0.5f, true);
}

void UChukRoomGraphSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BuildTimer);
		World->GetTimerManager().ClearTimer(DebugTimer);
	}
	Super::Deinitialize();
}

void UChukRoomGraphSubsystem::MarkDirty()
{
	bDirty = true;
	// 레벨 인스턴스가 늦게 뜰 수 있어 마지막 등록 0.5초 뒤 한 번만 검사·경고
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(BuildTimer, FTimerDelegate::CreateUObject(this, &UChukRoomGraphSubsystem::Build, true), 0.5f, false);
	}
}

void UChukRoomGraphSubsystem::NotifyDoorChanged(AChukDoor* Door)
{
	EnsureBuilt();
	RecomputeFloyd();
	OnRoomGraphChanged.Broadcast();
}

void UChukRoomGraphSubsystem::RecomputeFloyd()
{
	FChukAlgorithms::FloydWarshall(GetOpenWeightedGraph(), FloydDist);
}

TArray<TArray<FChukWeightedEdge>> UChukRoomGraphSubsystem::GetOpenWeightedGraph()
{
	EnsureBuilt();
	TArray<TArray<FChukWeightedEdge>> Out;
	Out.SetNum(Adjacency.Num());
	for (int32 i = 0; i < Adjacency.Num(); ++i)
	{
		for (const FChukRoomEdge& Edge : Adjacency[i])
		{
			if (IsEdgeOpen(Edge)) Out[i].Add({ Edge.To, Edge.Weight });
		}
	}
	return Out;
}

TArray<AChukRoomVolume*> UChukRoomGraphSubsystem::GetRoomsInDistanceOrder(AChukRoomVolume* From)
{
	TArray<AChukRoomVolume*> Out;
	const int32 S = GetRoomIndex(From);
	if (S == INDEX_NONE) return Out;
	TArray<float> Dist;
	TArray<int32> Prev, Order;
	FChukAlgorithms::Dijkstra(GetOpenWeightedGraph(), S, Dist, Prev, &Order);
	for (const int32 i : Order) Out.Add(GetRoomByIndex(i));
	return Out;
}

TArray<AChukRoomVolume*> UChukRoomGraphSubsystem::GetShortestRoomPath(AChukRoomVolume* From, AChukRoomVolume* To)
{
	TArray<AChukRoomVolume*> Out;
	const int32 S = GetRoomIndex(From);
	const int32 T = GetRoomIndex(To);
	if (S == INDEX_NONE || T == INDEX_NONE) return Out;
	TArray<float> Dist;
	TArray<int32> Prev;
	FChukAlgorithms::Dijkstra(GetOpenWeightedGraph(), S, Dist, Prev);
	if (Dist[T] >= FChukAlgorithms::Infinity) return Out;
	for (int32 v = T; v != INDEX_NONE; v = Prev[v]) Out.Insert(GetRoomByIndex(v), 0);
	return Out;
}

bool UChukRoomGraphSubsystem::VerifyFloydWithDijkstra()
{
	EnsureBuilt();
	const TArray<TArray<FChukWeightedEdge>> Graph = GetOpenWeightedGraph();
	const int32 V = Graph.Num();
	int32 Mismatch = 0;
	for (int32 s = 0; s < V; ++s)
	{
		TArray<float> Dist;
		TArray<int32> Prev;
		FChukAlgorithms::Dijkstra(Graph, s, Dist, Prev);
		for (int32 t = 0; t < V; ++t)
		{
			const float F = FloydDist.IsValidIndex(s * V + t) ? FloydDist[s * V + t] : -1.f;
			if (!FMath::IsNearlyEqual(F, Dist[t], 1.f))
			{
				++Mismatch;
				UE_LOG(LogTemp, Warning, TEXT("[방 그래프] 거리 불일치 %s→%s 플로이드 %.0f / 다익스트라 %.0f"),
					*GetRoomByIndex(s)->RoomId.ToString(), *GetRoomByIndex(t)->RoomId.ToString(), F, Dist[t]);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[방 그래프] 플로이드 vs 다익스트라 검증: 방 %d 개, %d 쌍 비교, 불일치 %d"), V, V * V, Mismatch);
	return Mismatch == 0;
}

void UChukRoomGraphSubsystem::RebuildGraph()
{
	Build(true);
}

void UChukRoomGraphSubsystem::EnsureBuilt()
{
	if (bDirty) Build(false);
}

void UChukRoomGraphSubsystem::Build(bool bReport)
{
	bDirty = false;
	Rooms.Reset();
	Doors.Reset();
	EscapePoints.Reset();
	Adjacency.Reset();
	IndexOfRoom.Reset();
	Problems.Reset();
	UWorld* World = GetWorld();
	if (!World) return;

	TMap<FName, AChukRoomVolume*> ById;
	for (TActorIterator<AChukRoomVolume> It(World); It; ++It)
	{
		AChukRoomVolume* Room = *It;
		if (Room->RoomId.IsNone())
		{
			Room->RoomId = FName(Room->GetActorNameOrLabel());
			Problems.Add(FString::Printf(TEXT("방 %s 의 RoomId 가 비어 있어 액터 이름을 대신 씀"), *Room->GetActorNameOrLabel()));
		}
		if (AChukRoomVolume** Same = ById.Find(Room->RoomId))
		{
			Problems.Add(FString::Printf(TEXT("RoomId '%s' 가 겹침: %s, %s"), *Room->RoomId.ToString(), *(*Same)->GetActorNameOrLabel(), *Room->GetActorNameOrLabel()));
		}
		ById.Add(Room->RoomId, Room);
		IndexOfRoom.Add(Room, Rooms.Num());
		Rooms.Add(Room);
	}
	Adjacency.SetNum(Rooms.Num());

	for (TActorIterator<AChukDoor> It(World); It; ++It)
	{
		AChukDoor* Door = *It;
		if (!Door->RoomA || !Door->RoomB)
		{
			Problems.Add(FString::Printf(TEXT("문 %s 의 %s 가 비어 있음"), *Door->GetActorNameOrLabel(), !Door->RoomA ? TEXT("RoomA") : TEXT("RoomB")));
			continue;
		}
		if (Door->RoomA == Door->RoomB)
		{
			Problems.Add(FString::Printf(TEXT("문 %s 의 RoomA 와 RoomB 가 같은 방(%s)"), *Door->GetActorNameOrLabel(), *Door->RoomA->RoomId.ToString()));
			continue;
		}
		const int32* A = IndexOfRoom.Find(Door->RoomA.Get());
		const int32* B = IndexOfRoom.Find(Door->RoomB.Get());
		if (!A || !B)
		{
			Problems.Add(FString::Printf(TEXT("문 %s 가 가리키는 방이 레벨에 없음"), *Door->GetActorNameOrLabel()));
			continue;
		}
		const int32 DoorIndex = Doors.Add(Door);
		const float Weight = Door->GetWeight();
		Adjacency[*A].Add({ *B, Weight, DoorIndex });
		Adjacency[*B].Add({ *A, Weight, DoorIndex });
	}

	for (int32 i = 0; i < Rooms.Num(); ++i)
	{
		if (Adjacency[i].Num() == 0 && Rooms.Num() > 1)
		{
			Problems.Add(FString::Printf(TEXT("방 %s 이(가) 어느 문에도 연결되지 않음"), *Rooms[i]->RoomId.ToString()));
		}
	}

	for (TActorIterator<AChukEscapePoint> It(World); It; ++It)
	{
		EscapePoints.Add(*It);
		if (!FindRoomAt(It->GetActorLocation()))
		{
			Problems.Add(FString::Printf(TEXT("탈출 지점 %s 이(가) 어느 방 볼륨 안에도 없음"), *It->GetActorNameOrLabel()));
		}
	}
	if (Rooms.Num() > 0 && EscapePoints.Num() == 0) Problems.Add(TEXT("탈출 지점(ChukEscapePoint)이 하나도 없음"));

	RecomputeFloyd();
	if (bReport)
	{
		UE_LOG(LogTemp, Log, TEXT("[방 그래프] 방 %d 개, 문 %d 개, 탈출 지점 %d 개"), Rooms.Num(), Doors.Num(), EscapePoints.Num());
		ReportProblems();
	}
	OnRoomGraphChanged.Broadcast();
}

void UChukRoomGraphSubsystem::ReportProblems()
{
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogTemp, Warning, TEXT("[방 그래프] %s"), *Problem);
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Orange, TEXT("[방 그래프] ") + Problem);
	}
}

AChukRoomVolume* UChukRoomGraphSubsystem::FindRoomAt(FVector Location)
{
	EnsureBuilt();
	AChukRoomVolume* Best = nullptr;
	for (const TWeakObjectPtr<AChukRoomVolume>& Weak : Rooms)
	{
		AChukRoomVolume* Room = Weak.Get();
		// 방이 겹치면 더 작은 방을 고른다
		if (Room && Room->ContainsLocation(Location) && (!Best || Room->GetVolumeSize() < Best->GetVolumeSize())) Best = Room;
	}
	return Best;
}

AChukRoomVolume* UChukRoomGraphSubsystem::GetRoomOfActor(const AActor* Actor)
{
	return Actor ? FindRoomAt(Actor->GetActorLocation()) : nullptr;
}

AChukRoomVolume* UChukRoomGraphSubsystem::FindRoomById(FName RoomId)
{
	EnsureBuilt();
	for (const TWeakObjectPtr<AChukRoomVolume>& Room : Rooms)
	{
		if (Room.IsValid() && Room->RoomId == RoomId) return Room.Get();
	}
	return nullptr;
}

TArray<AChukRoomVolume*> UChukRoomGraphSubsystem::GetRooms()
{
	EnsureBuilt();
	TArray<AChukRoomVolume*> Out;
	for (const TWeakObjectPtr<AChukRoomVolume>& Room : Rooms)
	{
		if (Room.IsValid()) Out.Add(Room.Get());
	}
	return Out;
}

TArray<AChukRoomVolume*> UChukRoomGraphSubsystem::GetRoomsInZone(FName Zone)
{
	TArray<AChukRoomVolume*> Out = GetRooms();
	Out.RemoveAll([Zone](const AChukRoomVolume* Room) { return Room->Zone != Zone; });
	return Out;
}

TArray<AChukRoomVolume*> UChukRoomGraphSubsystem::GetNeighborRooms(AChukRoomVolume* Room, bool bIncludeLocked)
{
	TArray<AChukRoomVolume*> Out;
	const int32 Index = GetRoomIndex(Room);
	if (Index == INDEX_NONE) return Out;
	for (const FChukRoomEdge& Edge : Adjacency[Index])
	{
		if (bIncludeLocked || IsEdgeOpen(Edge)) Out.AddUnique(GetRoomByIndex(Edge.To));
	}
	return Out;
}

TArray<AChukDoor*> UChukRoomGraphSubsystem::GetDoors()
{
	EnsureBuilt();
	TArray<AChukDoor*> Out;
	for (const TWeakObjectPtr<AChukDoor>& Door : Doors)
	{
		if (Door.IsValid()) Out.Add(Door.Get());
	}
	return Out;
}

TArray<AChukEscapePoint*> UChukRoomGraphSubsystem::GetEscapePoints()
{
	EnsureBuilt();
	TArray<AChukEscapePoint*> Out;
	for (const TWeakObjectPtr<AChukEscapePoint>& Point : EscapePoints)
	{
		if (Point.IsValid()) Out.Add(Point.Get());
	}
	return Out;
}

float UChukRoomGraphSubsystem::GetRoomDistance(AChukRoomVolume* From, AChukRoomVolume* To)
{
	const int32 A = GetRoomIndex(From);
	const int32 B = GetRoomIndex(To);
	if (A == INDEX_NONE || B == INDEX_NONE) return -1.f;
	const float D = FloydDist.IsValidIndex(A * Rooms.Num() + B) ? FloydDist[A * Rooms.Num() + B] : FChukAlgorithms::Infinity;
	return D >= FChukAlgorithms::Infinity ? -1.f : D;
}

TArray<TArray<int32>> UChukRoomGraphSubsystem::GetOpenNeighbors()
{
	EnsureBuilt();
	TArray<TArray<int32>> Out;
	Out.SetNum(Adjacency.Num());
	for (int32 i = 0; i < Adjacency.Num(); ++i)
	{
		for (const FChukRoomEdge& Edge : Adjacency[i])
		{
			if (IsEdgeOpen(Edge)) Out[i].AddUnique(Edge.To);
		}
	}
	return Out;
}

int32 UChukRoomGraphSubsystem::GetRoomHopCount(AChukRoomVolume* From, AChukRoomVolume* To)
{
	const int32 A = GetRoomIndex(From);
	const int32 B = GetRoomIndex(To);
	if (A == INDEX_NONE || B == INDEX_NONE) return -1;
	return FChukAlgorithms::BFSHopCounts(GetOpenNeighbors(), A)[B];
}

bool UChukRoomGraphSubsystem::HasRooms()
{
	EnsureBuilt();
	return Rooms.Num() > 0;
}

int32 UChukRoomGraphSubsystem::GetRoomIndex(const AChukRoomVolume* Room)
{
	EnsureBuilt();
	const int32* Index = Room ? IndexOfRoom.Find(const_cast<AChukRoomVolume*>(Room)) : nullptr;
	return Index ? *Index : INDEX_NONE;
}

AChukRoomVolume* UChukRoomGraphSubsystem::GetRoomByIndex(int32 Index) const
{
	return Rooms.IsValidIndex(Index) ? Rooms[Index].Get() : nullptr;
}

bool UChukRoomGraphSubsystem::IsEdgeOpen(const FChukRoomEdge& Edge) const
{
	const AChukDoor* Door = Doors.IsValidIndex(Edge.Door) ? Doors[Edge.Door].Get() : nullptr;
	return Door && !Door->bLocked;
}

void UChukRoomGraphSubsystem::DrawDebug()
{
	if (CVarChukRoomGraphDebug.GetValueOnGameThread() == 0) return;
	UWorld* World = GetWorld();
	EnsureBuilt();
	for (const TWeakObjectPtr<AChukRoomVolume>& Weak : Rooms)
	{
		if (const AChukRoomVolume* Room = Weak.Get())
		{
			DrawDebugString(World, Room->GetRoomCenter(), Room->RoomId.ToString(), nullptr, FColor::Cyan, 0.55f, true, 1.5f);
		}
	}
	for (const TWeakObjectPtr<AChukDoor>& Weak : Doors)
	{
		const AChukDoor* Door = Weak.Get();
		if (!Door || !Door->IsValidLink()) continue;
		const FColor Color = Door->bLocked ? FColor::Red : (Door->bIsEscapeRoute ? FColor::Yellow : FColor::Green);
		DrawDebugLine(World, Door->RoomA->GetRoomCenter(), Door->GetActorLocation(), Color, false, 0.55f, 0, 6.f);
		DrawDebugLine(World, Door->GetActorLocation(), Door->RoomB->GetRoomCenter(), Color, false, 0.55f, 0, 6.f);
	}
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		const AChukRoomVolume* Room = FindRoomAt(Player->GetActorLocation());
		if (GEngine) GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.6f, FColor::Cyan,
			FString::Printf(TEXT("[방 그래프] 플레이어 방: %s"), Room ? *Room->RoomId.ToString() : TEXT("(없음)")));
	}
}
