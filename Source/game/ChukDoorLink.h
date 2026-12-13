#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukDoorLink.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class GAME_API AChukDoorLink : public AActor
{
	GENERATED_BODY()

public:
	AChukDoorLink();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Door")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bSplitOpen = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	FString DoorClassKeyword = TEXT("BP_Door");

	UFUNCTION(BlueprintCallable, Category = "Chuk|Door")
	TArray<AActor*> GetLinkedDoors(AActor* Door) const;

	bool ContainsDoor(const AActor* Door) const;

protected:
	virtual void BeginPlay() override;

private:
	static FVector GetDoorCenter(const AActor* Door);
	bool IsLinkableDoor(const AActor* Actor) const;
	void SplitDoors();
};
