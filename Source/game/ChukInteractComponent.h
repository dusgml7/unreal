#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "InputCoreTypes.h"
#include "ChukInteractComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukInteractEvent, AActor*, TargetActor);

UCLASS(ClassGroup = (Chuk), meta = (BlueprintSpawnableComponent, DisplayName = "Chuk Interact"))
class GAME_API UChukInteractComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChukInteractComponent();

	// TODO(기획 확인): 상호작용 거리
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact", meta = (ClampMin = "0"))
	float InteractDistance = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact", meta = (ClampMin = "0"))
	float TraceRadius = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Interact")
	FChukInteractEvent OnInteracted;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Interact")
	AActor* GetInteractTarget() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact")
	bool bBindInteractKey = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact", meta = (EditCondition = "bBindInteractKey"))
	FKey InteractKey = EKeys::E;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Interact", meta = (ClampMin = "0"))
	float RepeatGuardSeconds = 0.2f;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Interact")
	bool TryInteract();

protected:
	virtual void BeginPlay() override;

private:
	void BindInteractKey();
	void HandleInteractKey();
	double LastInteractTime = -1000.0;
	int32 BindTries = 0;
};
