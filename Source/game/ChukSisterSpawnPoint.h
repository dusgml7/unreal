#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukSisterSpawnPoint.generated.h"

class UArrowComponent;
class UCapsuleComponent;

UCLASS()
class GAME_API AChukSisterSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AChukSisterSpawnPoint();

	UPROPERTY(VisibleAnywhere, Category = "Chuk|Sister")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Chuk|Sister")
	TObjectPtr<UArrowComponent> Arrow;
};
