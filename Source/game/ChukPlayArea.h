// 축영(逐影) - 플레이 구역(유품 찾는 구역) 경계 : 구역 밖으로 나가는 문 잠그기

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukPlayArea.generated.h"

class USplineComponent;

/**
 * 플레이 구역(노란 선) 경계를 스플라인으로 그려 두는 액터. 맵에 하나만 놓는다.
 *
 * ■ 하는 일
 *   - 게임 시작 때 경계를 가로지르는 문(한쪽은 구역 안, 반대쪽은 구역 밖)을 찾아 잠근다 (E 키로 안 열림).
 *   - 담장 지붕문(통과 문틀)도 경계에 있으면 통과시키지 않는다.
 *
 * ■ 경계 고치는 법
 *   - 액터를 선택하면 바닥에 흰 선(스플라인)이 보인다. 점을 잡아 옮기거나, 선 위에서 우클릭 → 점 추가.
 *   - 선은 닫힌 고리여야 한다 (Closed Loop 켜짐).
 *
 * ■ 잠긴 문 확인: 플레이 후 출력 로그에서 [ChukPlayArea] 검색
 */
UCLASS(Blueprintable)
class GAME_API AChukPlayArea : public AActor
{
	GENERATED_BODY()

public:
	AChukPlayArea();

	/** 구역 경계 (바닥에서 본 모양만 씀, 높이는 무시) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|PlayArea")
	TObjectPtr<USplineComponent> Outline;

	/** 경계를 가로지르는 문을 잠근다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	bool bLockExitDoors = true;

	/** 문 앞뒤로 이만큼(cm) 떨어진 두 곳을 재서, 한쪽만 구역 안이면 "밖으로 나가는 문" 으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea", meta = (ClampMin = "50"))
	float SideProbeDistance = 400.f;

	/** 이 글자가 클래스 이름에 들어간 액터를 문으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	TArray<FString> DoorClassKeywords = { TEXT("BP_Door"), TEXT("ChukSwingPanel") };

	/** 잠긴 문에 붙이는 태그 (Chuk Interact Component 가 이 태그가 있으면 상호작용하지 않음) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	FName LockedTag = TEXT("ChukLocked");

	/** 점이 구역 안인지 (높이 무시) */
	UFUNCTION(BlueprintPure, Category = "Chuk|PlayArea")
	bool IsInside(const FVector& Location) const;

	/** Center 에서 Normal 방향 앞뒤를 재서 한쪽만 구역 안이면 true */
	bool CrossesBoundary(const FVector& Center, const FVector& Normal) const;

	/** 문(또는 문틀) 액터·부품이 경계를 가로지르는지 (얇은 쪽을 문 방향으로 봄) */
	bool CrossesBoundary(const FBox& DoorBounds) const;

	static AChukPlayArea* Find(const UObject* WorldContext);

protected:
	virtual void BeginPlay() override;

private:
	void LockExitDoors();
	FTimerHandle LockTimer;
	int32 LockPasses = 0;
	TSet<TWeakObjectPtr<AActor>> LockedDoors;
};
