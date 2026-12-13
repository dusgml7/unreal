#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChukInteractable.h"
#include "ChukSwingDoorArea.generated.h"

class UBoxComponent;
class USoundBase;

UCLASS(NotPlaceable)
class GAME_API AChukSwingPanel : public AActor, public IChukInteractable
{
	GENERATED_BODY()

public:
	AChukSwingPanel();

	float OpenYaw = 90.f;
	float OpenTime = 0.8f;
	TObjectPtr<USoundBase> OpenSound;
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY()
	TArray<TObjectPtr<AChukSwingPanel>> Linked;

	void SetOpen(bool bOpen);
	bool IsOpen() const { return bTargetOpen; }

	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool bTargetOpen = false;
	float Alpha = 0.f;
	FRotator ClosedRotation;
	bool bInit = false;
};

UCLASS(Blueprintable)
class GAME_API AChukSwingDoorArea : public AActor
{
	GENERATED_BODY()

public:
	AChukSwingDoorArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chuk|Door")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TArray<FString> MeshKeywords = { TEXT("SM_GNGS_WindowA") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bOnlyCenterPairInRow = true;

	// TODO(기획 확인): 창살문 열리는 각도·시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (ClampMin = "10", ClampMax = "180"))
	float OpenAngle = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door", meta = (ClampMin = "0.05"))
	float OpenTime = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bOpenInward = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TObjectPtr<USoundBase> OpenSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	TObjectPtr<USoundBase> CloseSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	bool bClearWallsAtDoors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	TArray<FString> WallMeshKeywords = { TEXT("SM_GNGS_Wall") };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door|Wall")
	FString DoorClassKeyword = TEXT("BP_Door");

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Door")
	bool bIncludeInstancedMeshes = true;

private:
	bool IsInside(const FVector& Point) const;
	void ClearWallsAtDoors(const TArray<FBox>& DoorBoxes);
	void DetachInstances(const TArray<FString>& Keywords);
};
