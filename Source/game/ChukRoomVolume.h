#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukRoomVolume.generated.h"

class UBoxComponent;

// 방 하나(그래프의 정점). 레벨에 놓고 Box 크기를 방에 맞춘다.
UCLASS(Blueprintable)
class GAME_API AChukRoomVolume : public AActor
{
	GENERATED_BODY()

public:
	AChukRoomVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Room")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Room")
	FName RoomId;

	// 예: 근정전, 궐내각사
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Room")
	FName Zone;

	UFUNCTION(BlueprintPure, Category = "Chuk|Room")
	bool ContainsLocation(const FVector& Location) const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Room")
	FVector GetRoomCenter() const;

	float GetVolumeSize() const;

protected:
	virtual void BeginPlay() override;
};
