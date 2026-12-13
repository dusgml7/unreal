// 유물 관리자
// 맵에 1개만 배치. 게임 시작 시
//   1) 맵에 배치된 E키 소품 중 랜덤 3곳에 유물 배정 (숨는 곳 제외, 마지막 건물 제외)
//   2) 3개를 다 찾으면 마지막 건물(FinalArea) 안 소품 중 랜덤 1곳에 마지막 유물 배정
// E 키 입력도 여기서 받아서, 플레이어가 서 있는 소품에 유물이 있으면 나타나게/줍게 한다.
// (소품 BP 의 기존 E키 열기/닫기 동작은 그대로 동작함)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Math/RandomStream.h"
#include "RelicManager.generated.h"

class ARelicActor;
class URelicSpotComponent;

/** 유물 배치 방식 */
UENUM(BlueprintType)
enum class ERelicPlacementMode : uint8
{
	/** 기본: 궐내각사 소품 중 랜덤 3곳 → 다 찾으면 마지막 건물에 마지막 유물 */
	Random		UMETA(DisplayName = "랜덤 배치 (실제 게임)"),
	/** 테스트: Test Area 박스 안 소품들에 유물 4개를 처음부터 전부 몰아넣기 */
	OneBuilding	UMETA(DisplayName = "한 건물에 몰아넣기 (테스트)")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRelicFoundSignature, int32, FoundCount, int32, TotalCount, ARelicActor*, Relic);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFinalRelicReadySignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllRelicsFoundSignature);

/** 유물 후보가 될 소품 BP 종류 + 그 종류에서 유물이 나타날 위치 */
USTRUCT(BlueprintType)
struct FRelicCandidateClass
{
	GENERATED_BODY()

	/** 예: BP_Halfchest_1 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	TSubclassOf<AActor> ActorClass;

	/** 이 종류 소품에서 유물이 나타날 위치 (소품 기준) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	FVector SpawnOffset = FVector(0.f, 0.f, 40.f);
};

UCLASS(Blueprintable)
class GAME_API ARelicManager : public AActor
{
	GENERATED_BODY()

public:
	ARelicManager();

	// ---------- 배치 방식 (여기만 바꾸면 두 버전 전환) ----------

	/** 랜덤 배치(실제 게임) / 한 건물에 몰아넣기(테스트) 중 선택 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Mode", meta = (DisplayName = "배치 방식"))
	ERelicPlacementMode PlacementMode = ERelicPlacementMode::Random;

	/**
	 * [테스트 모드용] 유물 4개를 몰아넣을 건물을 덮는 Trigger Box (또는 Box 컴포넌트가 있는 아무 액터).
	 * 이 박스 안의 후보 소품(서랍장·선반 등)에 유물 4개가 서로 다른 곳에 들어간다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Mode", meta = (DisplayName = "테스트 건물 박스", EditCondition = "PlacementMode == ERelicPlacementMode::OneBuilding"))
	TObjectPtr<AActor> TestArea;

	/** [테스트 모드용] 켜면 E 를 안 눌러도 시작하자마자 유물이 나타나 있음 (아웃라이너에서도 바로 보임) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Mode", meta = (DisplayName = "테스트: 처음부터 보이기", EditCondition = "PlacementMode == ERelicPlacementMode::OneBuilding"))
	bool bTestRevealImmediately = true;

	// ---------- 후보 ----------

	/**
	 * 유물이 나올 수 있는 소품 BP 목록. 맵에 배치된 이 BP 들이 전부 후보가 된다.
	 * (Relic Spot 컴포넌트를 직접 붙인 소품은 여기 없어도 후보가 됨)
	 * 장롱(Closet) 같은 숨는 곳은 넣지 마세요.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Candidates")
	TArray<FRelicCandidateClass> CandidateClasses;

	/** 이 태그가 달린 액터는 무조건 제외 (기획서의 숨는 곳: 병풍, 장롱, 마루 밑, 뒤주, 항아리) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Candidates")
	FName HidingSpotTag = TEXT("HidingSpot");

	/** 이 BP 종류는 무조건 제외 (예: BP_Closet_1~3 = 장롱) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Candidates")
	TArray<TSubclassOf<AActor>> ExcludedClasses;

	/**
	 * 마지막 건물 영역. 오른쪽 맨 위 건물을 덮는 Trigger Box(또는 Box 컴포넌트가 있는 아무 액터)를 지정.
	 * 이 안의 후보 소품 = 마지막 유물 후보, 처음 3개 유물에서는 제외.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Final")
	TObjectPtr<AActor> FinalArea;

	// ---------- 유물 ----------

	/** 처음에 숨길 유물 개수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Spawn", meta = (ClampMin = "0"))
	int32 FirstRelicCount = 3;

	/** 처음 유물들의 BP (예: 꽃신, 노리개, 댕기). 비어 있으면 임시 유물(구) 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Spawn")
	TArray<TSubclassOf<ARelicActor>> FirstRelicClasses;

	/** 마지막 유물 BP (예: 비녀). 비어 있으면 임시 유물 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Spawn")
	TSubclassOf<ARelicActor> FinalRelicClass;

	/** 처음 유물들이 어느 소품에 갈지 뿐 아니라 어떤 유물이 갈지도 섞기 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Spawn")
	bool bShuffleFirstRelicClasses = true;

	/** -1 이면 매 판 랜덤. 숫자를 넣으면 매번 같은 배치 (테스트용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Spawn")
	int32 RandomSeed = -1;

	// ---------- 입력 / 디버그 ----------

	/** 상호작용 키 (소품과 같은 키) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Input")
	FKey InteractKey;

	/** 바라보는 방향에서 이 각도(도) 안에 있는 소품의 유물만 E 로 반응 (작을수록 정확히 봐야 함) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Input", meta = (ClampMin = "1", ClampMax = "90"))
	float LookMaxAngle = 25.f;

	/** 화면 가운데로 소품을 찾는 최대 거리 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Input", meta = (ClampMin = "50"))
	float LookTraceDistance = 400.f;

	/** 켜면 화면 왼쪽 위에 배정 결과, 찾은 개수가 표시됨 (테스트용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Debug")
	bool bShowDebugMessages = true;

	/** 켜면 유물이 배정된 소품 위에 초록 구(마지막은 빨강)를 그림 (테스트용, 정답 보기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Debug")
	bool bDebugDrawRelicSpots = false;

	/** [에디터 버튼] 모든 후보 소품의 유물 등장 위치를 뷰포트에 표시 (초록 = 일반, 빨강 = 마지막 건물). Spawn Offset 을 바꾼 뒤 다시 누르면 갱신 */
	UFUNCTION(CallInEditor, Category = "Relic|Debug")
	void PreviewSpawnOffsets();

