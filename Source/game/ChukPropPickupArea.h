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
