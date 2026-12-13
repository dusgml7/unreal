#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukItemPickup.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class GAME_API AChukItemPickup : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukItemPickup();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Pickup")
	bool bDestroyOnPickup = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Pickup")
	TObjectPtr<UCapsuleComponent> InteractCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Pickup")
	void OnPickedUp(AActor* PickedUpBy);

	virtual void Interact_Implementation(AActor* InteractingActor) override;
};
