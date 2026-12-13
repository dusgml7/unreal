#include "ChukAlgorithms.h"

void FChukMinHeap::Push(float Key, int32 Value)
{
	// 맨 끝에 넣고 부모보다 작으면 위로 올림 (sift-up)
	int32 i = Nodes.Add({ Key, Value });
	while (i > 0)
	{
		const int32 Parent = (i - 1) / 2;
		if (Nodes[Parent].Key <= Nodes[i].Key) break;
		Swap(Nodes[Parent], Nodes[i]);
		i = Parent;
	}
}

FChukMinHeap::FNode FChukMinHeap::Pop()
{
	// 맨 위(최소)를 꺼내고, 맨 끝 원소를 맨 위로 옮긴 뒤 자식보다 크면 아래로 내림 (sift-down)
	const FNode Top = Nodes[0];
	Nodes[0] = Nodes.Last();
	Nodes.Pop(EAllowShrinking::No);
	int32 i = 0;
	while (true)
	{
		const int32 L = 2 * i + 1, R = 2 * i + 2;
		int32 Smallest = i;
		if (L < Nodes.Num() && Nodes[L].Key < Nodes[Smallest].Key) Smallest = L;
		if (R < Nodes.Num() && Nodes[R].Key < Nodes[Smallest].Key) Smallest = R;
		if (Smallest == i) break;
		Swap(Nodes[i], Nodes[Smallest]);
		i = Smallest;
	}
	return Top;
}

void FChukAlgorithms::Dijkstra(const TArray<TArray<FChukWeightedEdge>>& Graph, int32 Source, TArray<float>& OutDist, TArray<int32>& OutPrev, TArray<int32>* OutOrder)
{
	const int32 V = Graph.Num();
	OutDist.Init(Infinity, V);
	OutPrev.Init(INDEX_NONE, V);
	if (OutOrder) OutOrder->Reset();
	if (!Graph.IsValidIndex(Source)) return;
	TArray<bool> Done;
	Done.Init(false, V);
	FChukMinHeap Heap;
	OutDist[Source] = 0.f;
	Heap.Push(0.f, Source);
	while (!Heap.IsEmpty())
	{
		const FChukMinHeap::FNode Node = Heap.Pop();
		const int32 U = Node.Value;
		if (Done[U]) continue; // 이미 확정된 정점(힙에 남은 옛 값)은 건너뜀
		Done[U] = true;
		if (OutOrder) OutOrder->Add(U);
		for (const FChukWeightedEdge& Edge : Graph[U])
		{
			const float Cand = OutDist[U] + Edge.Weight;
			if (Cand < OutDist[Edge.To])
			{
				OutDist[Edge.To] = Cand; // 완화 (relaxation)
				OutPrev[Edge.To] = U;
				Heap.Push(Cand, Edge.To);
			}
		}
	}
}

int32 FChukAlgorithms::UpperBound(const TArray<float>& Sorted, float Value)
{
	int32 Lo = 0, Hi = Sorted.Num();
	while (Lo < Hi)
	{
		// 가운데 값과 비교해 절반을 버림
		const int32 Mid = Lo + (Hi - Lo) / 2;
		if (Sorted[Mid] <= Value) Lo = Mid + 1;
		else Hi = Mid;
	}
	return Lo;
}

int32 FChukAlgorithms::QuickSelect(const TArray<float>& Values, int32 K)
{
	const int32 N = Values.Num();
	if (N == 0) return INDEX_NONE;
	K = FMath::Clamp(K, 0, N - 1);
	TArray<int32> Idx;
	for (int32 i = 0; i < N; ++i) Idx.Add(i);
	int32 Lo = 0, Hi = N - 1;
	while (Lo < Hi)
	{
		// 분할: 피벗보다 작은 값은 왼쪽, 큰 값은 오른쪽
		Idx.Swap(FMath::RandRange(Lo, Hi), Hi);
		const float Pivot = Values[Idx[Hi]];
		int32 Store = Lo;
		for (int32 i = Lo; i < Hi; ++i)
		{
			if (Values[Idx[i]] < Pivot) Idx.Swap(i, Store++);
		}
		Idx.Swap(Store, Hi);
		// K 가 있는 쪽만 계속 (반대쪽은 버림 → 평균 N + N/2 + N/4 ... = O(N))
		if (K == Store) return Idx[K];
		if (K < Store) Hi = Store - 1;
		else Lo = Store + 1;
	}
	return Idx[K];
}

