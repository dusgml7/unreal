#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukEscapePoint.generated.h"

class UBillboardComponent;

// 탈출 지점. 방 볼륨 안에 놓는다.
UCLASS(Blueprintable)
class GAME_API AChukEscapePoint : public AActor
{
	GENERATED_BODY()

public:
	AChukEscapePoint();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Room")
	TObjectPtr<USceneComponent> Root;

protected:
	virtual void BeginPlay() override;
};
