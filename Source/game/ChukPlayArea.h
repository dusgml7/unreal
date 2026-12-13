#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukPlayArea.generated.h"

class USplineComponent;

UCLASS(Blueprintable)
class GAME_API AChukPlayArea : public AActor
{
	GENERATED_BODY()

public:
	AChukPlayArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|PlayArea")
	TObjectPtr<USplineComponent> Outline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	bool bLockExitDoors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea", meta = (ClampMin = "50"))
	float SideProbeDistance = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	TArray<FString> DoorClassKeywords = { TEXT("BP_Door"), TEXT("ChukSwingPanel") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|PlayArea")
	FName LockedTag = TEXT("ChukLocked");

	UFUNCTION(BlueprintPure, Category = "Chuk|PlayArea")
	bool IsInside(const FVector& Location) const;

	bool CrossesBoundary(const FVector& Center, const FVector& Normal) const;

	bool CrossesBoundary(const FBox& DoorBounds) const;

	static AChukPlayArea* Find(const UObject* WorldContext);

protected:
	virtual void BeginPlay() override;

private:
	void LockExitDoors();
	FTimerHandle LockTimer;
	int32 LockPasses = 0;
	TSet<TWeakObjectPtr<AActor>> LockedDoors;
};
