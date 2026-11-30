// 유물 액터 (꽃신, 노리개, 댕기, 비녀)
// 이 클래스를 부모로 BP 를 4개 만들어서 각각 메시/이름만 바꿔 쓰면 된다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukRelicSubsystem.h"
#include "RelicActor.generated.h"

class UStaticMeshComponent;
class USoundBase;
class UTexture2D;
class URelicSpotComponent;

UCLASS(Blueprintable)
class GAME_API ARelicActor : public AActor
{
	GENERATED_BODY()

public:
	ARelicActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Relic")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 유물 모양. BP 에서 Static Mesh 를 바꿔 주세요 (기본은 임시 구) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Relic")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** UI 에 표시할 이름 (예: 꽃신) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	FText RelicName;

	/** 팀 유품 시스템(ChukRelicSubsystem)에서 이 유물이 어떤 유품인지. 유물 BP 4개가 서로 다르게 지정해야 함 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	EChukRelicType RelicType = EChukRelicType::Kkotsin;

	/** 켜면 주울 때 ChukRelicSubsystem 의 Find Relic 을 호출 (난이도 상승, 숨기 횟수 초기화, 4개 다 찾으면 최종 추격전) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	bool bReportToChukRelicSubsystem = true;

	/** UI 아이콘 (선택) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Effect")
	TObjectPtr<USoundBase> AppearSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Effect")
	TObjectPtr<USoundBase> PickupSound;

	/** 초당 회전 각도 (0 이면 회전 안 함) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Effect")
	float RotateSpeed = 45.f;

	/** 위아래로 둥실거리는 높이 (0 이면 안 움직임) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Effect")
	float BobHeight = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic|Effect")
	float BobSpeed = 2.f;

	/** 이 유물이 나온 소품 */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	TObjectPtr<URelicSpotComponent> OwningSpot;

	/** 서랍에서 나타났을 때 (BP 에서 이펙트 추가용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Relic")
	void OnRevealed();

	/** 주웠을 때, 사라지기 직전 (BP 에서 이펙트 추가용) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Relic")
	void OnPickedUp(APawn* Collector);

	void HandleRevealed();
	void HandleCollected(APawn* Collector);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector BaseLocation = FVector::ZeroVector;
	float RunningTime = 0.f;
};
