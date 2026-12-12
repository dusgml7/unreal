// 축영(逐影) - 그냥 놓인 소품(예: 촛대)을 줍는 아이템(예: 등잔)으로 바꾸는 구역

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukPropPickupArea.generated.h"

class AChukItemPickup;
class UBoxComponent;

/**
 * 상자 안에 있는 소품을 게임 시작 때 줍는 아이템으로 바꾼다. 소품 BP·구매 에셋은 고치지 않는다.
 * 소품 자리에 Pickup Class(예: item_oillamp)를 겉모습 없이 만들고, 주우면 소품도 같이 사라진다.
 *
 * ■ 사용법
 *   1. 레벨에 "Chuk Prop Pickup Area" 를 놓고, 초록 상자가 대상 소품들을 덮도록 크기를 맞춘다.
 *   2. Prop Class Keywords 에 소품 BP 이름 일부 (기본 BP_Candlestick)
 *   3. Pickup Class 에 줍는 아이템 BP (예: item_oillamp)
 */
UCLASS(Blueprintable)
class GAME_API AChukPropPickupArea : public AActor
{
	GENERATED_BODY()

public:
	AChukPropPickupArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Pickup")
	TObjectPtr<UBoxComponent> Box;

	/** 소품 BP(클래스) 이름에 이 글자가 들어간 것을 아이템으로 바꾼다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	TArray<FString> PropClassKeywords = { TEXT("BP_Candlestick") };

	/** 바꿀 아이템 (예: item_oillamp) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	TSubclassOf<AChukItemPickup> PickupClass;

	/** 켜면 아이템 원래 겉모습을 숨기고 소품 모양만 보이게 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	bool bHidePickupMesh = true;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandlePickupDestroyed(AActor* DestroyedActor);

	UPROPERTY()
	TMap<TObjectPtr<AActor>, TObjectPtr<AActor>> PickupToProp;
};
