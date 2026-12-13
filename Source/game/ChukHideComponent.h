#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChukHideComponent.generated.h"

class AChukHideSpot;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukHideCountChanged, int32, Remaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukHideSpotEvent, AChukHideSpot*, HideSpot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukHideDenied);

UCLASS(ClassGroup = (Chuk), meta = (BlueprintSpawnableComponent, DisplayName = "Chuk Hide"))
class GAME_API UChukHideComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChukHideComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide", meta = (ClampMin = "0"))
	int32 MaxHideCount = 5;

	// TODO(기획 확인): 5번을 다 쓰면 은신처 상호작용이 막히는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	bool bBlockWhenNoHidesLeft = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	bool bHidingDisabled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Hide")
	bool bMoveCharacterIntoSpot = true;

	// TODO(기획 확인): UI 에 남은 횟수를 표시하는지
	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukHideCountChanged OnHideCountChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukHideSpotEvent OnHideStarted;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukHideSpotEvent OnHideEnded;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukHideDenied OnHideDenied;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Hide")
	bool EnterHideSpot(AChukHideSpot* Spot);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Hide")
	void ExitHideSpot();

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	bool IsHiding() const { return CurrentSpot != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	AChukHideSpot* GetCurrentHideSpot() const { return CurrentSpot; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Hide")
	int32 GetRemainingHides() const { return RemainingHides; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Hide")
	void ResetHideCount();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Hide")
	void SetRemainingHides(int32 NewRemaining);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<AChukHideSpot> CurrentSpot;

	int32 RemainingHides = 0;

	void ApplyBlocking(bool bSight, bool bSound);
};
