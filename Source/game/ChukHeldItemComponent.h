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

	// 켜면 등불의 남은 시간에 맞춰 등불 빛(라이트)이 점점 어두워지고, 0초가 되면 꺼짐
	// 등불 액터(이름에 Lantern Actor Name Keyword 가 들어간 액터) 안의 라이트와, 캐릭터에 붙은 라이트 중 이름에 키워드가 들어간 것에 적용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Held|Lantern")
	bool bDimLanternLight = true;

	// 남은 시간이 아주 조금일 때의 밝기 (원래 밝기 대비 0~1). 0초가 되면 이 값과 상관없이 꺼짐
	// TODO(기획 확인): 꺼지기 직전 최소 밝기
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Held|Lantern", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bDimLanternLight"))
	float LanternMinBrightness = 0.15f;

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

	FTimerHandle LanternDimTimer;
	TMap<TWeakObjectPtr<class ULightComponent>, float> LanternBaseIntensity;
	void UpdateLanternLight();

	UFUNCTION()
	void HandleHeldItemChanged(FName ItemId);

	UFUNCTION()
	void HandleItemUsed(FName ItemId);
};
