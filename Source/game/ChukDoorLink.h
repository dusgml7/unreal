// 축영(逐影) - 문 묶기: 문짝 여러 개를 E 한 번에 같이 열고 닫기

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukDoorLink.generated.h"

class UBoxComponent;

/**
 * 상자 안에 있는 문짝(Chuk Interactable 문 BP)을 하나로 묶는다.
 * 묶인 문 중 하나를 E 로 열면 나머지도 같이 열리고, 닫을 때도 같이 닫힌다.
 *
 * 사용법: 맵의 양쪽 여닫이 문 위치에 놓고, 노란 상자가 문짝들을 덮도록 Box Extent 를 맞춘다.
 * 문 BP 는 고칠 필요 없음.
 *
 * bSplitOpen 이 켜져 있으면 게임 시작 때, 축(문 Actor 위치)이 가운데 쪽에 있는 문짝을
 * 거울처럼 뒤집어 축을 바깥 끝으로 옮긴다. 그래서 왼쪽 문은 왼쪽으로, 오른쪽 문은 오른쪽으로 갈라져 열린다.
 * (문이 팀원 레벨 인스턴스 안에 있어도 그 레벨 파일을 고치지 않고 게임 중에만 바꾼다.)
 */
UCLASS(Blueprintable)
class GAME_API AChukDoorLink : public AActor
{
	GENERATED_BODY()

public:
	AChukDoorLink();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Door")
	TObjectPtr<UBoxComponent> Box;

	/** 켜면 게임 시작 때 문짝 축을 바깥 끝으로 맞춰 양쪽으로 갈라 열리게 한다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bSplitOpen = true;

	/** 같이 묶을 문 찾기. 비워 두면 상자 안의 Chuk Interactable 문 전부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	FString DoorClassKeyword = TEXT("BP_Door");

	/** 이 문(Actor)과 같이 묶인 문들을 돌려준다 (자기 자신 제외) */
	UFUNCTION(BlueprintCallable, Category = "Chuk|Door")
	TArray<AActor*> GetLinkedDoors(AActor* Door) const;

	/** 상자 안에 이 위치가 들어 있는지 */
	bool ContainsDoor(const AActor* Door) const;

protected:
	virtual void BeginPlay() override;

private:
	/** 문짝 메시(없으면 Actor 전체)의 가운데 */
	static FVector GetDoorCenter(const AActor* Door);
	bool IsLinkableDoor(const AActor* Actor) const;
	void SplitDoors();
};
