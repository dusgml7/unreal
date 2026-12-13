#pragma once

#include "CoreMinimal.h"

// 가중치 간선: To = 이어진 정점, Weight = 거리(cm)
struct FChukWeightedEdge
{
	int32 To = INDEX_NONE;
	float Weight = 0.f;
};

/**
 * 최소 힙 (Min-Heap) 우선순위 큐 — 수업 분류: 4. 그리디 (다익스트라의 자료구조)
 * 시간 복잡도: Push / Pop O(log n), Top O(1)
 * 배열로 만든 완전 이진 트리. i 의 부모 = (i-1)/2, 자식 = 2i+1, 2i+2. 부모 키 <= 자식 키.
 */
struct GAME_API FChukMinHeap
{
	struct FNode { float Key; int32 Value; };
	TArray<FNode> Nodes;

	bool IsEmpty() const { return Nodes.Num() == 0; }
	void Push(float Key, int32 Value);
	FNode Pop();
};

// 수업에서 배운 알고리즘을 직접 구현한 정적 함수 모음. (엔진 내장 정렬·길찾기 함수를 쓰지 않음)
struct GAME_API FChukAlgorithms
{
	static constexpr float Infinity = 3.4e38f;

	/**
	 * 합병 정렬 (Merge Sort) — 수업 분류: 2. 정렬 (분할 정복)
	 * 시간 복잡도: O(n log n), 추가 공간 O(n). 안정 정렬(같은 값이면 원래 순서 유지).
	 * 게임에서 쓰는 곳: 인벤토리 아이템 칸 순서 (UChukInventoryComponent::SortSlots)
	 * Less(A, B) 가 true 면 A 가 B 보다 앞.
	 */
	template <typename T, typename LessFn>
	static void MergeSort(TArray<T>& Items, LessFn Less)
	{
		if (Items.Num() < 2) return;
		TArray<T> Buffer;
		Buffer.SetNum(Items.Num());
		MergeSortRange(Items, Buffer, 0, Items.Num(), Less);
	}

	/**
	 * 너비 우선 탐색 (BFS) — 수업 분류: 10. 그래프 (그래프 탐색)
	 * 시간 복잡도: O(V + E)  (V = 방 수, E = 문 수)
	 * 시작 방에서 각 방까지 "문을 몇 번 지나야 하는지(칸 수)"를 구한다. 갈 수 없으면 -1.
	 * 게임에서 쓰는 곳: 자매 소리가 몇 칸 떨어진 방까지 전달되는지 → 정신력 감소 배율 (UChukGaugeComponent)
	 * Neighbors[i] = i 번 방과 (열린 문으로) 이어진 방 번호들.
	 */
	static TArray<int32> BFSHopCounts(const TArray<TArray<int32>>& Neighbors, int32 Source);

	/**
	 * 다익스트라 최단 경로 (Dijkstra) — 수업 분류: 4. 그리디
	 * 시간 복잡도: O((V + E) log V)  (직접 만든 최소 힙 사용)
	 * 아직 확정 안 된 정점 중 거리가 가장 짧은 것을 골라(그리디) 확정하고 이웃 거리를 줄인다(완화).
	 * OutDist[i] = 시작 → i 최단 거리 (못 가면 Infinity), OutPrev[i] = 경로에서 i 바로 앞 정점.
	 * OutOrder(선택) = 확정된 순서 = 시작에서 가까운 순서.
	 * 게임에서 쓰는 곳: 자매가 플레이어를 놓친 방에서 가까운 방 순서 수색 (AChukSisterBase), 플로이드 결과 검증
	 */
	static void Dijkstra(const TArray<TArray<FChukWeightedEdge>>& Graph, int32 Source, TArray<float>& OutDist, TArray<int32>& OutPrev, TArray<int32>* OutOrder = nullptr);

	/**
	 * 플로이드–워셜 모든 쌍 최단 경로 (Floyd–Warshall) — 수업 분류: 5. 동적 계획
	 * 시간 복잡도: O(V^3), 공간 O(V^2)
	 * D_k[i][j] = min(D_{k-1}[i][j], D_{k-1}[i][k] + D_{k-1}[k][j]) : 0..k 번 정점만 거쳐 가는 최단 거리를 k 를 늘려 가며 채운다.
	 * 결과 OutDist[i * V + j] (못 가면 Infinity).
	 * 게임에서 쓰는 곳: 맵 시작·문 잠김 때 방 사이 거리 표 (UChukRoomGraphSubsystem::GetRoomDistance) → 자매 생성 위치 거르기
	 */
	static void FloydWarshall(const TArray<TArray<FChukWeightedEdge>>& Graph, TArray<float>& OutDist);

