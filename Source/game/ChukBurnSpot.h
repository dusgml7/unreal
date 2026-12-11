// 축영(逐影) - 유품 태우는 곳

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukBurnSpot.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * 유품을 태우는 곳 (화로 자리). 최종 추격전 중 유품 4개를 가지고 E 를 누르면
 * 한 번에 모두 태우고 → 최종 추격전 끝 → 엔딩.
 *
 * ■ 블루프린트에서 쓰는 방법
 *   - 맵에 그대로 놓아도 된다. 모양은 Mesh 에 지정 (예: 화로 / FireLife)
 *   - 조건이 안 맞을 때 안내는 Event On Burn Denied 에서 연결
 */
UCLASS(Blueprintable)
class GAME_API AChukBurnSpot : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukBurnSpot();

	/** E 키 상호작용 범위 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Burn")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Burn")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 켜면 최종 추격전 중에만 태울 수 있다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Burn")
	bool bRequireFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Burn")
	TObjectPtr<USoundBase> BurnSound = nullptr;

	/** 태웠을 때 (불꽃 연출 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Burn")
	void OnRelicsBurned();

	/** 아직 태울 수 없을 때. FoundCount = 지금까지 찾은 유품 수 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Burn")
	void OnBurnDenied(int32 FoundCount);

	virtual void Interact_Implementation(AActor* InteractingActor) override;
};
