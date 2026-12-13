#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukNavBlockArea.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class GAME_API AChukNavBlockArea : public AActor
{
	GENERATED_BODY()

public:
	AChukNavBlockArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Nav")
	TObjectPtr<UBoxComponent> Box;
};