	/**
	 * k-센터 클러스터링 (곤잘레스 가장 먼 점 우선 그리디, 2-근사)
	 * 분류: 근사 알고리즘 / 그리디. 시간 O(N·K)
	 * 게임: 배회 지점을 장화 구역·홍련 구역 두 묶음(K=2)으로 나눔. 두 자매가 서로 다른 곳을 돌게 함
	 * Dist = N×N 거리 표(행 우선). FirstCenter = 첫 중심. OutCenters = 고른 중심, OutCluster[i] = i 번 점의 묶음 번호(0..K-1)
	 */
	/**
	 * 프림 최소 신장 트리 (배열 버전, 촘촘한 그래프용)
	 * 분류: 그리디 / 최소 신장 트리. 시간 O(N²)
	 * 게임: 순찰 경로(TSP 근사)를 만들 때 뼈대로 씀
	 * Dist = N×N 거리 표. OutParent[i] = 트리에서 i 의 부모 (Root 는 INDEX_NONE)
	 */
	/**
	 * 퀵 선택 (호어 방식 분할, 무작위 피벗)
	 * 분류: 분할 정복 / 선택 문제. 시간 평균 O(N), 최악 O(N²)
	 * 게임: 밤 "접근 타이밍"에 플레이어에서 K 번째로 가까운 배회 지점을 고름 (전체 정렬 O(N log N) 없이)
	 * 반환값 = Values 에서 K 번째(0부터)로 작은 값의 인덱스. 비어 있으면 INDEX_NONE
	 */
	/**
	 * 이진 탐색 (upper bound): 오름차순 Sorted 에서 Value 보다 큰 첫 값의 위치
	 * 분류: 분할 정복 / 탐색. 시간 O(log N)
	 * 게임: 밤 경과 시간으로 "지금 몇 단계 접근 간격인지" 표에서 찾음 (반환값 - 1 = 해당 단계)
	 */
	static int32 UpperBound(const TArray<float>& Sorted, float Value);

	static int32 QuickSelect(const TArray<float>& Values, int32 K);

	static void PrimMST(const TArray<float>& Dist, int32 N, int32 Root, TArray<int32>& OutParent);

	/**
	 * 외판원 문제(TSP) 근사: 프림 MST → 전위 순회 순서로 방문
	 * 분류: 근사 알고리즘 (삼각 부등식이 성립하면 최적의 2배 이하). 시간 O(N²)
	 * 게임: 자매 순찰 지점을 도는 순서. TSP 는 NP-완전이라 지점이 많으면 정확한 답 대신 이 근사를 씀
	 */
	static TArray<int32> TSPApproxTour(const TArray<float>& Dist, int32 N, int32 Start = 0);

	/**
	 * 외판원 문제 정확한 답: 분기 한정 (지금까지 길이 + 남은 점마다 가장 짧은 간선 합 ≥ 최선이면 가지치기)
	 * 분류: 분기 한정 / 백트래킹. 시간 최악 O(N!) → 디버그 비교용, 점 8개 이하에서만 씀
	 * 반환값 = 최적 순회 길이, OutTour = 최적 순서
	 */
	static float TSPBranchAndBound(const TArray<float>& Dist, int32 N, TArray<int32>& OutTour, int32 Start = 0);

	// 순서대로 돌고 처음으로 돌아오는 순회 길이
	static float TourLength(const TArray<float>& Dist, int32 N, const TArray<int32>& Tour);

	static void KCenter(const TArray<float>& Dist, int32 N, int32 K, int32 FirstCenter, TArray<int32>& OutCenters, TArray<int32>& OutCluster);

private:
	template <typename T, typename LessFn>
	static void MergeSortRange(TArray<T>& Items, TArray<T>& Buffer, int32 Begin, int32 End, LessFn& Less)
	{
		if (End - Begin < 2) return;
		const int32 Mid = Begin + (End - Begin) / 2;
		MergeSortRange(Items, Buffer, Begin, Mid, Less);
		MergeSortRange(Items, Buffer, Mid, End, Less);
		int32 L = Begin, R = Mid, Out = Begin;
		while (L < Mid && R < End)
		{
			// 오른쪽이 엄격히 작을 때만 오른쪽을 먼저 → 같은 값은 왼쪽(원래 앞) 먼저 = 안정성
			if (Less(Items[R], Items[L])) Buffer[Out++] = Items[R++];
			else Buffer[Out++] = Items[L++];
		}
		while (L < Mid) Buffer[Out++] = Items[L++];
		while (R < End) Buffer[Out++] = Items[R++];
		for (int32 i = Begin; i < End; ++i) Items[i] = Buffer[i];
	}
};
