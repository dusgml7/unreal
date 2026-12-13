#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChukItemTypes.h"
#include "ChukInventoryComponent.generated.h"

class UDataTable;
class UChukGaugeComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FChukItemUsesChanged, FName, ItemId, int32, Remaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FChukItemEvent, FName, ItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FChukLanternEvent);

UCLASS(ClassGroup = (Chuk), meta = (BlueprintSpawnableComponent, DisplayName = "Chuk Inventory"))
class GAME_API UChukInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChukInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	TObjectPtr<UDataTable> ItemDataTable = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	FString DiaryIdPrefix = TEXT("Diary");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	FName DiaryItemRow = TEXT("item_diary");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	TArray<FName> StartingItems = { TEXT("item_lantern"), TEXT("item_fan"), TEXT("item_bell"), TEXT("item_talisman") };

	// TODO(기획 확인): 시작할 때 손에 드는 아이템
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	FName StartingHeldItem;

	// TODO(기획 확인): 게이지가 이미 가득/비어 있을 때 회복 아이템을 쓸 수 있는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	bool bAllowUseWhenNoEffect = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Debug")
	bool bShowDebugText = false;

	// 끄면 정렬 없이 들어온 순서 그대로 (알고리즘 적용 전 비교용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	bool bUseMergeSortSlots = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Algorithm")
	EChukSlotSortMode SlotSortMode = EChukSlotSortMode::PickupRule;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	void SetSlotSortMode(EChukSlotSortMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Algorithm")
	void SortSlots();

	// TODO(기획 확인): 일기를 주웠을 때 바로 내용을 보여 주는지
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Inventory")
	bool bReadDiaryOnPickup = true;

	// TODO(기획 확인): 등불 지속 시간
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lantern", meta = (ClampMin = "1"))
	float LanternDuration = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chuk|Lantern")
	bool bLanternLitAtStart = true;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemEvent OnItemAdded;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemUsesChanged OnItemUsesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemEvent OnItemUsed;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemEvent OnPickupEffectApplied;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemEvent OnDiaryRead;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukItemEvent OnHeldItemChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukLanternEvent OnLanternExtinguished;

	UPROPERTY(BlueprintAssignable, Category = "Chuk|Events")
	FChukLanternEvent OnLanternRelit;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Inventory")
	bool UseItem(FName ItemId);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Inventory")
	bool AcquireItem(FName ItemId);

	UFUNCTION(BlueprintPure, Category = "Chuk|Inventory")
	bool HasItem(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Inventory")
	bool IsItemUsable(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Inventory")
	int32 GetRemainingUses(FName ItemId) const;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Inventory")
	bool GetItemData(FName ItemId, FChukItemData& OutData) const;

	UFUNCTION(BlueprintCallable, Category = "Chuk|Inventory")
	void SetRemainingUses(FName ItemId, int32 Remaining);

	UFUNCTION(BlueprintPure, Category = "Chuk|Inventory")
	const TArray<FChukInventorySlot>& GetSlots() const { return Slots; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Held")
	FName GetHeldItem() const { return HeldItemId; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	bool SetHeldItem(FName ItemId);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	bool SelectHeldItemByIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	void CycleHeldItem(int32 Direction);

	UFUNCTION(BlueprintCallable, Category = "Chuk|Held")
	bool UseHeldItem();

	UFUNCTION(BlueprintPure, Category = "Chuk|Lantern")
	float GetLanternIntensity01() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Lantern")
	float GetLanternLightIntensity01() const { return IsHoldingLantern() ? GetLanternIntensity01() : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Chuk|Lantern")
	bool IsHoldingLantern() const;

	UFUNCTION(BlueprintPure, Category = "Chuk|Lantern")
	bool IsLanternLit() const { return LanternRemainingTime > 0.f; }

	UFUNCTION(BlueprintCallable, Category = "Chuk|Lantern")
	void RelightLantern();

	UFUNCTION(BlueprintCallable, Category = "Chuk|Lantern")
	void SetLanternRemainingTime(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Chuk|Lantern")
	float GetLanternRemainingTime() const { return LanternRemainingTime; }

protected:
	virtual void BeginPlay() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TArray<FChukInventorySlot> Slots;
	int32 NextPickupOrder = 0;
	int32 GetSortGroup(const FChukInventorySlot& Slot) const;

	FName HeldItemId;

	float LanternRemainingTime = 0.f;

	const FChukItemData* FindItemData(FName ItemId) const;
	FChukInventorySlot* FindSlot(FName ItemId);
	const FChukInventorySlot* FindSlot(FName ItemId) const;
	UChukGaugeComponent* GetGauge() const;

	bool ApplyEffect(const FChukItemData& Data, bool bCheckOnly);
};
