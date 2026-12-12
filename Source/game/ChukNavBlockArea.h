// 축영(逐影) - 자매가 길찾기로 들어가지 않는 구역 (연못 바닥 등)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukNavBlockArea.generated.h"

class UBoxComponent;

/**
 * 이 상자 안은 자매(AI)의 길찾기 지도에서 빠진다. 플레이어 이동·충돌에는 아무 영향 없음.
 * (경회루 연못 바닥이 "걸을 수 있는 땅" 으로 잡혀서 자매가 다리 옆 연못으로 내려가 빠지던 문제 해결)
 *
 * ■ 쓰는 방법
 *   - 맵에 놓고 Box 크기(Box Extent)를 막을 곳에 맞춘다.
 *   - 다리·섬 같은 위쪽 길까지 덮지 않도록 높이(Z)를 연못 바닥 근처로만 잡는다.
 *   - 확인: 에디터 뷰포트에서 P 키 → 초록색 길찾기 지도가 상자 안에서 사라졌는지 본다.
 */
UCLASS(Blueprintable)
class GAME_API AChukNavBlockArea : public AActor
{
	GENERATED_BODY()

public:
	AChukNavBlockArea();

	/** 막을 구역 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Nav")
	TObjectPtr<UBoxComponent> Box;
};
