// 축영(逐影) - 자매 등장 위치 표시

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukSisterSpawnPoint.generated.h"

class UArrowComponent;
class UCapsuleComponent;

/**
 * 자매(장화·홍련)가 나타날 수 있는 위치. 맵 곳곳에 여러 개 놓는다.
 * 밤이 시작되면 Chuk Game Director 가 이 중에서 랜덤으로 골라 자매를 만든다.
 * (게임 화면에는 보이지 않음. 바닥 위에 놓을 것)
 */
UCLASS()
class GAME_API AChukSisterSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AChukSisterSpawnPoint();

	UPROPERTY(VisibleAnywhere, Category = "Chuk|Sister")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Chuk|Sister")
	TObjectPtr<UArrowComponent> Arrow;
};
