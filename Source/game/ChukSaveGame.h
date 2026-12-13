#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ChukItemTypes.h"
#include "ChukRelicSubsystem.h"
#include "ChukSaveGame.generated.h"

UCLASS()
class GAME_API UChukSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	TArray<EChukRelicState> RelicStates;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	TArray<FChukInventorySlot> InventorySlots;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	float Fear = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	float Sanity = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	float LanternRemainingTime = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	FTransform PlayerTransform;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	FRotator PlayerControlRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	int32 RemainingHides = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Save")
	float NightTimeElapsed = 0.f;
};
