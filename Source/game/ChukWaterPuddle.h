#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukWaterPuddle.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class GAME_API AChukWaterPuddle : public AActor
{
	GENERATED_BODY()

public:
	AChukWaterPuddle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Puddle")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Puddle")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle", meta = (ClampMin = "0"))
	float SlowSeconds = 3.f;

	// TODO(기획 확인): 물웅덩이가 남아 있는 시간 (임시 10초)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle", meta = (ClampMin = "0.1"))
	float LifeSeconds = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Puddle")
	TObjectPtr<USoundBase> StepSound = nullptr;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Puddle")
	void OnPlayerStepped(AActor* Player);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
