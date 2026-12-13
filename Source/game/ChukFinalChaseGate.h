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

	// 켜면 근처(Search Radius)의 "E키로 여닫는 문" 블루프린트(BP_Door1 등, 이름에 Door Keywords 포함)도
	// 추격전이 시작될 때 플레이어가 E를 누른 것처럼 한 번 열어 줌
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	bool bOpenInteractDoors = true;

	// 문이 열릴 때, 이름에 이 단어가 들어간 문틀 조각 중 문 가운데를 덮고 있는 것은 플레이어·자매가 지나갈 수 있게 함
	// (경회루 다리 문의 SM_KHL_DoorframeD 처럼 문틀 충돌이 통로 전체를 막는 경우)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Gate")
	TArray<FString> PassThroughFrameKeywords = { TEXT("Doorframe") };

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
