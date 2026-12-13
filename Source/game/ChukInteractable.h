#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ChukInteractable.generated.h"

UINTERFACE(BlueprintType, Blueprintable)
class UChukInteractable : public UInterface
{
	GENERATED_BODY()
};

class GAME_API IChukInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Chuk|Interact")
	void Interact(AActor* InteractingActor);
};
