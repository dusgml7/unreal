#pragma once

#include "CoreMinimal.h"
#include "ChukItemPickup.h"
#include "ChukSightHazard.generated.h"

UCLASS(Blueprintable)
class GAME_API AChukSightHazard : public AChukItemPickup
{
	GENERATED_BODY()

public:
	AChukSightHazard();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight", meta = (ClampMin = "0", ClampMax = "0.45"))
	float ScreenEdgeMargin = 0.f;

	// TODO(기획 확인): 정확한 발동 거리 (지금 3m)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight", meta = (ClampMin = "0"))
	float SightMaxDistance = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight", meta = (ClampMin = "0"))
	float SightTimeRequired = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight")
	TEnumAsByte<ECollisionChannel> SightTraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight", meta = (ClampMin = "0"))
	float SightBlockTolerance = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight")
	bool bShowSightDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Sight")
	bool bDestroyAfterSeen = true;

	UFUNCTION(BlueprintPure, Category = "Chuk|Sight")
	bool HasTriggered() const { return bTriggered; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Sight")
	void OnSeenByPlayer(AActor* Viewer);

	virtual void Interact_Implementation(AActor* InteractingActor) override {}

	virtual void Tick(float DeltaSeconds) override;

private:
	bool bTriggered = false;
	float SeenTime = 0.f;

	bool IsSeenBy(const APawn* Viewer, FString* OutDebug = nullptr) const;
};