void FChukAlgorithms::PrimMST(const TArray<float>& Dist, int32 N, int32 Root, TArray<int32>& OutParent)
{
	OutParent.Init(INDEX_NONE, N);
	if (N <= 0 || Dist.Num() < N * N) return;
	TArray<float> Key;
	Key.Init(Infinity, N);
	TArray<bool> InTree;
	InTree.Init(false, N);
	Key[FMath::Clamp(Root, 0, N - 1)] = 0.f;
	for (int32 Step = 0; Step < N; ++Step)
	{
		// 그리디: 트리 밖 정점 중 트리와 가장 가깝게 이어지는 정점을 추가
		int32 U = INDEX_NONE;
		for (int32 v = 0; v < N; ++v)
		{
			if (!InTree[v] && (U == INDEX_NONE || Key[v] < Key[U])) U = v;
		}
		InTree[U] = true;
		for (int32 v = 0; v < N; ++v)
		{
			if (!InTree[v] && Dist[U * N + v] < Key[v])
			{
				Key[v] = Dist[U * N + v];
				OutParent[v] = U;
			}
		}
	}
}

TArray<int32> FChukAlgorithms::TSPApproxTour(const TArray<float>& Dist, int32 N, int32 Start)
{
	TArray<int32> Tour;
	if (N <= 0) return Tour;
	Start = FMath::Clamp(Start, 0, N - 1);
	TArray<int32> Parent;
	PrimMST(Dist, N, Start, Parent);
	TArray<TArray<int32>> Children;
	Children.SetNum(N);
	for (int32 v = 0; v < N; ++v)
	{
		if (Parent[v] != INDEX_NONE) Children[Parent[v]].Add(v);
	}
	// 전위 순회 (스택): 부모를 먼저 방문하고 자식으로 내려감. 가까운 자식부터 가도록 역순으로 쌓음
	TArray<int32> Stack;
	Stack.Add(Start);
	while (Stack.Num() > 0)
	{
		const int32 U = Stack.Pop(EAllowShrinking::No);
		Tour.Add(U);
		TArray<int32>& C = Children[U];
		MergeSort(C, [&](int32 A, int32 B) { return Dist[U * N + A] > Dist[U * N + B]; });
		for (const int32 V : C) Stack.Add(V);
	}
	return Tour;
}

float FChukAlgorithms::TourLength(const TArray<float>& Dist, int32 N, const TArray<int32>& Tour)
{
	float Sum = 0.f;
	for (int32 i = 0; i < Tour.Num(); ++i) Sum += Dist[Tour[i] * N + Tour[(i + 1) % Tour.Num()]];
	return Sum;
}

float FChukAlgorithms::TSPBranchAndBound(const TArray<float>& Dist, int32 N, TArray<int32>& OutTour, int32 Start)
{
	OutTour.Reset();
	if (N <= 0) return 0.f;
	Start = FMath::Clamp(Start, 0, N - 1);
	// 하한 계산용: 정점마다 가장 짧은 나가는 간선
	TArray<float> MinOut;
	MinOut.Init(Infinity, N);
	for (int32 i = 0; i < N; ++i)
	{
		for (int32 j = 0; j < N; ++j)
		{
			if (i != j) MinOut[i] = FMath::Min(MinOut[i], Dist[i * N + j]);
		}
	}
	// 처음 최선 = 근사 답 (좋은 상한으로 가지치기를 빨리 시작)
	OutTour = TSPApproxTour(Dist, N, Start);
	float Best = TourLength(Dist, N, OutTour);
	TArray<int32> Path = { Start };
	TArray<bool> Used;
	Used.Init(false, N);
	Used[Start] = true;
	TFunction<void(float, float)> Search = [&](float Cost, float RestBound)
	{
		const int32 U = Path.Last();
		if (Path.Num() == N)
		{
			const float Total = Cost + Dist[U * N + Start];
			if (Total < Best)
			{
				Best = Total;
				OutTour = Path;
			}
			return;
		}
		for (int32 v = 0; v < N; ++v)
		{
			if (Used[v]) continue;
			const float NewCost = Cost + Dist[U * N + v];
			const float NewBound = RestBound - MinOut[v];
			// 한정: 지금 길이 + 남은 정점들이 적어도 써야 할 길이 ≥ 최선이면 이 가지는 버림
			if (NewCost + NewBound + MinOut[v] >= Best) continue;
			Used[v] = true;
			Path.Add(v);
			Search(NewCost, NewBound);
			Path.Pop(EAllowShrinking::No);
			Used[v] = false;
		}
	};
	float Rest = 0.f;
	for (int32 i = 0; i < N; ++i) Rest += i == Start ? 0.f : MinOut[i];
	Search(0.f, Rest);
	return Best;
}

