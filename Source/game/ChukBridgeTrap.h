#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukBridgeTrap.generated.h"

class UBoxComponent;
class USoundBase;

UCLASS(Blueprintable)
class GAME_API AChukBridgeTrap : public AActor
{
	GENERATED_BODY()

public:
	AChukBridgeTrap();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Bridge")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge", meta = (ClampMin = "0"))
	float StunSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge")
	bool bOnlyDuringFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Bridge")
	TObjectPtr<USoundBase> BreakSound = nullptr;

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
