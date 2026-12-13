#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukDoor.generated.h"

class UBoxComponent;
class AChukRoomVolume;

// 두 방을 잇는 문(그래프의 간선). 가중치 = 두 방 중심 사이 거리.
UCLASS(Blueprintable)
class GAME_API AChukDoor : public AActor
{
	GENERATED_BODY()

public:
	AChukDoor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Room")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Room")
	TObjectPtr<AChukRoomVolume> RoomA;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Room")
	TObjectPtr<AChukRoomVolume> RoomB;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chuk|Room")
	bool bLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Room")
	bool bIsEscapeRoute = false;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Room")
	void SetLocked(bool bNewLocked);

	UFUNCTION(BlueprintPure, Category = "Chuk|Room")
	float GetWeight() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Room")
	bool IsValidLink() const;

protected:
	virtual void BeginPlay() override;
};
