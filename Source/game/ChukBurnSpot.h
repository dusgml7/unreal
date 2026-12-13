#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukBurnSpot.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class GAME_API AChukBurnSpot : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukBurnSpot();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Burn")
	TObjectPtr<UBoxComponent> InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Burn")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Burn")
	bool bRequireFinalChase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Burn")
	TObjectPtr<USoundBase> BurnSound = nullptr;

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Burn")
	void OnRelicsBurned();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Burn")
	void OnBurnDenied(int32 FoundCount);

	virtual void Interact_Implementation(AActor* InteractingActor) override;
};
