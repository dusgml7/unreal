// 축영(逐影) - 구역 막기: 보이지 않는 벽 / 자매 출입 금지 구역 / 문 잠금

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukZoneBlocker.generated.h"

class UBoxComponent;

/**
 * 보이지 않는 상자 하나로 아래 세 가지를 한다. 맵에 놓고 상자 크기(Box Extent)와 체크만 바꾸면 된다.
 *
 * ■ Block Player  (플레이어가 못 지나감)  — 놀이 구역 경계 벽에 사용
 * ■ Block Sisters (자매가 못 지나감)      — 시작 건물 마당처럼 자매가 들어오면 안 되는 곳에 사용
 *     켜면 자매 길찾기에서도 이 상자 안은 "갈 수 없는 곳" 으로 빠진다 (맵 배치 후 RebuildNavigation)
 * ■ Only Before Final Chase (유품 찾는 동안만) — 켜면 최종 추격전이 시작될 때 이 상자가 꺼진다
 *     (주황색 유품 구역 경계 벽: 최종 추격전에는 유품 태우는 곳까지 가야 하므로)
 * ■ Affect Navigation (자매 길찾기에서 빼기) — Block Sisters 와 같이 켜면 이 상자 안을 자매가 길로 쓰지 않는다
 * ■ Lock Doors Inside (상자 안의 문 잠금) — 상자와 겹치는 문(Chuk Interactable)은 E 키로 열리지 않는다
 *     문에 태그 "ChukLocked" 를 붙이는 방식이라 문 BP 는 고칠 필요 없음
 *
 * 블루프린트 연결: 필요 없음. 그대로 맵에 놓는다.
 */
UCLASS(Blueprintable)
class GAME_API AChukZoneBlocker : public AActor
{
	GENERATED_BODY()

public:
	AChukZoneBlocker();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Zone")
	TObjectPtr<UBoxComponent> Box;

	/** 플레이어가 지나가지 못하게 막는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bBlockPlayer = true;

	/** 자매가 지나가지 못하게 막는다 (길찾기에서도 제외) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bBlockSisters = true;

	/** 최종 추격전이 시작되면 이 상자를 끈다 (유품 찾는 동안만 막기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bOnlyBeforeFinalChase = false;

	/** 자매 길찾기에서 이 상자 안을 뺀다 (Block Sisters 가 켜져 있을 때만). 맵 배치 후 RebuildNavigation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bAffectNavigation = true;

	/** 상자와 겹치는 문을 잠근다 (E 키로 안 열림) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bLockDoorsInside = false;

	/** 잠긴 문에 붙이는 태그 (Chuk Interact Component 가 이 태그가 있으면 상호작용하지 않음) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	FName LockedTag = TEXT("ChukLocked");

	/** 상자 안 문을 다시 찾는 간격 (초). 맵 일부가 나중에 불러와져도 놓치지 않게 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone", meta = (ClampMin = "0.5"))
	float RefreshInterval = 2.f;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyRules();
	void Refresh();
	FTimerHandle RefreshTimer;
};
