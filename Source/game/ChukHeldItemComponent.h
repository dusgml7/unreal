#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "ChukHeldItemComponent.generated.h"

class UChukInventoryComponent;

// TODO(기획 확인): 아이템을 들고 있을 때의 팔 동작(들고 있는 자세 애니메이션) — 지금은 걷기 동작 그대로라 손에 붙어서 따라다니기만 함.
UCLASS(ClassGroup = (Chuk), meta = (BlueprintSpawnableComponent))
class GAME_API UChukHeldItemComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UChukHeldItemComponent();

	UFUNCTION(BlueprintPure, Category = "Chuk|Held")
	FName GetShownItemId() const { return ShownItemId; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	void RefreshHeldItem();

	UFUNCTION(BlueprintImplementableEvent, Category = "Chuk|Held")
	void OnHeldMeshChanged(FName ItemId);

	UFUNCTION(BlueprintPure, Category = "Chuk|Held")
	AActor* GetHeldActor() const { return HeldActor; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Held")
	FString LanternActorNameKeyword = TEXT("Lantern");

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	void RefreshLanternVisibility();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<UChukInventoryComponent> Inventory;

	UPROPERTY()
	TObjectPtr<AActor> HeldActor;

	UPROPERTY()
	TMap<FName, TObjectPtr<AActor>> HeldActorCache;

	void HideHeldActor();

	void DestroyAllHeldActors();

	FName ShownItemId;

	FTimerHandle LanternRefreshTimer;

	UFUNCTION()
	void HandleHeldItemChanged(FName ItemId);

	UFUNCTION()
	void HandleItemUsed(FName ItemId);
};
