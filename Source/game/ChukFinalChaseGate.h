#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukGameDirector.h"
#include "ChukFinalChaseGate.generated.h"

class UArrowComponent;
class UBoxComponent;
class USoundBase;

UCLASS(Blueprintable)
class GAME_API AChukFinalChaseGate : public AActor
{
	GENERATED_BODY()

public:
	AChukFinalChaseGate();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Gate")
	TObjectPtr<UArrowComponent> OpenDirection;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Gate")
	TObjectPtr<UBoxComponent> ThresholdFill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "50"))
	float SearchRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TArray<FString> DoorKeywords = { TEXT("Door") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TArray<FString> ExcludeKeywords = { TEXT("frame"), TEXT("Roof"), TEXT("Window") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0", ClampMax = "180"))
	float OpenAngle = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0"))
	float OpenSeconds = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	bool bOpenOnFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TObjectPtr<USoundBase> OpenSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	FName RandomGroup;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate", meta = (ClampMin = "0"))
	float NavLinkHalfLength = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	bool bOpenLeavesIgnorePawns = true;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Gate")
	void OpenGate();

	UFUNCTION(BlueprintPure, Category = "Chuk|Gate")
	bool IsOpen() const { return bOpened; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Gate")
	void OnGateOpened();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandlePhaseChanged(EChukGamePhase NewPhase);

	bool IsDoorLeaf(const AActor* Actor) const;

	void OpenForFinalChase();
	bool bGroupResolved = false;

	struct FLeaf
	{
		TWeakObjectPtr<AActor> Actor;
		FRotator Start;
		float Sign = 1.f;
	};
	TArray<FLeaf> Leaves;
	bool bOpened = false;
	float OpenAlpha = 0.f;
};
