#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukZoneBlocker.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class GAME_API AChukZoneBlocker : public AActor
{
	GENERATED_BODY()

public:
	AChukZoneBlocker();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Zone")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bBlockPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bBlockSisters = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bOnlyBeforeFinalChase = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bAffectNavigation = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	bool bLockDoorsInside = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone")
	FName LockedTag = TEXT("ChukLocked");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Zone", meta = (ClampMin = "0.5"))
	float RefreshInterval = 2.f;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyRules();
	void Refresh();
	FTimerHandle RefreshTimer;
	float LockScanUntil = 0.f;
};