	/** [에디터 버튼] 위치 표시 지우기 */
	UFUNCTION(CallInEditor, Category = "Relic|Debug")
	void ClearSpawnPreview();

	// ---------- 이벤트 (UI 위젯에서 바인드) ----------

	/** 유물을 주울 때마다 (찾은 개수, 전체 개수, 주운 유물) */
	UPROPERTY(BlueprintAssignable, Category = "Relic|Events")
	FOnRelicFoundSignature OnRelicFound;

	/** 처음 유물을 다 찾아서 마지막 유물이 마지막 건물에 배정됐을 때 */
	UPROPERTY(BlueprintAssignable, Category = "Relic|Events")
	FOnFinalRelicReadySignature OnFinalRelicReady;

	/** 마지막 유물까지 다 찾았을 때 */
	UPROPERTY(BlueprintAssignable, Category = "Relic|Events")
	FOnAllRelicsFoundSignature OnAllRelicsFound;

	// ---------- 함수 ----------

	UFUNCTION(BlueprintPure, Category = "Relic")
	int32 GetFoundCount() const { return FoundCount; }

	/** 처음 유물 개수 + 마지막 유물 1개 */
	UFUNCTION(BlueprintPure, Category = "Relic")
	int32 GetTotalCount() const { return FirstAssignedCount + 1; }

	UFUNCTION(BlueprintPure, Category = "Relic")
	bool IsFinalRelicActive() const { return bFinalActive; }

	/** 유물 배정 (게임 시작 시 자동 호출. 다시 부르면 처음부터 다시 배정) */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void AssignRelics();

	/** E 키를 눌렀을 때 처리. 다른 입력에서 직접 부르고 싶을 때 사용 */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void TryInteract();

	/** 소품에서 나타난 유물을 줍기 */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void CollectRelic(URelicSpotComponent* Spot);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void GatherCandidates(TArray<URelicSpotComponent*>& OutFirst, TArray<URelicSpotComponent*>& OutFinal);
	const FRelicCandidateClass* FindCandidateClass(const UClass* Class) const;
	bool IsExcluded(const AActor* Actor) const;
	bool IsInFinalArea(const FVector& Location) const;
	static bool IsInArea(const AActor* Area, const FVector& Location);
	void AssignRelicsOneBuilding(TArray<URelicSpotComponent*>& Pool);
	void ActivateFinalRelic();
	APawn* GetPlayerPawn() const;
	void DebugMessage(const FString& Message, const FColor& Color = FColor::Yellow) const;

	template <typename T>
	void ShuffleArray(TArray<T>& Array)
	{
		for (int32 i = Array.Num() - 1; i > 0; --i)
		{
			const int32 j = Stream.RandRange(0, i);
			if (i != j)
			{
				Array.Swap(i, j);
			}
		}
	}

	FRandomStream Stream;

	/** 지금 유물이 배정되어 있는 소품들 */
	TArray<TWeakObjectPtr<URelicSpotComponent>> ActiveSpots;

	/** 마지막 유물 후보 소품들 */
	TArray<TWeakObjectPtr<URelicSpotComponent>> FinalCandidates;

	int32 FoundCount = 0;
	int32 FirstAssignedCount = 0;
	bool bFinalActive = false;
	bool bFinalFound = false;
};
