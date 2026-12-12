// 축영(逐影) - 최종 추격전이 시작되면 열리는 문 (경회루 담장 문 등)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukGameDirector.h"
#include "ChukFinalChaseGate.generated.h"

class UArrowComponent;
class UBoxComponent;
class USoundBase;

/**
 * 최종 추격전이 시작되면 근처의 닫힌 문짝을 자동으로 열어 주는 액터.
 * (경회루 담장 문처럼 "닫힌 채 고정된 모델" 문도 게임 중에만 돌려서 연다. 원본 에셋은 건드리지 않음)
 *
 * ■ 쓰는 방법
 *   1. 맵에서 열고 싶은 문 한가운데에 이 액터를 놓는다.
 *   2. 파란 화살표가 "문이 열려 나갈 방향"(문 너머 쪽)을 보도록 돌린다.
 *   3. Search Radius 안에 있는 "Door" 이름의 문짝(문틀·지붕 제외)이 열린다.
 *   4. 여러 문 중 하나만 랜덤으로 열려면, 그 문들의 Random Group 에 같은 이름(예: Gyeonghoeru)을 넣는다.
 *   - 열리는 소리는 Open Sound 에, 다른 연출은 Event On Gate Opened 에 연결
 *   - 확인: 출력 로그에서 [ChukFinalChaseGate] 검색 (찾은 문짝 이름이 나옴)
 */
UCLASS(Blueprintable)
class GAME_API AChukFinalChaseGate : public AActor
{
	GENERATED_BODY()

public:
	AChukFinalChaseGate();

	/** 문이 열려 나갈 방향 (문 너머 쪽을 가리키게 돌려 두기) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Gate")
	TObjectPtr<UArrowComponent> OpenDirection;

	/**
	 * 문턱 메우기 바닥 (눈에 안 보임). 문이 열리면 켜져서 움푹한 문턱을 평평하게 메운다.
	 * → 자매 길찾기 지도가 문 안쪽~바깥 다리까지 끊기지 않고 이어짐
	 * 에디터에서 빨간 상자 크기/높이를 문턱에 맞춰 조절 (윗면이 안쪽 바닥·다리 높이쯤 오게)
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Gate")
	TObjectPtr<UBoxComponent> ThresholdFill;

	/** 이 거리(cm) 안의 문짝을 찾는다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "50"))
	float SearchRadius = 300.f;

	/** 액터 이름이나 메시 이름에 이 글자가 있으면 문짝으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TArray<FString> DoorKeywords = { TEXT("Door") };

	/** 이 글자가 들어가면 문짝이 아님 (문틀, 문 지붕 등) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TArray<FString> ExcludeKeywords = { TEXT("frame"), TEXT("Roof"), TEXT("Window") };

	/** 열리는 각도 */
	// 기획 확정(2026-12-13, 기본값으로 위임): 문 열리는 각도 100도·시간 1.2초
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0", ClampMax = "180"))
	float OpenAngle = 100.f;

	/** 다 열리는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0"))
	float OpenSeconds = 1.2f;

	/** 켜면 최종 추격전이 시작될 때 자동으로 연다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	bool bOpenOnFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TObjectPtr<USoundBase> OpenSound = nullptr;

	/**
	 * 같은 이름을 넣은 문들 중 "하나만" 랜덤으로 연다 (예: 경회루 담장 문 3개에 모두 Gyeonghoeru).
	 * 비워 두면 이 문은 항상 연다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	FName RandomGroup;

	/**
	 * 문이 열릴 때 자매 길찾기용 "건너가기 연결"을 문 안쪽↔바깥쪽에 만든다.
	 * (문턱 홈 때문에 길찾기 지도가 문에서 끊겨 자매가 못 따라오던 문제 해결. 플레이어 이동과는 무관)
	 * 값 = 문 가운데에서 안쪽·바깥쪽 끝까지 거리(cm). 0 이면 만들지 않음
	 * (문턱 메우기 바닥과 함께 씀. 문틀 충돌이 통로를 막는 문(경회루 3번 문 등)도 이 연결로 건너감)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0"))
	float NavLinkHalfLength = 350.f;

	/** 켜면 열린 문짝은 플레이어·자매와 부딪히지 않는다 (열린 문짝이 다리 입구를 막아 자매가 끼던 문제 해결) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	bool bOpenLeavesIgnorePawns = true;

	/** 문 열기 (블루프린트에서 직접 불러도 됨) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Gate")
	void OpenGate();

	UFUNCTION(BlueprintPure, Category = "Chuk|Gate")
	bool IsOpen() const { return bOpened; }

	/** 문이 열리기 시작할 때 (소리·연출 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Gate")
	void OnGateOpened();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandlePhaseChanged(EChukGamePhase NewPhase);

	bool IsDoorLeaf(const AActor* Actor) const;

	/** 최종 추격전 시작 때: 랜덤 그룹이면 그룹 중 하나만, 아니면 이 문을 연다 */
	void OpenForFinalChase();
	bool bGroupResolved = false;

	struct FLeaf
	{
		TWeakObjectPtr<AActor> Actor;
		FRotator Start;
		float Sign = 1.f;
	};
	TArray<FLeaf> Leaves;
	bool bOpened = false;
	float OpenAlpha = 0.f;
};
