// 축영(逐影) - 방해 공격: 다리 파괴

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukBridgeTrap.generated.h"

class UBoxComponent;
class USoundBase;

/**
 * 다리 파괴 (마루 파괴 대신). 다리 위에 놓는 투명 상자.
 * 최종 추격전 중 플레이어가 이 다리를 건너면 다리가 부서지고 Stun Seconds 초 동안 움직일 수 없다.
 * 다리마다 하나씩 놓는다 (각각 한 번만 발동).
 *
 * 부서지는 모습·소리는 Event On Bridge Broken 에서 연결 (또는 Break Sound 지정).
 */
UCLASS(Blueprintable)
class GAME_API AChukBridgeTrap : public AActor
{
	GENERATED_BODY()

public:
	AChukBridgeTrap();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Bridge")
	TObjectPtr<UBoxComponent> Trigger;

	/** 움직일 수 없는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge", meta = (ClampMin = "0"))
	float StunSeconds = 3.f;

	/** 켜면 최종 추격전 중에만 발동 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge")
	bool bOnlyDuringFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge")
	TObjectPtr<USoundBase> BreakSound = nullptr;

	/** 다리가 부서질 때 (연출 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Bridge")
	void OnBridgeBroken(AActor* Player);

protected:
	virtual void BeginPlay() override;

private:
	bool bTriggered = false;
	FTimerHandle StunTimer;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void EndStun();
};
