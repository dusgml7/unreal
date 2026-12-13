// 유물 후보 지점 컴포넌트
// 서랍/함 같은 E키 상호작용 소품에 붙이면 "여기에 유물이 숨겨질 수 있음" 이 된다.
// 씬 컴포넌트라서 뷰포트에서 이 컴포넌트를 끌어 옮기면 그 자리가 유물 등장 위치가 된다.
// (소품 BP 안에 붙이면 그 BP 전체에 적용, 맵에 놓인 소품 하나에 붙이면 그 소품만 적용)
// (RelicManager 의 CandidateClasses 에 소품 BP 를 넣으면 이 컴포넌트를 직접 안 붙여도 게임 시작 시 자동으로 붙는다.)

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "RelicSpotComponent.generated.h"

class ARelicActor;
class ARelicManager;

UCLASS(ClassGroup = (Relic), meta = (BlueprintSpawnableComponent, DisplayName = "Relic Spot"))
class GAME_API URelicSpotComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	URelicSpotComponent();

	// ---------- 에디터에서 설정 ----------

	/** 끄면 이 소품에는 유물이 절대 안 나온다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	bool bCanHoldRelic = true;

	/** 켜면 "마지막 유물" 후보 (오른쪽 맨 위 건물 안 소품). RelicManager 의 FinalArea 안에 있으면 자동으로 마지막 후보가 되므로 보통은 안 켜도 된다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	bool bIsFinalSpot = false;

	/** 컴포넌트 위치에서 추가로 더 옮길 거리 (보통은 0 으로 두고 컴포넌트 자체를 뷰포트에서 옮기면 됨) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	FVector SpawnOffset = FVector::ZeroVector;

	/** 트리거 박스가 없을 때 쓰는 상호작용 거리 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic", meta = (ClampMin = "0"))
	float InteractRange = 150.f;

	/** E 를 누른 뒤 유물이 나타나기까지 시간 (서랍 열리는 애니메이션 시간) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic", meta = (ClampMin = "0"))
	float RevealDelay = 0.4f;

	// ---------- 플레이 중 상태 (보기 전용) ----------

	/** 이번 판에 이 소품에 유물이 배정되었는지 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Relic|State")
	bool bHasRelic = false;

	/** 배정된 유물이 마지막 유물인지 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Relic|State")
	bool bAssignedAsFinal = false;

	/** 서랍을 열어 실제로 나타난 유물 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Relic|State")
	TObjectPtr<ARelicActor> SpawnedRelic;

	// ---------- 함수 ----------

	/**
	 * 이 소품에서 E 를 눌렀을 때 호출.
	 * 첫 번째: 유물이 나타남 / 두 번째: 유물을 주움.
	 * RelicManager 가 E 키를 알아서 처리하므로 보통은 직접 부를 필요 없음.
	 */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void OnInteracted();

	/** 플레이어가 이 소품 가까이(트리거 박스 안 또는 InteractRange 안)에 있는지 */
	UFUNCTION(BlueprintPure, Category = "Relic")
	bool IsPlayerInRange(const AActor* Player) const;

	/** 유물이 실제로 나타날 월드 위치 (= 이 컴포넌트 위치 + SpawnOffset) */
	UFUNCTION(BlueprintPure, Category = "Relic")
	FVector GetRelicSpawnLocation() const;

	/** RelicManager 가 유물을 배정할 때 사용 */
	void AssignRelic(TSubclassOf<ARelicActor> InRelicClass, ARelicManager* InManager, bool bFinal);

	/** 배정 해제. bDestroySpawnedRelic 이면 나타난 유물도 지움 */
	void ClearRelic(bool bDestroySpawnedRelic);

	/** E 를 안 눌러도 지금 바로 유물을 나타나게 함 (테스트 모드의 "바로 보이기"에서 사용) */
	void RevealRelicNow() { RevealRelic(); }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RevealRelic();

	UPROPERTY()
	TSubclassOf<ARelicActor> RelicClass;

	TWeakObjectPtr<ARelicManager> Manager;
	FTimerHandle RevealTimerHandle;
	bool bRevealPending = false;
};
