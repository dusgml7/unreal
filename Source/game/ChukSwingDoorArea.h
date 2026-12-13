// 축영(逐影) - 그냥 놓인 문·창살 모형(Static Mesh)을 E 로 여닫게 만드는 구역

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukSwingDoorArea.generated.h"

class UBoxComponent;
class USoundBase;

/**
 * 문 하나(돌쩌귀). 게임 중에 Chuk Swing Door Area 가 만든다. 직접 놓지 않는다.
 * 원래 모형(Static Mesh Actor)을 자식으로 붙여 돌쩌귀를 축으로 돌린다.
 */
UCLASS(NotPlaceable)
class GAME_API AChukSwingPanel : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukSwingPanel();

	/** 열렸을 때 돌아가는 각도 (+/- 방향 포함) */
	float OpenYaw = 90.f;
	float OpenTime = 0.8f;
	/** 켜면 돌지 않고 옆으로 밀려 열린다 (미닫이) */
	bool bSlide = false;
	/** 미닫이로 열렸을 때 움직이는 거리·방향 */
	FVector SlideOffset = FVector::ZeroVector;
	TObjectPtr<USoundBase> OpenSound;
	TObjectPtr<USoundBase> CloseSound;

	/** 같이 열고 닫히는 문 (양쪽 여닫이 짝) */
	UPROPERTY()
	TArray<TObjectPtr<AChukSwingPanel>> Linked;

	void SetOpen(bool bOpen);
	bool IsOpen() const { return bTargetOpen; }

	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool bTargetOpen = false;
	float Alpha = 0.f; // 0 닫힘 ~ 1 열림
	FRotator ClosedRotation;
	FVector ClosedLocation;
	bool bInit = false;
};

/**
 * 상자 안에 있는 문·창살 모형을 게임 시작 때 E 로 여닫을 수 있게 만든다.
 * 팀원 레벨·구매 에셋을 고치지 않고 게임 중에만 바꾼다.
 *
 * ■ 사용법
 *   1. 레벨에 "Chuk Swing Door Area" 를 놓고, 주황 상자가 대상 건물을 덮도록 크기를 맞춘다.
 *   2. Mesh Keywords 에 열고 싶은 모형 이름(예: SM_GNGS_WindowA)을 넣는다.
 *   3. 나란히 붙은 두 짝은 양쪽으로 갈라져 같이 열린다. 4짝이 나란하면 가운데 두 짝만 열린다(Only Center Pair In Row). Slide Open 이 켜져 있으면 옆으로 밀려 열리고(미닫이),
 *      꺼져 있으면 상자 가운데(건물 안쪽) 방향으로 돌아 열린다(여닫이).
 */
UCLASS(Blueprintable)
class GAME_API AChukSwingDoorArea : public AActor
{
	GENERATED_BODY()

public:
	AChukSwingDoorArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Door")
	TObjectPtr<UBoxComponent> Box;

	/** 모형(Static Mesh) 이름에 이 글자가 들어간 것만 문으로 만든다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TArray<FString> MeshKeywords = { TEXT("SM_GNGS_WindowA") };

	/**
	 * 켜면 문짝이 3짝 이상 나란히 붙은 줄에서는 가운데 두 짝(손잡이 달린 문)만 양쪽으로 열리고,
	 * 나머지 바깥 짝은 그대로 벽처럼 둔다. 끄면 옆 짝끼리 둘씩 묶어 전부 열린다.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bOnlyCenterPairInRow = true;

	/** 열리는 각도 */
	// TODO(기획 확인): 창살문 열리는 각도·시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (ClampMin = "10", ClampMax = "180"))
	float OpenAngle = 90.f;

	/** 다 열리는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (ClampMin = "0.05"))
	float OpenTime = 0.8f;

	/**
	 * 켜면 문이 돌지 않고 양옆으로 밀려 열린다 (미닫이). 두 짝이면 서로 반대쪽(바깥)으로 갈라져 밀린다.
	 * 끄면 돌쩌귀를 축으로 돌아 열린다 (여닫이)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bSlideOpen = false;

	/** 미닫이일 때 문짝 너비의 몇 배만큼 밀리는지 (1 = 문짝 너비만큼 다 밀림) */
	// TODO(기획 확인): 미닫이로 얼마나 밀려 열릴지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (EditCondition = "bSlideOpen", ClampMin = "0.1", ClampMax = "2"))
	float SlideWidthRatio = 0.95f;

	/** 미닫이일 때 옆 문짝과 겹쳐 깜빡이지 않게 앞뒤로 살짝 비켜나는 거리(cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (EditCondition = "bSlideOpen", ClampMin = "0"))
	float SlideDepthOffset = 8.f;

	/** 켜면 상자 가운데(건물 안쪽)로 열리고, 끄면 바깥으로 열린다 (미닫이는 비켜나는 쪽) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bOpenInward = true;

	/** 열 때·닫을 때 소리 (비우면 없음) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TObjectPtr<USoundBase> OpenSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TObjectPtr<USoundBase> CloseSound = nullptr;

	/**
	 * 켜면 상자 안 문(위 격자문 + 팀원 BP_Door 들) 자리에 겹쳐 있는 벽 모형이 몸·E·카메라를 막지 않게 한다.
	 * (벽 모형의 충돌이 문 구멍까지 통째로 막고 있어서 문을 열어도 못 지나가는 문제 해결. 게임 중에만 바뀜)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	bool bClearWallsAtDoors = true;

	/** 이 글자가 이름에 들어간 모형을 "벽"으로 본다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	TArray<FString> WallMeshKeywords = { TEXT("SM_GNGS_Wall") };

	/** 이 글자가 클래스 이름에 들어간 상호작용 액터를 "문"으로 본다 (팀원 BP_Door1/2/B/C/D) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	FString DoorClassKeyword = TEXT("BP_Door");

protected:
	virtual void BeginPlay() override;

	/**
	 * 켜면 건물 묶음 BP(예: 근정전 BPP_Geunjeonjeon_one) 안의 "조각(인스턴스)"으로 된 문·벽도 찾아서
	 * 게임 시작 때 따로 움직이는 모형으로 떼어 낸다. (조각은 하나씩 움직일 수 없어서)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bIncludeInstancedMeshes = true;

private:
	bool IsInside(const FVector& Point) const;
	void ClearWallsAtDoors(const TArray<FBox>& DoorBoxes);
	/** 상자 안 인스턴스 조각 중 이름이 맞는 것을 Static Mesh Actor 로 떼어 낸다 */
	void DetachInstances(const TArray<FString>& Keywords);
};
