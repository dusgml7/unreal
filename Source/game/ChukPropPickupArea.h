#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukPropPickupArea.generated.h"

class AChukItemPickup;
class UBoxComponent;

UCLASS(Blueprintable)
class GAME_API AChukPropPickupArea : public AActor
{
	GENERATED_BODY()

public:
	AChukPropPickupArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Pickup")
	TObjectPtr<UBoxComponent> Box;

	// 켜면 상자 안 소품(촛대 등)을 줍기 아이템으로 바꿈. 촛대는 등잔이 아니라서 기본은 꺼 둠 (등잔 = item_oillamp, 아이템 랜덤 생성)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	bool bConvertProps = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	TArray<FString> PropClassKeywords = { TEXT("BP_Candlestick") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	TSubclassOf<AChukItemPickup> PickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	bool bHidePickupMesh = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup", meta = (ClampMin = "0"))
	float RescanSeconds = 15.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandlePickupDestroyed(AActor* DestroyedActor);

	UPROPERTY()
	TMap<TObjectPtr<AActor>, TObjectPtr<AActor>> PickupToProp;

	TSet<TWeakObjectPtr<AActor>> ConvertedProps;
	void ConvertProps();
	FTimerHandle RescanTimer;
	float RescanElapsed = 0.f;
	int32 LastOutsideCount = 0;
};