void FChukAlgorithms::KCenter(const TArray<float>& Dist, int32 N, int32 K, int32 FirstCenter, TArray<int32>& OutCenters, TArray<int32>& OutCluster)
{
	OutCenters.Reset();
	OutCluster.Init(0, N);
	if (N <= 0 || K <= 0 || Dist.Num() < N * N) return;
	// Near[i] = 지금까지 고른 중심 중 가장 가까운 곳까지 거리
	TArray<float> Near;
	Near.Init(Infinity, N);
	int32 Next = FMath::Clamp(FirstCenter, 0, N - 1);
	while (OutCenters.Num() < FMath::Min(K, N))
	{
		const int32 Center = Next;
		const int32 C = OutCenters.Add(Center);
		float Far = -1.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float D = Dist[Center * N + i];
			if (D < Near[i])
			{
				Near[i] = D;
				OutCluster[i] = C;
			}
			// 그리디: 모든 중심에서 가장 먼 점을 다음 중심으로
			if (Near[i] > Far)
			{
				Far = Near[i];
				Next = i;
			}
		}
		if (Far <= 0.f) break;
	}
}

void FChukAlgorithms::FloydWarshall(const TArray<TArray<FChukWeightedEdge>>& Graph, TArray<float>& OutDist)
{
	const int32 V = Graph.Num();
	OutDist.Init(Infinity, V * V);
	for (int32 i = 0; i < V; ++i)
	{
		OutDist[i * V + i] = 0.f;
		for (const FChukWeightedEdge& Edge : Graph[i])
		{
			OutDist[i * V + Edge.To] = FMath::Min(OutDist[i * V + Edge.To], Edge.Weight);
		}
	}
	for (int32 k = 0; k < V; ++k)
	{
		for (int32 i = 0; i < V; ++i)
		{
			const float IK = OutDist[i * V + k];
			if (IK >= Infinity) continue;
			for (int32 j = 0; j < V; ++j)
			{
				const float KJ = OutDist[k * V + j];
				if (KJ < Infinity && IK + KJ < OutDist[i * V + j]) OutDist[i * V + j] = IK + KJ;
			}
		}
	}
}

TArray<int32> FChukAlgorithms::BFSHopCounts(const TArray<TArray<int32>>& Neighbors, int32 Source)
{
	TArray<int32> Hops;
	Hops.Init(-1, Neighbors.Num());
	if (!Neighbors.IsValidIndex(Source)) return Hops;

	// 큐: 배열 + 앞쪽 위치(Head). 넣을 때 뒤에 추가, 꺼낼 때 Head 를 한 칸 앞으로
	TArray<int32> Queue;
	Queue.Reserve(Neighbors.Num());
	int32 Head = 0;
	Hops[Source] = 0;
	Queue.Add(Source);
	while (Head < Queue.Num())
	{
		const int32 Cur = Queue[Head++];
		for (const int32 Next : Neighbors[Cur])
		{
			if (Hops[Next] != -1) continue; // 이미 방문
			Hops[Next] = Hops[Cur] + 1;
			Queue.Add(Next);
		}
	}
	return Hops;
}
