// 축영(逐影) - 방해 공격: 물웅덩이

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukWaterPuddle.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * 최종 추격전 중 플레이어 앞에 갑자기 생기는 물웅덩이 (Chuk Game Director 가 만든다).
 * 밟으면 Slow Seconds 초 동안 달릴 수 없다 (원래 걷기 속도로만 이동).
 *
 * ■ 블루프린트에서 쓰는 방법
 *   1. ChukWaterPuddle 을 부모로 BP 를 만들고 (예: BP_WaterPuddle) Mesh 에 납작한 판 + 물 재질 지정
 *   2. Director 의 Puddle Class 에 지정
 */
UCLASS(Blueprintable)
class GAME_API AChukWaterPuddle : public AActor
{
	GENERATED_BODY()

public:
	AChukWaterPuddle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Puddle")
	TObjectPtr<UBoxComponent> Trigger;

	/** 보이는 모양 (충돌 없음) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Puddle")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 밟으면 달리기가 막히는 시간 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle", meta = (ClampMin = "0"))
	float SlowSeconds = 3.f;

	/** 생긴 뒤 사라질 때까지 (초) */
	// TODO(기획 확인): 물웅덩이가 남아 있는 시간 (임시 10초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle", meta = (ClampMin = "0.1"))
	float LifeSeconds = 10.f;

	/** 밟았을 때 소리 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle")
	TObjectPtr<USoundBase> StepSound = nullptr;

	/** 플레이어가 밟았을 때 (연출 연결용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Puddle")
	void OnPlayerStepped(AActor* Player);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
